# TABU_TAUHF2_KOKKOS

**Phase 1 record:** Translation complete. Regtests awaited the ST4 checkpoint (ADR-0011).
The switch was `WW_KOKKOS_ST4_TABLES=1`. All flags default to 0. WW3 then runs the Fortran.

The sheltered high-frequency stress table `TAUHFT2(0:IUSTAR,0:IALPHA,0:ILEVTAIL)`, `DELTAIL`; it also overwrites `TAUHFT` (`:1741`, `:1778`), as the Fortran does.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `TABU_TAUHF2`, `model/src/w3src4md.F90:1598-1831` at `WW3@bb08623a` (the same lines at NOAA-EMC/WW3 `03adda91`) |
| Kokkos code | [`../src/ww_kokkos/st4_tabu_tauhf2.cpp`](../src/ww_kokkos/st4_tabu_tauhf2.cpp), a host function `tabu_tauhf2`, called by `insin4`; a `Kokkos::parallel_for` on `DefaultHostExecutionSpace` over the independent (K,L) elements (2026-10-17), every inner loop and sum in the Fortran's order |
| C shim | [`../src/fortran_iface/st4_shim.cpp`](../src/fortran_iface/st4_shim.cpp); parameters and arrays in [`st4_params.hpp`](../src/ww_kokkos/st4_params.hpp), [`st4_arrays.hpp`](../src/ww_kokkos/st4_arrays.hpp) |
| WW3 side | `w3kokkosmd.F90`, `w3initmd.F90`, `w3srcemd.F90` on the h0ffmann/WW3 branch `ww3-gpu/kokkos-st4` (`c9a6a0c6`); the `WW3/` pin still points to the earlier revision |
| Phase | 1: copy in, kernel, copy out, one point per call, inside `!$OMP CRITICAL (WW_KOKKOS_ST4)`; Kokkos::Serial inside an OpenMP region |
| Plan | [`ST4_KOKKOS_PLAN_202610.md`](../../docs/ST4_KOKKOS_PLAN_202610.md), issue #45 |

## Arithmetic

The reference is the `-O3` GIMPLE inventory of `w3src4md.F90` (WW3 CMake Release flags, gfortran 16.2, `switch_lab_shrd`; `-fdump-tree-optimized` on that one file, whose object `.text` was identical to the CMake build's (v)), not the source read by eye.

- (v) As `TABU_TAUHF`; no libmvec.

## Quirks kept

`DELTAIL = ALPHAM/ILEVTAIL` (`:1732`); `UST` not reset per I (`:1752`). The cache file `ST4TABUHF2.bin` (unit 993, `:1710-1821`) is not ported: the table is always computed, the Fortran's path when the file is absent.

## Host parallel loop

The (K,L) elements are independent at `:1749-1794`: `UST=UST0` per L (`:1752`) carries over I only within one (K,L), J is summed in order per element, and each writes only `TAUHFT(K,L)` and `TAUHFT2(K,L,0:ILEVTAIL)`. So they run in a host `parallel_for` with the Fortran's arithmetic per element unchanged: no reduction crosses elements, and the order of the elements does not enter any value. Host only: on a device `expf`/`logf`/`powf` are not glibc's (`AGENTS.md`, "Bit for bit"). (v) 2026-10-17: `ST4 tables rebuilt in C++: 0 values differ from the Fortran's` on smoke, full and coast with `--kokkos all` (which rebuilt the tables until commit d6b321af made `ST4_TABLES` opt-in) and `--kokkos SRCE,ST4_TABLES`, `switch_lab_ompg` and `switch_lab_shrd`, every output byte-identical to the Fortran of the same executable and to `--ww3-noaa`.

## Static parity

Reviewed with `INSIN4` (GIMPLE comparison): equal; g++ folds the `ZMU == 1` path to the same bits.

Precheck before the regtests, 2026-10-15, at `178c070` (v): a statement-by-statement diff of the
optimised GIMPLE of the C++ as `openmp-release` builds it (g++ 16.2, `-O3 -march=x86-64-v3
-ffp-contract=off`, the object identical to the CMake build's) against the Fortran's, plus both
compilers' vectoriser reports and the assembly: PASS. Every reduction is an in-order fold or
scalar on both sides, no FMA on either. Static parity is still ⚠: only the regtests prove it.

Edge cases, not on finite valid inputs:

- ⚠ The sign of zero at MIN/MAX was not read in the assembly.

## Benchmarks

The whole C++ table rebuild (`INSIN4` with `FLTABS`, of which `TABU_TAUHF2` is 101 x 201 x 51 x 250 = 259 million inner iterations) is the timer region `st4.tables.call` of `bash scripts/ww3-gpu.sh --ww3-gpu <case> --kokkos SRCE,ST4_TABLES --timers`. The runs below used `--kokkos all`, which rebuilt the tables until commit d6b321af made `ST4_TABLES` opt-in; one run each, Intel Core i9-14900 (32 threads), 2026-10-17 (v): serial before, host parallel after. Smoke 7.57 s before (load 7) and 0.44 s after (load 6); at load 42-55, smoke 15.56 s before and 0.83 s after, coast 15.38 s before and 0.90 s after. A fenced diagnostic of initialisation, not a kernel timing.

Kernel benchmarks: none. No timing without parity: nothing is timed before the ST4 regtest replay passes on the
same commit (`AGENTS.md`, "No timing without parity").

<a id="how-it-was-regtested"></a>

## WW3 regtests

Not yet. ST4 is one unit under [ADR-0011](../../docs/ADRs.md#adr-0011):
its checkpoint runs `just smoke-ww3-gpu`, `just full-ww3-gpu` and `just ww3-gpu-matrix` with
`WW3GPU_PHYSICS=ST4`, one flag at a time, after the CMake changes of
[`ST4_KOKKOS_PLAN_202610.md`](../../docs/ST4_KOKKOS_PLAN_202610.md) §10.3 and the `WW3/` pin bump
to `ww3-gpu/kokkos-st4`. Until then every parity statement above is ⚠. What did run, 2026-10-15
(v): `just kokkos-test serial-debug` and `openmp-release` (10/10 each; those tests are the intro
programs' and tools', the port has none, ADR-0010), the `cuda-release` preset compiled (never run),
and the fork branch `ww3-gpu/kokkos-st4` (`c9a6a0c6`) building and linking `ww3_shel` and
`ww3_grid` with `KOKKOS`, not run.
