# Multi-GPU rank binding and per-output `VA` sync under `MPI`

Date, author, MPI plan M8 / resident MPI outputs, 2026-12-04. Session:
`goal/42-m8-resident-mpi-outputs`.

## Question

What remained before a full `DIST MPI` run can keep `VA` resident on the GPU across output steps
and bind each node-local MPI rank to its own GPU without manual launcher scripts?

## What was done

Two changes, on fork branch `ww3-gpu/m8-resident-mpi-outputs` (from `4be55071`) and repository
branch `goal/42-m8-resident-mpi-outputs` (from `c705439`), advancing `ww_kokkos` to `0.19.0`
(`PATCH.md` section 41):

1. **M8 node-local rank binding and thread budget.** `W3KOKKOS_INIT_RUNTIME` in
   `model/src/w3kokkosmd.F90` splits `MPI_COMM_WAVE` with `MPI_COMM_SPLIT_TYPE`
   (`MPI_COMM_TYPE_SHARED`) under `W3_MPI` and passes `(comm, local_rank, local_size)` to the new
   `ww_kokkos_init_rank` entry point (`kokkos/src/fortran_iface/snl1_shim.cpp`,
   `ww_kokkos_c.hpp`). `WW_KOKKOS_DEVICE_ID` still takes precedence; when unset on a CUDA build,
   the shim binds `local_rank % n_dev` from `cudaGetDeviceCount`. On OpenMP builds with
   `local_size > 1` and neither `OMP_NUM_THREADS` nor `KOKKOS_NUM_THREADS` set, it budgets
   `max(1, hardware_concurrency / local_size)` threads per rank. `ww_kokkos_device_id()` exposes
   the bound device id to `W3KOKKOS_REPORT`. `ww_kokkos_init` stays compatible.
2. **Per-output `VA` sync under `W3_MPI`.** Removed the blanket `W3KOKKOS_VA_HOST_READ` at the
   top of `W3WAVE`'s output block (`w3wavemd.F90:2684-2689`) that copied the entire `VA` to the
   host on every output time under `MPI`. Gridded (`W3OUTG`) and partition (`W3CPRT`/`W3IOSF`)
   outputs now copy no `VA` when their Kokkos parts are active; point (`IRQPO1`), boundary
   (`IRQBP1`), and track (`W3IOTR`) outputs sync only this rank's columns via `W3KOKKOS_IOPE_READ`,
   `W3KOKKOS_IOBC_READ`, and `W3KOKKOS_IOTR_READ` when `KOKKOS_IOPE` is on (and `.NOT. LPDLIB`);
   only restarts (`IRQRS`/`W3IORS`) read the whole `VA`.

## Result

- (v) `just kokkos-test serial-debug`: 11/11.
- (v) `just kokkos-test openmp-release`: 11/11.
- (v) `cmake -S kokkos --preset cuda-release` and build under `picasso/labs/pratico#cuda`: compiled
  `snl1_shim.cpp` with `cudaGetDeviceCount` and linked all Kokkos targets.
- (v) `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only` on `switch_lab_shrd`,
  `WW3GPU_SWITCH=switch_lab_mpi`, and `WW3GPU_SWITCH=switch_lab_mpi_ref1`: all built `ww3_shel`
  against `ww_kokkos 0.19.0`.
- (v) `python3 scripts/port_score.py --check` and `vale` clean (0 errors).

## Not run

⚠ No multi-GPU run, no `DIST MPI` runtime parity replay, no `WW_KOKKOS_VA_COUNT=1` measurement
before and after, and no WW3 regtest matrix run (postponed to the owner's validation phase per
ADR-0016 and ADR-0020).
