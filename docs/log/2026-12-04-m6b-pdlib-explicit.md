# The PDLIB explicit paths run on Kokkos

Date, author, MPI plan M6b, 2026-12-04. Session: `42-m6b-pdlib-rest`.

## Question

Can the two explicit propagation branches of `W3WAVE` on the unstructured grid,
`PDLIB_W3XYPUG` (`w3profsmd_pdlib.F90:626-866` at the pin) and `PDLIB_EXPLICIT_BLOCK`
(`:6408-6685`), run their 2026-10-16 translations on the Fortran's own arrays under `MPI`,
with every MPI statement and the `DSEC21` pair kept Fortran and run in the translations'
order, without a copy of `VA` anywhere?

## What was done

Fork commits `af6c8669`, `4fbe32fe` and the restack `013821bd` on `ww3-gpu/m6b-pdlib-rest`, two commits on
`713ce210` (the merged unit M6); the `WW3/` pin moves to `013821bd`: the `W3WAVE` hunks routing the per-component branch (`w3wavemd.F90:2014`, loop over
`ISPEC`) to `W3KOKKOS_PDLIB_XYPUG` and the `FSTOTALEXP` branch (`w3wavemd.F90:2057`) to
`W3KOKKOS_PDLIB_EXPL` in `model/src/w3kokkos_pdlibmd.F90`, the per-branch support check in
`W3KOKKOS_PDLIB_SETUP`, the new `bind(C)` hooks `HK_XYPUG_MIN`/`HK_XYPUG_EXC`/`HK_EXPL_MIN`/
`HK_EXPL_EXC` and the boundary pass, `TARGET` attributes on `FLALL1-3`, `KELEM1-3`, `NM`,
`DTSI`, `ITER`, and `find_package(ww_kokkos 0.18)`. On this side: `ww_pdlib_explicit_setup`,
`ww_pdlib_xypug` and `ww_pdlib_expl_block` in `kokkos/src/fortran_iface/pdlib_shim.cpp` and
`pdlib_c.hpp` (ABI `0.18.0`), `parts.d/pdlib.txt` updated, the five `wired` rows of
`kokkos/ports.tsv` moved to yes with the five port reports updated, and
`switches/switch_lab_pdlib` committed: the one-line `PDLIB METIS` switch of the `ww3_tp2.19`
regtest, so the `W3_PDLIB` gate is reproducible (M6's gap, closed here).

## Commands and results

- `just kokkos-test serial-debug`, `just kokkos-test openmp-release`: 11/11 each,
  `pdlib_shim.cpp` compiled in both (v).
- `WW3GPU_SWITCH=switch_lab_pdlib bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only`,
  and the same with `WW3GPU_SWITCH=switch_lab_mpi` and with the default switch: each exit 0,
  `w3kokkos_pdlibmd.F90` compiled, `ww3_shel` linked (v). The `switch_lab_pdlib` run compiles
  the `W3_PDLIB` branch of the unit; the first run failed there on a missing `NSEALM` import
  and `C_ASSOCIATED` on `W3ADATMD` pointers in `PDLIB_EXPL_BIND`, fixed by `4fbe32fe`, and all
  three gates were rerun and passed after it.
- `python3 scripts/port_score.py --write` then `--check`; `vale` on every changed Markdown (v).

## Result

The explicit paths are wired behind `WW_KOKKOS_PDLIB` (opt-in, off by default, not under
`WW_KOKKOS_ALL`). `FSFCT` stays refused at setup (the translation bounds the `WII` loop to
`min(NE,npa)`, a departure awaiting the owner) and `FSNIMP` still reaches the Fortran `STOP`;
with `LCALC` false the Fortran reads stale heap bytes no C++ reproduces (`⚠`, the port
report). No model run, no regtest, no parity replay, no CUDA build of the fork (ADR-0016);
static parity rests on the 2026-10-16 GIMPLE/object comparisons of the translations.

## What it changes

M6b joins M6 in the wired set. The validation phase runs the PDLIB regtest entries
(`ww3_tp2.19`, and a switch with the explicit schemes) pair to pair with the Fortran;
`W3SRCE` batched under `PDLIB` and the refused `W3SPR4` per node stay open in the plan.

Restack, same day: main merged the resident REF1 batch and CUDA-aware XYP3 (`9c41cef1`);
this unit renumbers to PATCH.md section 42 and ABI 0.20, the fork branch merges that
pin (`be2aab18`, comment fix `013821bd`). Call sites unchanged.

h1, same day: the fork guard of `scripts/ww3-gpu.sh` exited 3 on this pin and on main's
(`9c41cef1`): the `TARGET` declarations the M6 wiring added to `w3parall.F90` and
`w3profsmd_pdlib.F90` (PATCH.md sections 39 and 42) had no `FILE` lines in
`parts.d/pdlib.txt`, so the guard counted them outside the KOKKOS patch. Both lines
added; the guard's diff pipeline, run standalone on `WW3-noaa/model` (exported at
`03adda91`) against `WW3/model` at the pin, flags the two files before the change and
nothing after it, and `bash scripts/ww3-gpu.sh --self-test` passes (v).
