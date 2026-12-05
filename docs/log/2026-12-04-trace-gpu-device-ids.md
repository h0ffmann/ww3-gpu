# Trace GPU device IDs after the single-run launcher masks each rank

2026-12-04, agent, #297 (MPI preparation queue #286; source runner scope, separate from matrix launcher #285).

## Question

When `scripts/ww3-gpu.sh` launches an MPI CUDA run (`WW3GPU_MPI_RANKS` with `--gpu`), how does a parent `CUDA_VISIBLE_DEVICES` list map through `run_model`, the per-rank wrapper, the Fortran rank setter at `WW3@30cd0999`, and `snl1_shim.cpp` to the device index passed to `Kokkos::initialize`? Which environment overrides are consumed or replaced, and which fallback applies when the wrapper is absent?

## What was done

Static inspection of the source runner, shim, and fork pin on `ww3-gpu@f783275` with `WW3@30cd0999` (`(v)`, `git rev-parse --short HEAD` and `git -C WW3 rev-parse --short HEAD`), on Linux `7.0.0-44-generic` (`x86_64`), limited to source reading and shell reproduction:

- `scripts/ww3-gpu.sh:647-676` (parent `CUDA_VISIBLE_DEVICES` validation and `launch` array setup).
- `scripts/ww3-gpu.sh:1046-1103` (`run_model` environment scrubbing and the `ww3-gpu-rank` `bash -c` wrapper).
- `WW3/model/src/w3initmd.F90:751-774` and `WW3/model/src/w3kokkosmd.F90:325-345` at `WW3@30cd0999` (`MPI_COMM_SPLIT_TYPE`, `WW_KOKKOS_LOCAL_RANK`, and `WW_KOKKOS_INIT`).
- `kokkos/src/fortran_iface/snl1_shim.cpp:100-101,133-150,202-245` (`g_local_rank`, `select_device_id`, `ww_kokkos_local_rank`, and `ww_kokkos_init`).

Harmless shell-only reproduction extracting the exact wrapper body (`sed -n '1089,1098p' scripts/ww3-gpu.sh`) with `printf` as the child:

```bash
bash -c '
wrapper=$(sed -n "1089,1098p" scripts/ww3-gpu.sh)
run_case() {
  local parent="$1" rank="$2" preset="${3:-}"
  printf "=== parent=%s rank=%s preset_dev=%s ===\n" "$parent" "${rank:-<unset>}" "${preset:-<unset>}"
  (
    export CUDA_VISIBLE_DEVICES="$parent"
    if [ -n "$preset" ]; then export WW_KOKKOS_DEVICE_ID="$preset"; else unset WW_KOKKOS_DEVICE_ID; fi
    if [ "$rank" = "<unset>" ]; then unset OMPI_COMM_WORLD_LOCAL_RANK; else export OMPI_COMM_WORLD_LOCAL_RANK="$rank"; fi
    bash -c "$wrapper" ww3-gpu-rank "$parent" bash -c '\''printf "child: CUDA_VISIBLE_DEVICES=%s WW_KOKKOS_DEVICE_ID=%s\n" "$CUDA_VISIBLE_DEVICES" "$WW_KOKKOS_DEVICE_ID"'\''
  )
  printf "exit=%d\n" "$?"
}
run_case "3,1" "0" "7"
run_case "3,1" "1" "7"
run_case "3,1" "2" "7"
run_case "3,1" "-1" ""
run_case "3,1" "<unset>" ""
run_case "GPU-22222222-2222-2222-2222-222222222222,GPU-11111111-1111-1111-1111-111111111111" "0" ""
run_case "GPU-22222222-2222-2222-2222-222222222222,GPU-11111111-1111-1111-1111-111111111111" "1" ""
run_case "GPU-22222222-2222-2222-2222-222222222222,GPU-11111111-1111-1111-1111-111111111111" "2" ""
'
```

Also ran `bash scripts/ww3-gpu.sh --self-test` and `just vale docs/log/2026-12-04-trace-gpu-device-ids.md docs/log/README.md`.

## Result

### 1. End-to-end device ID trace

1. **Parent list validation (`scripts/ww3-gpu.sh:649-676`, `(v)`)**: when `WW3GPU_MPI_RANKS` is set, `device=gpu`, and `build_only` is empty, `mpi_cuda_devices` takes `${CUDA_VISIBLE_DEVICES:-}`. The list must match either comma-separated non-negative ordinals without leading zeros (`0|[1-9][0-9]*`) or comma-separated full GPU UUIDs (`GPU-[[:xdigit:]]{8}(-[[:xdigit:]]{4}){3}-[[:xdigit:]]{12}`), never mixed; the split count and case-insensitive unique count must both equal `WW3GPU_MPI_RANKS`. Otherwise the script exits `64`.
2. **Per-rank masking (`scripts/ww3-gpu.sh:1087-1103`, `(v)`)**: whenever `mpi_cuda_devices` is non-empty, `run_model` appends the inline `ww3-gpu-rank` wrapper to `launch` for both the Fortran (`k=0`) and Kokkos (`k=1`) halves of a `--ww3-gpu` pair. Each rank splits `$1` (`$mpi_cuda_devices`) on `,` in input order and reads `rank=${OMPI_COMM_WORLD_LOCAL_RANK:-}`. If `rank` fails `^(0|[1-9][0-9]{0,5})$` or satisfies `rank >= ${#ids[@]}`, the wrapper exits `64`. Otherwise it exports `CUDA_VISIBLE_DEVICES="${ids[rank]}"` and `WW_KOKKOS_DEVICE_ID=0`, logging `ww3-gpu: MPI local rank <rank> uses GPU <ids[rank]>` to stderr before `exec "$@"`.
3. **Fortran rank setter (`WW3/model/src/w3initmd.F90:758-773` and `w3kokkosmd.F90:331-345` at `WW3@30cd0999`, `(v)`)**: under `W3_KOKKOS` and `W3_MPI`, `W3INIT` splits `MPI_COMM_WORLD` with `MPI_COMM_TYPE_SHARED` and queries `KK_LOCAL_RANK` and `KK_LOCAL_SIZE`. After freeing `KK_COMM_LOCAL`, it calls `WW_KOKKOS_LOCAL_RANK(KK_LOCAL_RANK, KK_LOCAL_SIZE)` and then `WW_KOKKOS_INIT(-1)`. Any non-zero return triggers `EXTCDE(1)`.
4. **Shim selection (`kokkos/src/fortran_iface/snl1_shim.cpp:138-149,202-238`, `(v)`)**: `ww_kokkos_local_rank` stores `g_local_rank` and `g_local_size` when `0 <= rank < nranks` (otherwise prints a stderr warning and keeps `0` of `1`). Inside `ww_kokkos_init`, when compiled with `KOKKOS_ENABLE_CUDA` (or HIP or SYCL), `settings.set_device_id(select_device_id())` runs before `Kokkos::initialize(settings)`. Because `select_device_id()` checks `std::getenv("WW_KOKKOS_DEVICE_ID")` before falling back to `g_local_rank`, the wrapper's `WW_KOKKOS_DEVICE_ID=0` forces device index `0` on every rank, even though `g_local_rank` is `1`, `2`, and so on for higher local ranks.

Without `WW_KOKKOS_DEVICE_ID=0`, a masked rank with `g_local_rank > 0` would ask Kokkos for device index `g_local_rank` inside a process whose `CUDA_VISIBLE_DEVICES` exposes only one device (local CUDA ordinal `0`), which is expected to fail at `Kokkos::initialize` with `WW_KOKKOS_ERR_RUNTIME` (code `4`) and stop in `W3INIT` via `EXTCDE(1)` (runtime CUDA behavior not executed here `⚠`).

| Parent `CUDA_VISIBLE_DEVICES` | `OMPI_COMM_WORLD_LOCAL_RANK` | Wrapper outcome `(v)` | Child `CUDA_VISIBLE_DEVICES` `(v)` | Child `WW_KOKKOS_DEVICE_ID` `(v)` | `select_device_id()` -> Kokkos `device_id` `(v)` |
|---|---|---|---|---|---|
| `3,1` | `0` | `exec` child (exit `0`) | `3` | `0` (overwrote `7`) | `0` |
| `3,1` | `1` | `exec` child (exit `0`) | `1` | `0` (overwrote `7`) | `0` |
| `3,1` | `2` | exit `64` (out of range) | not launched | not launched | not reached |
| `3,1` | `-1` | exit `64` (regex reject) | not launched | not launched | not reached |
| `3,1` | unset | exit `64` (empty rank) | not launched | not launched | not reached |
| `GPU-2222...2222,GPU-1111...1111` | `0` | `exec` child (exit `0`) | `GPU-22222222-2222-2222-2222-222222222222` | `0` | `0` |
| `GPU-2222...2222,GPU-1111...1111` | `1` | `exec` child (exit `0`) | `GPU-11111111-1111-1111-1111-111111111111` | `0` | `0` |
| `GPU-2222...2222,GPU-1111...1111` | `2` | exit `64` (out of range) | not launched | not launched | not reached |

Order is preserved for both ordinals (`3` then `1`) and full GPU UUIDs (`GPU-2222...` then `GPU-1111...`), because the wrapper indexes the split array directly (`${ids[rank]}`) and never sorts it (`scripts/ww3-gpu.sh:1089,1096`, `(v)`).

### 2. Shell-only wrapper reproduction output

Observed output from the `bash -c` reproduction above (`(v)`, shell-only run):

```text
=== parent=3,1 rank=0 preset_dev=7 ===
ww3-gpu: MPI local rank 0 uses GPU 3
child: CUDA_VISIBLE_DEVICES=3 WW_KOKKOS_DEVICE_ID=0
exit=0
=== parent=3,1 rank=1 preset_dev=7 ===
ww3-gpu: MPI local rank 1 uses GPU 1
child: CUDA_VISIBLE_DEVICES=1 WW_KOKKOS_DEVICE_ID=0
exit=0
=== parent=3,1 rank=2 preset_dev=7 ===
ww3-gpu: no GPU assignment for Open MPI local rank 2
exit=64
=== parent=3,1 rank=-1 preset_dev=<unset> ===
ww3-gpu: no GPU assignment for Open MPI local rank -1
exit=64
=== parent=3,1 rank=<unset> preset_dev=<unset> ===
ww3-gpu: no GPU assignment for Open MPI local rank 
exit=64
=== parent=GPU-22222222-2222-2222-2222-222222222222,GPU-11111111-1111-1111-1111-111111111111 rank=0 preset_dev=<unset> ===
ww3-gpu: MPI local rank 0 uses GPU GPU-22222222-2222-2222-2222-222222222222
child: CUDA_VISIBLE_DEVICES=GPU-22222222-2222-2222-2222-222222222222 WW_KOKKOS_DEVICE_ID=0
exit=0
=== parent=GPU-22222222-2222-2222-2222-222222222222,GPU-11111111-1111-1111-1111-111111111111 rank=1 preset_dev=<unset> ===
ww3-gpu: MPI local rank 1 uses GPU GPU-11111111-1111-1111-1111-111111111111
child: CUDA_VISIBLE_DEVICES=GPU-11111111-1111-1111-1111-111111111111 WW_KOKKOS_DEVICE_ID=0
exit=0
=== parent=GPU-22222222-2222-2222-2222-222222222222,GPU-11111111-1111-1111-1111-111111111111 rank=2 preset_dev=<unset> ===
ww3-gpu: no GPU assignment for Open MPI local rank 2
exit=64
```

### 3. Environment overrides and wrapper-absent fallback

- **Consumed by `scripts/ww3-gpu.sh` before `run_model` (`(v)`)**:
  - `WW3GPU_MPI_RANKS` (`scripts/ww3-gpu.sh:649`): enables `launch` and triggers `CUDA_VISIBLE_DEVICES` validation under `--gpu`.
  - `WW3GPU_MPI_PREFIX` (`scripts/ww3-gpu.sh:634-645`): exported as canonical path; picks `$mpi_prefix/bin/mpirun`.
  - `CUDA_VISIBLE_DEVICES` (`scripts/ww3-gpu.sh:661`): captured into `mpi_cuda_devices` when `WW3GPU_MPI_RANKS` is set, `device=gpu`, and `build_only` is empty.
  - `OMP_NUM_THREADS` (`scripts/ww3-gpu.sh:678`): exported to `max(1, nproc / WW3GPU_MPI_RANKS)` if unset; kept if already set.
  - `OMP_PROC_BIND` (`scripts/ww3-gpu.sh:1102`): passed as `false` to `ww3_shel` if unset; kept if already set.
- **Consumed or replaced by the `ww3-gpu-rank` wrapper (`scripts/ww3-gpu.sh:1088-1099`, `(v)`)**:
  - `OMPI_COMM_WORLD_LOCAL_RANK`: consumed (read-only) to index `ids`. Any non-Open MPI launcher that does not export this variable hits the empty-rank exit `64`.
  - `CUDA_VISIBLE_DEVICES`: replaced per rank with `"${ids[rank]}"`.
  - `WW_KOKKOS_DEVICE_ID`: unconditionally replaced with `0`; any caller-supplied value is discarded.
- **Unset or untouched by `run_model` (`scripts/ww3-gpu.sh:1053-1068,1102`, `(v)`)**:
  - `WW_KOKKOS_DEVICE_ID` is not in the `unset` list (`all_parts`, `WW_KOKKOS_PRESET`, plus `WW_KOKKOS_STRICT` and `WW_KOKKOS_VA_POISON` for `k=0`).
  - `KOKKOS_DEVICE_ID` is neither checked nor unset by `scripts/ww3-gpu.sh` or `snl1_shim.cpp`; `ww_kokkos_init` passes an explicit integer via `settings.set_device_id(select_device_id())` (`snl1_shim.cpp:225`), which is expected to supersede Kokkos's own environment default (not executed at runtime `⚠`).
- **Fallback when the wrapper is absent** (single-rank `--gpu` without `WW3GPU_MPI_RANKS`, where `mpi_cuda_devices` is empty, or a direct `mpirun ... ww3_shel` launch outside `scripts/ww3-gpu.sh`, `(v)`):
  1. `CUDA_VISIBLE_DEVICES` is left as inherited from the caller.
  2. Under `W3_MPI`, `W3INIT` still splits `MPI_COMM_WORLD` with `MPI_COMM_TYPE_SHARED` and calls `WW_KOKKOS_LOCAL_RANK(KK_LOCAL_RANK, KK_LOCAL_SIZE)` before `WW_KOKKOS_INIT(-1)` (`w3initmd.F90:758-773`). Without `W3_MPI`, `WW_KOKKOS_LOCAL_RANK` is not called and `g_local_rank` stays `0` (`snl1_shim.cpp:100`).
  3. `select_device_id()` (`snl1_shim.cpp:138-149`) picks:
     - `WW_KOKKOS_DEVICE_ID` if set, non-empty, and a base-10 integer in `[0, 65535]` (note: one global `WW_KOKKOS_DEVICE_ID` exported across an unmasked multi-rank `mpirun` pins every rank to that same ordinal).
     - `0` with stderr warning `ww_kokkos: WW_KOKKOS_DEVICE_ID='...' is not a device id; using 0` if `WW_KOKKOS_DEVICE_ID` is set and non-empty but fails base-10 parsing or range `[0, 65535]`.
     - `g_local_rank` if `WW_KOKKOS_DEVICE_ID` is unset or empty (`""`), which equals `KK_LOCAL_RANK` under `W3_MPI` (assuming the parent `CUDA_VISIBLE_DEVICES` exposes at least `KK_LOCAL_SIZE` GPUs) and `0` otherwise.

### 4. Gates

- `bash scripts/ww3-gpu.sh --self-test`: `ww3-gpu self-test: ok` (`(v)`).
- `just vale docs/log/2026-12-04-trace-gpu-device-ids.md docs/log/README.md`: `0 errors, 0 warnings and 0 suggestions in 2 files` (`(v)`).

## What it changes

Nothing in code: the per-rank masking in `scripts/ww3-gpu.sh` (`CUDA_VISIBLE_DEVICES="${ids[rank]}"` plus `WW_KOKKOS_DEVICE_ID=0`) and `select_device_id()` in `snl1_shim.cpp` agree statically on `ww3-gpu@f783275` and `WW3@30cd0999`. Live multi-GPU CUDA execution and CUDA runtime `CUDA_VISIBLE_DEVICES` masking remain pending the validation phase (`⚠`, ADR-0016).
