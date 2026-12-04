# The node-local rank reaches the shim: M8 without launcher help

Date, agent, MPI plan M8 (in-process part), 2026-12-04. Session: `42-m8-local-rank`.

## Question

A `DIST MPI` build whose launcher sets no per-rank environment puts every rank on device 0
and lets every rank's Kokkos OpenMP pool take every core of the node
(`docs/PRODUCTION_READINESS_202610.md` sections 3 and 9). Can the process itself pick one
device per node-local rank and cap its pool, without linking MPI into the kernel library and
without touching the Fortran reference paths?

## What was done

Fork commit `41dccdfb` on `ww3-gpu/m8-local-rank`, on `013821bd` (the merged M6b pin); the
`WW3/` pin moves to `41dccdfb`. `W3INIT` splits `MPI_COMM_WORLD` with `MPI_COMM_TYPE_SHARED`
under `W3_MPI` (`w3initmd.F90:758-771`) and calls the new `bind(C)`
`WW_KOKKOS_LOCAL_RANK` before `WW_KOKKOS_INIT`; `w3kokkosmd.F90` gains the interface. On this
side: `ww_kokkos_local_rank` and `select_device_id` in `snl1_shim.cpp`, the thread budget in
`ww_kokkos_init` (`OMP_NUM_THREADS` unset, local size above 1:
`set_num_threads(max(1, hardware_concurrency / local_size))`, OpenMP backend only),
`ww_kokkos_c.hpp` and `kokkos/README.md` document the new selection order, ABI `0.21.0`
(additions only), PATCH.md section 43, the glossary rows of `ww_kokkos_local_rank`,
`MPI_COMM_SPLIT_TYPE` and the changed `WW_KOKKOS_DEVICE_ID` meaning, and the plan
`docs/plans/2026-12-04-002-m8-local-rank-plan.md`.

The design keeps the library MPI-free: Fortran does the split, C++ stores the pair. The
setter is a new entry point rather than a wider `ww_kokkos_init`, because entry points are
only added (the section-42 rule); older fork branches still link. `MPI_COMM_WORLD`, not
`MPI_COMM_WAVE`: under `ww3_multi` the wave communicator is per grid, and two grids' ranks
on one node still need distinct devices.

## Commands and results

- The fork-guard diff replica (`diff -rq WW3-noaa/model WW3/model`, the script's own sed and
  grep pipeline, the fixed `kokkos_patch` array plus the `parts.d` FILE lines): clean with
  the new fork tree; `w3initmd.F90` and `w3kokkosmd.F90` are in the fixed array, so no new
  FILE line (v).
- `bash scripts/ww3-gpu.sh --self-test`: ok. `bash scripts/ww3_base.sh --self-test`: ok
  (GNU userland PATH, `LC_ALL=C`) (v).
- `python3 scripts/port_score.py --write` then `--check`: only the C++ line count moved
  (70325 to 70367); no routine row changed (v).
- No compile on this machine: no Fortran toolchain, no nvcc ⚠. CI's h1
  (`--ww3-gpu smoke --cpu`, pair to pair with `--ww3-noaa`) is the CPU build and parity proof
  of this pin; the CUDA compile awaits the workstation's build sweep.

## Result

The device id is `WW_KOKKOS_DEVICE_ID` when set, else the node-local rank, else 0; a rank
beyond the device count stops at initialization with `WW_KOKKOS_ERR_RUNTIME`, and the
launcher owes it a `CUDA_VISIBLE_DEVICES` entry or a `WW_KOKKOS_DEVICE_ID`, as
`scripts/ww3-gpu.sh` already gives. The budget caps the Kokkos pool only; WW3's own Fortran
OpenMP regions keep the environment's count, so the Fortran reference run is unchanged. No
translated statement changed, no new copy of `VA` or any part of it. No model run, no
regtest, no parity replay on this machine, no CUDA build or run (ADR-0016).

## What it changes

M8's three parts are now all wired: the CUDA-aware transport (section 41), the launcher
(PR #262) and this in-process part. What M8 leaves is evidence, not code: the workstation's
CUDA build sweep without the stub, then the supervised device runs of the MPI plan's
workstation list. The other open thread of the M6/M6b logs, `W3SRCE` batched under `PDLIB`
and the refused `W3SPR4` per node, is untouched.

h1, same day: CI confirmed all 7 PR checks green on `71817e4` (h1 passed end to end in 4m41s,
the CPU build of the new fork wiring and the byte-identical smoke against the Fortran and
`--ww3-noaa`; the six ci.yml checks unaffected, including `runner.sh check-workflows` in the
lint job). The CUDA compile of `select_device_id` and the thread budget still awaits the
workstation sweep or the owner's dispatch of h2 ⚠.
