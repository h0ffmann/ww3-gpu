# Verification of CPU thread division among local MPI ranks

2026-12-04, agent, #299 (MPI-24, queue #286). Baseline: `f783275`, `WW3@30cd0999`.

## Question

Three places in `ww3-gpu` compute a per-rank CPU thread count for MPI runs: the launcher budget in `scripts/ww3-gpu.sh`, the matrix entry calculation in `regtests/cmake/run_entry.cmake`, and the in-process fallback in `kokkos/src/fortran_iface/snl1_shim.cpp`. Each takes different inputs. Which one applies in each invocation mode, what happens for unset, overridden, indivisible, and oversubscribed core counts, and what do WW3's own Fortran OpenMP regions see?

## What was done

Static inspection of `f783275` and `WW3@30cd0999` on a 32-thread Linux host (`nproc=32`, `nproc --all=32`), plus reproduction via existing tooling fixtures, shell arithmetic, and `cmake -DDRY_RUN=ON` (no WW3 regtest execution and no GPU run; ADR-0016).

Inspected code ranges:

- `scripts/ww3-gpu.sh:380-382, 629-633, 649-682, 1102`
- `justfile:152, 158-159, 176, 182`
- `regtests/CMakeLists.txt:84-90`
- `regtests/cmake/run_entry.cmake:78-100, 157`
- `regtests/cmake/ww3gpu_common.cmake:461-473`
- `kokkos/src/fortran_iface/snl1_shim.cpp:100-101, 159-165, 202-238, 368-416`
- `WW3/model/src/w3initmd.F90:758-772` (`WW3@30cd0999`)
- `WW3/model/src/w3wavemd.F90:1646, 1791, 1901, 2330, 2470, 4096` (`WW3@30cd0999`)
- `WW3/regtests/bin/run_cmake_test:1491-1521` (`WW3@30cd0999`)
- `WW3/regtests/bin/matrix.base:1305` (`WW3@30cd0999`)

Commands run:

```bash
bash scripts/ww3-gpu.sh --self-test
# -> ww3-gpu self-test: ok (v)

nix develop /home/hoffmann/code/ww3-gpu/picasso/labs/pratico#ww3 --command \
  cmake -P regtests/cmake/selftest.cmake
# -> ww3gpu_matrix self-test: ok (WW3@30cd0999: 99 serial, 50 omp, 161 mpi, 310 all) (v)
```

Shell arithmetic reproduction of `scripts/ww3-gpu.sh:677-678`:

```bash
for spec in unset_even:32:4:__UNSET__ override:32:4:6 empty_override:32:4: indivisible:10:4:__UNSET__ more_ranks:4:8:__UNSET__; do
  IFS=: read -r label ncpu ranks omp_in <<<"$spec"
  ( if [ "$omp_in" = "__UNSET__" ]; then unset OMP_NUM_THREADS; else export OMP_NUM_THREADS="$omp_in"; fi
    threads="$(( ncpu / ranks ))"
    export OMP_NUM_THREADS="${OMP_NUM_THREADS:-$(( threads > 0 ? threads : 1 ))}"
    echo "$label: ncpu=$ncpu ranks=$ranks in=$omp_in -> OMP_NUM_THREADS=$OMP_NUM_THREADS" )
done
```

CMake dry-run reproduction of `regtests/cmake/run_entry.cmake:78-100` on a hybrid `MPI` + `OMPH` entry (`ww3_ts3`, `-s ST1_PR1_MPI_OMPH -f -p $mpi -n $nr -t $nth`, `WW3/regtests/bin/matrix.base:1305`):

```bash
nix develop /home/hoffmann/code/ww3-gpu/picasso/labs/pratico#ww3 --command \
  cmake -DCONFIG=<cfg.cmake> -DN=1 -DTEST=ww3_ts3 \
    -DOPTS='-s ST1_PR1_MPI_OMPH -f -p $mpi -n $nr -t $nth' \
    -DDRY_RUN=ON -P regtests/cmake/run_entry.cmake
```

## Result

### Which mechanism applies

1. **`scripts/ww3-gpu.sh:649-682` (launcher budget)** applies when running `ww3-gpu.sh` with `WW3GPU_MPI_RANKS` set on an `MPI` switch. It computes `threads=$(( $(nproc) / WW3GPU_MPI_RANKS ))` and exports `OMP_NUM_THREADS="${OMP_NUM_THREADS:-$(( threads > 0 ? threads : 1 ))}"` (`:677-678`). Because `OMP_NUM_THREADS` is exported, every rank in the Fortran, Kokkos, and paired `--ww3-noaa` (`:1258`) runs inherits it, and `snl1_shim.cpp:231` skips its fallback (v). When `WW3GPU_MPI_RANKS` is unset on an `MPI` switch (`:680-682`), one rank runs directly without `mpirun` and without setting `OMP_NUM_THREADS`; `g_local_size` is `1`, so the shim fallback also stays inactive (v). `KOKKOS_NUM_THREADS` is rejected with exit 64 in `--ww3-gpu` mode (`:380-382`) so both halves of a comparison share `OMP_NUM_THREADS` (v).
2. **`regtests/cmake/run_entry.cmake:78-96` (matrix entry budget)** applies to every CTest entry of `regtests/`. Its input is not whole-node `nproc`, but the per-entry budget `WW3GPU_OMP_THREADS`: by default `max(1, NUMBER_OF_LOGICAL_CORES / 8)` in `regtests/CMakeLists.txt:84-89`, or `max(1, $(nproc --all) / jobs)` when configured via `just ww3-gpu-matrix` (`justfile:152, 158-159, 176, 182`). If `"-p"` is in `OPTS`, `run_entry.cmake:84-89` sets `thr = max(1, WW3GPU_OMP_THREADS / WW3GPU_MPI_RANKS)` (default `WW3GPU_MPI_RANKS=4`); otherwise `thr = WW3GPU_OMP_THREADS`. Line `:90` executes `set(ENV{OMP_NUM_THREADS} "${thr}")`, which unconditionally overwrites any caller `OMP_NUM_THREADS` (v). `ww3gpu_entry_args` (`regtests/cmake/ww3gpu_common.cmake:461-473`) also expands `$nth` and `$nth1` to `thr` and `$np` and `$nr` to `WW3GPU_MPI_RANKS` on `-p` lines, so `WW3/regtests/bin/run_cmake_test:1511` passes `/usr/bin/env OMP_NUM_THREADS=$nthrd` with the same `thr` (v). Because `ENV{OMP_NUM_THREADS}` is always set, the shim fallback never runs under the matrix (v).
3. **`kokkos/src/fortran_iface/snl1_shim.cpp:227-238` (in-process fallback)** applies only on `KOKKOS_ENABLE_OPENMP` builds invoked directly (outside `ww3-gpu.sh` and `run_entry.cmake`) with more than one rank on the same node (`g_local_size > 1`, supplied by `MPI_COMM_SPLIT_TYPE(..., MPI_COMM_TYPE_SHARED, ...)` in `WW3/model/src/w3initmd.F90:764-770`) AND `std::getenv("OMP_NUM_THREADS") == nullptr` (v). It calls `settings.set_num_threads(std::max(1, static_cast<int>(hw) / g_local_size))` using `hw = std::thread::hardware_concurrency()` when `hw > 0`. Unlike bash `${OMP_NUM_THREADS:-...}`, an empty `OMP_NUM_THREADS=""` yields a non-null `getenv` pointer, so the shim skips `set_num_threads` (v).

### Inputs and resulting per-rank thread counts

| Mechanism | Code range | Case | Inputs | Per-rank threads | Total threads (local) | Verified by |
|---|---|---|---|---|---|---|
| `scripts/ww3-gpu.sh` | `:677-678` | Unset (divisible) | `nproc=32`, `WW3GPU_MPI_RANKS=4`, `OMP_NUM_THREADS` unset | `8` | `32` | Shell arithmetic (v) |
| `scripts/ww3-gpu.sh` | `:677-678` | Explicit override | `nproc=32`, `WW3GPU_MPI_RANKS=4`, `OMP_NUM_THREADS=6` | `6` | `24` | Shell arithmetic (v) |
| `scripts/ww3-gpu.sh` | `:677-678` | Empty override | `nproc=32`, `WW3GPU_MPI_RANKS=4`, `OMP_NUM_THREADS=""` | `8` | `32` | Shell arithmetic (v) |
| `scripts/ww3-gpu.sh` | `:677-678` | Indivisible cores | `nproc=10`, `WW3GPU_MPI_RANKS=4`, `OMP_NUM_THREADS` unset | `2` | `8` | Shell arithmetic (v) |
| `scripts/ww3-gpu.sh` | `:677-678` | Ranks > cores | `nproc=4`, `WW3GPU_MPI_RANKS=8`, `OMP_NUM_THREADS` unset | `1` | `8` (2x oversub.) | Shell arithmetic (v) |
| `run_entry.cmake` | `:83-90` | Default (`-p`, 32 cores, 8 jobs) | `WW3GPU_OMP_THREADS=4`, `WW3GPU_MPI_RANKS=4`, `OMP_NUM_THREADS` unset | `1` (`-t 1`) | `4` per entry | `cmake -DDRY_RUN=ON` (v) |
| `run_entry.cmake` | `:83-90` | Caller `OMP_NUM_THREADS` set | `WW3GPU_OMP_THREADS=8`, `WW3GPU_MPI_RANKS=4`, `OMP_NUM_THREADS=99` | `2` (`-t 2`, caller overwritten) | `8` per entry | `cmake -DDRY_RUN=ON` (v) |
| `run_entry.cmake` | `:83-90` | Explicit budget override | `WW3GPU_OMP_THREADS=12`, `WW3GPU_MPI_RANKS=4`, `-p` | `3` (`-t 3`) | `12` per entry | `cmake -DDRY_RUN=ON` (v) |
| `run_entry.cmake` | `:83-90` | Indivisible entry budget | `WW3GPU_OMP_THREADS=10`, `WW3GPU_MPI_RANKS=4`, `-p` | `2` (`-t 2`) | `8` per entry | `cmake -DDRY_RUN=ON` (v) |
| `run_entry.cmake` | `:83-90` | Ranks > entry budget | `WW3GPU_OMP_THREADS=2`, `WW3GPU_MPI_RANKS=4`, `-p` | `1` (`-t 1`) | `4` per entry | `cmake -DDRY_RUN=ON` (v) |
| `run_entry.cmake` | `:83-90` | Entry without `-p` | `WW3GPU_OMP_THREADS=8`, `WW3GPU_MPI_RANKS=4`, no `-p` | `8` (not divided) | `8` per entry | `cmake -DDRY_RUN=ON` (v) |
| `snl1_shim.cpp` | `:231-236` | Unset, `g_local_size > 1` | `hw=32`, `g_local_size=4`, `OMP_NUM_THREADS` unset | `8` (Kokkos pool) | `32` | Static inspection (v); runtime ⚠ |
| `snl1_shim.cpp` | `:231-236` | Explicit override | `hw=32`, `g_local_size=4`, `OMP_NUM_THREADS=6` | Skipped (Kokkos reads env `6`) | `24` | Static inspection (v); runtime ⚠ |
| `snl1_shim.cpp` | `:231-236` | Indivisible cores | `hw=10`, `g_local_size=4`, `OMP_NUM_THREADS` unset | `2` (Kokkos pool) | `8` | Static inspection (v); runtime ⚠ |
| `snl1_shim.cpp` | `:231-236` | Ranks > cores | `hw=4`, `g_local_size=8`, `OMP_NUM_THREADS` unset | `1` (Kokkos pool) | `8` (2x oversub.) | Static inspection (v); runtime ⚠ |

### Effect on WW3's own Fortran OpenMP regions

- **When `OMP_NUM_THREADS` is set** (always under `scripts/ww3-gpu.sh` with `WW3GPU_MPI_RANKS` and always under `run_entry.cmake`): WW3's Fortran OpenMP regions (such as `!$OMP PARALLEL` in `WW3/model/src/w3wavemd.F90:1646, 1791, 1901, 2330, 2470, 4096` under `OMPG`/`OMPH`) and Kokkos' OpenMP backend read the same `OMP_NUM_THREADS` environment variable (v). No lab switch in `switches/switch_lab_*` combines `MPI` with `OMPG` or `OMPH` (v, `grep -H OMP switches/switch_lab_*`), but `WW3/regtests/bin/matrix.base` contains hybrid `MPI` + `OMPH` entries such as `matrix.base:1305` (`ST1_PR1_MPI_OMPH`) (v).
- **When `OMP_NUM_THREADS` is unset and the shim fallback triggers** (direct `mpirun` with `g_local_size > 1`): `snl1_shim.cpp:231-236` sets only `Kokkos::InitializationSettings::set_num_threads(...)` and does not write `OMP_NUM_THREADS` into the process environment (`snl1_shim.cpp:229-230`) (v). WW3's Fortran OpenMP regions therefore see `OMP_NUM_THREADS` as unset and keep the OpenMP runtime's default (all host cores per rank unless `Kokkos::initialize` calls `omp_set_num_threads` globally; runtime behavior not executed here ⚠).
- **Nested OpenMP inside `W3WAVE`**: when `W3SNL1` is called from inside a Fortran `!$OMP PARALLEL` region (`omp_get_level() > 0`), `snl1_shim.cpp:159-165, 368-416` dispatches on `Kokkos::Serial` when compiled with `WW_SNL1_SERIAL_NESTED` (v). `run_entry.cmake:94-96` sets `OMP_MAX_ACTIVE_LEVELS=2` only when `WW3GPU_OMP_NESTED=ON` (default `OFF`) (v).

### Affinity and scheduler partitioning

- `scripts/ww3-gpu.sh:656` launches with `mpirun -n "$WW3GPU_MPI_RANKS" --bind-to none`, and `:1102` defaults `OMP_PROC_BIND` to `false` when unset (v). Neither script nor launcher partitions CPUs across ranks.
- `regtests/cmake/run_entry.cmake:91-93` defaults `OMP_PROC_BIND` to `false` when unset, preserving any caller value (v). `WW3/regtests/bin/run_cmake_test:1491-1514` runs `mpirun -np $nproc` without `--bind-to none` (adding `omplace -nt $nthrd` only if `omplace` is on `PATH`, or `-d $nthrd` under `alps`) (v). Whether Open MPI's default binding under `run_cmake_test` restricts ranks to disjoint cores or sockets is runtime-dependent and not tested here ⚠.
- `kokkos/src/fortran_iface/snl1_shim.cpp:223-238` sets no thread affinity, `OMP_PROC_BIND`, or `OMP_PLACES` (v).

## What it changes

Nothing in code or defaults. This entry records the precedence and edge cases of all three CPU thread-division paths for #299 (MPI-24) so later MPI CPU and hybrid validation runs set `OMP_NUM_THREADS` or `WW3GPU_OMP_THREADS` intentionally rather than assuming all three share the same inputs or override rules.
