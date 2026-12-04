# The second restart stream reads the resident `VA` on the host

Date, author, MPI plan M5, 2026-12-04. Session: `0936b8bf`.

## Question

Does the separate second restart output stream synchronize the resident spectrum before WW3's
Fortran restart writer reads it under MPI?

## What was done

At WW3 fork commit `35f5dbf9` on `ww3-gpu/mpi-m5-restart`, `W3WAVE`'s normal output path calls
`W3KOKKOS_VA_HOST_READ` before its MPI output requests (`w3wavemd.F90:2671-2675`). A second stream
at `J=8` can be due on its own. Its `W3IORS('HOT')` call reads `VA(1:NSPEC,JSEA)` in the MPI
writer (`w3iorsmd.F90:680-686`), but the caller previously synchronized `VA` only without MPI.
The caller now synchronizes before this restart write in every KOKKOS build. No restart arithmetic,
format, or Fortran I/O was changed.

The restart read is in `W3INIT` (`w3initmd.F90:1097`), before resident kernels access `VA`.
`W3IORS('READ')` fills the local columns, then clamps with `VA = MAX(0.,VA)`
(`w3iorsmd.F90:876`). The first resident kernel
copies the current host array to the device. The sync added here addresses the later independent
second-stream write, not initialization.

## Result

The call site now syncs the host `VA` before `W3IORS('HOT')` for the second restart stream, including
under `W3_MPI` (v, source comparison at the fork branch in this PR). Both requested CPU KOKKOS
build configurations completed successfully (v):

- Shared-memory: `WW3GPU_SWITCH=switch_lab_shrd bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only`
- MPI: `WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only`

Both completed with `ww3_shel` built successfully.

No runtime restart replay, byte comparison, regtest, or CUDA build/run is claimed (⚠).

## What it changes

The second restart stream can read current device results when it is due independently of the
normal output block. WW3 still performs the restart write in Fortran. The owner validation phase
must run a restart case with the second stream under MPI and compare restart bytes against the
Fortran path.
