# MPI unit M8, the in-process part: node-local rank and the thread budget - Plan

2026-12-04. Continuation asked by the owner ("continue working on ww3-gpu full GPU residence
port"). It works the remainder of unit M8 of [the MPI plan](2026-11-01-002-mpi-kokkos-plan.md).
M8's transport part is merged (CUDA-aware buffers,
[PATCH.md section 41](../../kokkos/src/fortran_iface/PATCH.md#41-cuda-aware-mpi-buffers-for-structured-xyp3)),
and the launcher part is merged (`scripts/ww3-gpu.sh` gives each local rank its own
`CUDA_VISIBLE_DEVICES` entry and sets `OMP_NUM_THREADS`, PR #262). What is left is the
in-process part: a production launcher that sets neither still puts every rank on device 0
and lets every rank's Kokkos OpenMP pool take every core.

## Goal

A `DIST MPI` build picks one device per node-local rank without launcher help, and caps the
Kokkos OpenMP pool at the cores per rank when `OMP_NUM_THREADS` is unset. No translated
arithmetic changes; the Fortran reference paths are untouched.

## The facts at the pin (all (v), read 2026-12-04 at `WW3@013821bd`)

- **One init call site.** `WW_KOKKOS_INIT ( -1 )` runs in `W3INIT`
  (`w3initmd.F90:754`), inside `#ifdef W3_KOKKOS`, after `W3IOGR`. `ww3_shel` calls `W3INIT`
  once (`ww3_shel.F90:1946`); `ww3_multi` calls it per grid (`wminitmd.F90:2433`, `:5529`),
  the same grid sequence on every rank, so a collective inside it is symmetric.
- **MPI symbols are present.** `W3INIT` does `use mpi_f08` under `W3_MPI`
  (`w3initmd.F90:461-463`) and already calls `MPI_COMM_SIZE`/`MPI_COMM_RANK` on
  `MPI_COMM_IN` (`:580-585`). `IERR_MPI` is a local (`:499`).
- **The shim ignores the communicator on purpose.** `ww_kokkos_init(int comm_f)` accepts
  and drops it; the device comes from `WW_KOKKOS_DEVICE_ID` (default 0) because deriving it
  from a communicator would link MPI into the kernel library
  (`kokkos/src/fortran_iface/ww_kokkos_c.hpp:60-71`, `snl1_shim.cpp:129-145`, `:196-199`).
  The plan keeps that property: Fortran computes the rank, C++ never calls MPI.
- **No thread count is set.** `Kokkos::initialize` receives only the device id
  (`snl1_shim.cpp:206-209`); each rank takes what the OpenMP environment gives it
  ([PRODUCTION_READINESS section 9](../PRODUCTION_READINESS_202610.md#9-openmp-inside-mpi-and-the-thread-budget)).
  The regtest driver divides threads itself (`regtests/cmake/run_entry.cmake:73-77`);
  `scripts/ww3-gpu.sh:677` sets `OMP_NUM_THREADS` for both runs.
- **The guard already allows the files.** `w3initmd.F90` and `w3kokkosmd.F90` are in the
  fixed `kokkos_patch` array (`scripts/ww3-gpu.sh:834-836`); no new `parts.d` FILE line.

## Design

1. **Fortran, `w3initmd.F90`**, in the existing 2.a.1 block, before `WW_KOKKOS_INIT`, under
   `#ifdef W3_MPI`: `MPI_COMM_SPLIT_TYPE` of `MPI_COMM_WORLD` with `MPI_COMM_TYPE_SHARED`,
   `MPI_COMM_RANK`/`MPI_COMM_SIZE` of the result, `MPI_COMM_FREE`, then
   `CALL WW_KOKKOS_LOCAL_RANK ( rank, size )`. `MPI_COMM_WORLD`, not `MPI_COMM_WAVE`: under
   `ww3_multi` the wave communicator is per grid, and two grids' ranks on one node still
   need distinct devices. A failed split calls `EXTCDE ( 1 )`, as the init error does.
   Non-MPI builds call nothing; the shim defaults stand (rank 0 of 1).
2. **Fortran, `w3kokkosmd.F90`**: the `bind(C)` interface of `ww_kokkos_local_rank`, two
   `INTEGER(C_INT), VALUE` arguments, beside `WW_KOKKOS_INIT`'s.
3. **C++, `snl1_shim.cpp` + `ww_kokkos_c.hpp`**: a new entry point
   `void ww_kokkos_local_rank(int rank, int nranks)` stores the pair (file-static, default
   0/1; an out-of-range pair is reported and ignored). In `ww_kokkos_init`, on a device
   backend, `WW_KOKKOS_DEVICE_ID` keeps priority; when it is unset the device id is the
   stored local rank. A rank beyond the device count fails in `Kokkos::initialize` and is
   reported as `WW_KOKKOS_ERR_RUNTIME`; the launcher then owes the rank a
   `CUDA_VISIBLE_DEVICES` entry or a `WW_KOKKOS_DEVICE_ID`, as `scripts/ww3-gpu.sh` already
   does. On the OpenMP backend, when `OMP_NUM_THREADS` is unset and the local size exceeds
   1, `settings.set_num_threads(max(1, hardware_concurrency / local_size))`
   (`std::thread::hardware_concurrency`, no new dependency). This caps the Kokkos pool
   only; WW3's own Fortran OpenMP regions keep the environment's count, so the Fortran
   reference run is unchanged.
4. **ABI.** A new entry point is added, `ww_kokkos_init`'s signature does not change:
   entry points are only added, so every older fork branch still links (the section-42
   rule). `ww_kokkos` moves to `0.21.0`; the fork asks `find_package(ww_kokkos 0.21)`.
   The plan's words "passed to `ww_kokkos_init`" are honoured by the setter that runs
   immediately before it; changing the init signature itself would break older fork
   branches against the new library.

## What this does not do

- No CUDA-aware transport change (section 41 is merged), no launcher change (PR #262 is
  merged), no `W3SRCE`-under-`PDLIB` work (the other open thread of the M6/M6b logs).
- No model run, no regtest, no `--gpu` run (ADR-0016, AGENTS.md). The CUDA compile of the
  new code is unproven on this Mac (no nvcc) ⚠; the workstation's CUDA build sweep
  ([log](../log/2026-12-04-cuda-build-sweep.md)) is the place to confirm it, and CI's h1
  proves the CPU build and the byte-identical smoke.

## Gates

- This machine: `bash scripts/ww3-gpu.sh --self-test`, `bash scripts/ww3_base.sh --self-test`
  (GNU userland PATH, `LC_ALL=C`), the fork-guard diff replica against `WW3-noaa/`,
  `python3 scripts/port_score.py --check` (no row moves), `vale` on every changed Markdown,
  `git diff --check`.
- CI after the push: h1 (`--ww3-gpu smoke --cpu`, pair to pair with `--ww3-noaa`) compiles
  both fork files and the shim and compares the outputs byte for byte.
- Workstation, later ⚠: the CUDA build sweep without the stub, then the supervised device
  runs of the MPI plan's workstation list.
