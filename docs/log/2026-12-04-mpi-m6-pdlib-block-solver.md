# The PDLIB block solver runs on Kokkos with its MPI hooks in Fortran

Date, author, MPI plan M6, 2026-12-04. Session: `42-m6-pdlib-shim`.

## Question

Can `PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK` (`w3profsmd_pdlib.F90:5463-6406` at the pin) run its
translated sweep on the Fortran's own arrays under `MPI`, with every MPI statement of the solver
kept Fortran and run in the solver's order, without a copy of `VA` anywhere?

## What was done

Fork commit `3ce5f323` on `ww3-gpu/m6-pdlib`, one commit on the pin `35f5dbf9`: a new wiring
unit `model/src/w3kokkos_pdlibmd.F90` (bind(C) interfaces, five Fortran `bind(C)` hooks and the
opt-in flag), a `W3WAVE` hunk routing the `PDLIB_W3XYPUG_BLOCK_IMPLICIT` call
(`w3wavemd.F90:2021`) behind `KOKKOS_PDLIB`, and `find_package(ww_kokkos 0.16)`. On this side:
`kokkos/src/fortran_iface/pdlib_shim.cpp` and `pdlib_c.hpp` with `ww_pdlib_jgs_setup` and
`ww_pdlib_jgs_solve`, `parts.d/pdlib.txt` (opt-in, not under `WW_KOKKOS_ALL`), the pdlib headers
made unmanaged (`pdlib_jgs_block.hpp`, `pdlib_jacobi_vec.hpp`, `pdlib_jacobi_spectral.hpp`,
`pdlib_params.hpp`, no arithmetic change), ABI `0.16.0`, and the six `wired` rows of
`kokkos/ports.tsv` moved to yes. Gates: `just kokkos-test serial-debug`, `just kokkos-test
openmp-release`, `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only` (default
`switch_lab_ompg`) and `WW3GPU_SWITCH=switch_lab_mpi` on the same command.

## Result

11/11 tests passed on both kokkos presets, with `pdlib_shim.cpp` compiled in each (v). Both CPU
KOKKOS builds finished and compiled `w3kokkos_pdlibmd.F90` and linked `ww3_shel` (v): the unit
guards its PDLIB-only parts with `#ifdef W3_PDLIB`, so a non-PDLIB build sees only the flag and
the refused setup. The solver runs on the host execution space in every build: under `W3_PDLIB`
the spectrum is not resident and `W3SRCE` stays Fortran, so setup returns `UNSUPPORTED` for a
device space and the model keeps the Fortran solver (v, by reading the branch; no run).

Not checked ⚠: no `switches/switch_lab_*` file names `PDLIB`, so the `W3_PDLIB` branch of the
unit was not compiled by these gates; no model ran; no regtest, no parity replay, no CUDA build.
Static parity rests on the 2026-10-16 GIMPLE/object comparison of the translation itself
(`kokkos/port_report/PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK_KOKKOS.md`); the wiring adds views over the
same storage and a chunked launch that keeps one thread per node.

## What it changes

M6 is built and wired behind `WW_KOKKOS_PDLIB` (default off). The owner's validation phase must
add or point at a `W3_PDLIB` with `W3_MPI` switch, compile the guarded branch, and run the PDLIB
regtest entries pair to pair with the Fortran; WW3's own non-reproducibility of a PDLIB restart
under MPI (`CONTRIBUTING.md`, "Is WW3 deterministic enough") stays a caveat for that run.
`W3SRCE` batched under `PDLIB`, the explicit block and `W3SPR4` per node remain open in the plan.
