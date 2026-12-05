# Trace MPI GPU device IDs through the source runner

2026-12-04, agent, #297 (MPI preparation queue #286); source and pin rechecked on 2026-12-05.

## Question

How does `scripts/ww3-gpu.sh` map an ordered `CUDA_VISIBLE_DEVICES` list to each MPI local rank, what ID reaches Kokkos, and what happens when the runner wrapper is absent?

## Evidence checked

- Repo source: `ww3-gpu@45d86a50`; fork submodule: `WW3@30cd0999` (`(v)`, commands: `git rev-parse --short=8 HEAD`; `git -C WW3 rev-parse --short=8 HEAD`). The worktree started at fetched `origin/main`.
- Parent list validation: `scripts/ww3-gpu.sh:749-780`. `WW3GPU_MPI_RANKS` plus `--gpu` requires exactly one unique ordinal per rank or one unique full UUID per rank. The accepted lists cannot mix ordinals and UUIDs. The list is captured from the caller's `CUDA_VISIBLE_DEVICES` (`(v)`, `nl -ba scripts/ww3-gpu.sh | sed -n '749,780p'`).
- Per-rank wrapper: `scripts/ww3-gpu.sh:1190-1205`. It splits the list without sorting, indexes it using `OMPI_COMM_WORLD_LOCAL_RANK`, exits `64` for a malformed, unset, or out-of-range local rank, and otherwise sets `CUDA_VISIBLE_DEVICES` to that one list entry and `WW_KOKKOS_DEVICE_ID=0` (`(v)`, same `nl` command with `1188,1208`).
- Fork rank setter: `WW3/model/src/w3initmd.F90:758-775` calls `MPI_COMM_SPLIT_TYPE(MPI_COMM_WORLD, MPI_COMM_TYPE_SHARED, ...)`, reads the local rank and size, then calls `WW_KOKKOS_LOCAL_RANK` before `WW_KOKKOS_INIT` (`(v)`, `nl -ba WW3/model/src/w3initmd.F90 | sed -n '758,775p'`). The pin is checked with `git -C WW3 rev-parse HEAD`.
- Shim: `kokkos/src/fortran_iface/snl1_shim.cpp:99-101,138-149,202-238`. The local rank defaults to zero; the setter stores only `0 <= rank < nranks` with `nranks >= 1`; CUDA/HIP/SYCL initialization explicitly calls `settings.set_device_id(select_device_id())`. The selector uses a valid nonempty `WW_KOKKOS_DEVICE_ID` first, else the stored local rank; an invalid nonempty value warns and selects zero (`(v)`, `nl -ba kokkos/src/fortran_iface/snl1_shim.cpp | sed -n '95,102p;133,150p;199,238p'`).

## Harmless wrapper reproduction

The wrapper body was extracted from the checked-in source and run with shell `printf` children only. No MPI, WW3 executable, or GPU was run (`(v)`). Reproduce with:

```bash
python3 - <<'PY'
from pathlib import Path
import os, subprocess
source = Path('scripts/ww3-gpu.sh').read_text()
start = source.index("launch+=(bash -c '", source.index('run_model()')) + len("launch+=(bash -c '")
end = source.index("\n    ' ww3-gpu-rank", start)
wrapper = source[start:end]
child = ['bash', '-c', 'printf "child: CUDA_VISIBLE_DEVICES=%s WW_KOKKOS_DEVICE_ID=%s\\n" "$CUDA_VISIBLE_DEVICES" "$WW_KOKKOS_DEVICE_ID"']
uuids = 'GPU-22222222-2222-2222-2222-222222222222,GPU-11111111-1111-1111-1111-111111111111'
for parent, rank in [('3,1','0'),('3,1','1'),('3,1','2'),(uuids,'0'),(uuids,'1'),(uuids,'2')]:
    env = os.environ | {'CUDA_VISIBLE_DEVICES':parent, 'WW_KOKKOS_DEVICE_ID':'7', 'OMPI_COMM_WORLD_LOCAL_RANK':rank}
    result = subprocess.run(['bash','-c',wrapper,'ww3-gpu-rank',parent,*child],env=env,text=True,capture_output=True)
    print(f'parent={parent} rank={rank} rc={result.returncode}')
    print(result.stderr,end=''); print(result.stdout,end='')
PY
```

Observed mapping `(v)`: `3,1` maps local ranks `0 -> 3`, `1 -> 1`; rank `2` exits `64`. The full UUID list preserves its given order: `0 -> GPU-22222222-2222-2222-2222-222222222222`, `1 -> GPU-11111111-1111-1111-1111-111111111111`; rank `2` exits `64`. For both successful ranks, the child sees the selected single entry and `WW_KOKKOS_DEVICE_ID=0`, replacing the caller's test value `7`.

## Environment and wrapper-absent behavior

- The runner captures caller `CUDA_VISIBLE_DEVICES` as `mpi_cuda_devices` only for a non-build-only GPU run with `WW3GPU_MPI_RANKS` set (`scripts/ww3-gpu.sh:763-777`, `(v)`). It passes the wrapper into both the Fortran and Kokkos halves of the `--ww3-gpu` pair (`:1190-1205`, `(v)`). The wrapper reads `OMPI_COMM_WORLD_LOCAL_RANK`; a launcher that does not provide this Open MPI variable fails with exit `64` (`(v)`).
- `run_model` unsets the per-routine `WW_KOKKOS_*` flags and `WW_KOKKOS_PRESET` for both halves; on the Fortran half it also unsets `WW_KOKKOS_STRICT` and `WW_KOKKOS_VA_POISON` (`scripts/ww3-gpu.sh:1151-1176`, `(v)`). It does not unset `WW_KOKKOS_DEVICE_ID`; the rank wrapper replaces it with `0` when present. `KOKKOS_DEVICE_ID` is not read in the shim; the direct runtime effect of Kokkos' handling of that separate variable was not executed (`⚠`).
- When `mpi_cuda_devices` is empty, `run_model` adds no rank wrapper and leaves inherited `CUDA_VISIBLE_DEVICES` alone (`scripts/ww3-gpu.sh:1190-1205`, `(v)`). In the fork's `W3_MPI` path, Fortran still sends the node-local rank to the shim; absent `WW_KOKKOS_DEVICE_ID`, the shim selects that rank. Without the Fortran setter call, its initialized fallback is rank zero. A single visible GPU combined with a higher selected local ordinal may fail during Kokkos initialization; this runtime outcome was not tested (`⚠`).

## Validation

- Shell-only wrapper reproduction above: passed; exact mappings and exit codes recorded above (`(v)`).
- `nix shell nixpkgs#vale --command vale docs/log/2026-12-04-trace-gpu-device-ids.md docs/log/README.md`: 0 errors, 0 warnings, 0 suggestions (`(v)`, run on 2026-12-05).
- No MPI, WW3, or GPU execution was performed.
