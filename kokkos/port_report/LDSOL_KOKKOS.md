# LDSOL_KOKKOS

**Status on 2026-10-16:** Phase 1 translation only, as the owner requested.
WW3 did not call the Kokkos routine. No tests ran.

Solves `L x = y` for a lower triangular `L` stored in modified sparse row form (`al`, `jal`),
with the diagonal already inverted: `x(1) = y(1)*al(1)`, then for each row `k` the sum
`t = y(k) - sum al(j)*x(jal(j))` over the row's off-diagonal entries and `x(k) = al(k)*t`. A
SPARSKIT routine kept in `w3profsmd.F90`.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `ldsol`, `model/src/w3profsmd.F90:3302-3344` at NOAA-EMC/WW3 `03adda91`, 43 lines; no `#ifdef` inside it |
| Callers | none: `git -C WW3-noaa grep -nw ldsol` finds only the definition, its comments and the `PRIVATE ::` list at `w3profsmd.F90:61-63`, so nothing outside the module can call it either. Translated for completeness; it can never be exercised |
| Switches | The build includes `w3profsmd.F90` with `PR1`, `PR2` or `PR3` (`model/src/cmake/switches.json:117-125`). Nearly every switch file selects one of these options; with no caller, no regtest runs it |
| Kokkos code | [`../src/ww_kokkos/profs_ldsol.hpp`](../src/ww_kokkos/profs_ldsol.hpp), `ww::profs::ldsol`, `KOKKOS_INLINE_FUNCTION`, `double` as `REAL*8`, arrays 0-based holding the Fortran 1-based indices |
| C shim | none yet |
| Plan | issue #42, batch of the easiest routines left in Fortran |

## Arithmetic

The reference build used gfortran 16.2.0, `switch_lab_shrd` and WW3's CMake Release flags (`-O3`).
On 2026-10-16, a second build of `w3profsmd.F90` with `-fdump-tree-optimized-lineno` gave the same object.
The comparison used a temporary C++ unit with the openmp-release flags and `-ffp-contract=off`.

- (v) Same GIMPLE shape and the same double-precision operation sequence in both objects:
  `y(1)*al(1)` stored to `x(1)`; per row, `t` loaded from `y(k)` and kept in a register, the inner
  loop `t - al(j)*x(jal(j))` (one `mulsd`, one `subsd`), then `al(k)*t` stored to `x(k)`. SSE in
  the Fortran object, VEX in the C++ one from `-march=x86-64-v3`, the same IEEE operations; both
  products are commutative, so operand order cannot change bits.
- (v) No FMA, no reciprocal, no libm or libmvec call; neither object vectorised the routine
  (`-fopt-info-vec-optimized` reports nothing at `:3302-3344`).
- (v) `x(1)` is written before the `n` test in the object (`w3profsmd.F90:3333`), so the C++
  writes `x[0]` unconditionally too; with `n < 1` both write one element past an empty array ⚠
  (WW3's behaviour, kept).
- ⚠ CUDA not compiled.
- (v) Fresh review 2026-10-16: no defect. Recompiled `w3profsmd.F90` from `build_lab`'s
  `flags.make` in the pinned shell (disassembly identical to the CMake object) and compared
  `__w3profsmd_MOD_ldsol` with the C++ unit's GIMPLE and assembly instruction by instruction: the
  same three products and one subtraction per inner step, in the same order, with the same first
  source operand in each `mulsd`/`vmulsd` (so a NaN payload propagates from the same operand), no
  vectorisation and no library call on either side. Nothing changed.

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

The port did not run. Nothing in WW3 calls `ldsol`, so the WW3 regtests cannot exercise it.
