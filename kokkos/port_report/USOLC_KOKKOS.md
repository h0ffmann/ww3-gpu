# USOLC_KOKKOS

**Status on 2026-10-16:** Phase 1 translation only, as the owner requested.
WW3 did not call the Kokkos routine. No tests ran.

Solves `U x = y` with `U` unit upper triangular, stored in compressed sparse column form (`au`,
`jau`, `iau`, diagonal implied 1, not stored): `x` is set to `y`, then for each column `k` from `n`
down to 1 the value `x(k)` is subtracted, times the column's entries, from the rows they name.
A SPARSKIT routine kept in `w3profsmd.F90`.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `usolc`, `model/src/w3profsmd.F90:3581-3624` at NOAA-EMC/WW3 `03adda91`, 44 lines; no `#ifdef` inside it |
| Callers | none: `git -C WW3-noaa grep -nw usolc -- model/src` finds only the `PUBLIC` list (`w3profsmd.F90:64`), the module's index comment (`:2851`) and the routine itself. Translated for completeness; no WW3 run can exercise it |
| Switches | The build includes `w3profsmd.F90` with `PR1`, `PR2` or `PR3` (`model/src/cmake/switches.json:117-125`). Nearly every switch file selects one of these options. Compilation alone does not show that WW3 calls the routine |
| Kokkos code | [`../src/ww_kokkos/profs_usolc.hpp`](../src/ww_kokkos/profs_usolc.hpp), `ww::profs::usolc`, `KOKKOS_INLINE_FUNCTION`, `double` as `REAL*8`, arrays 0-based holding the Fortran 1-based indices |
| C shim | none yet |
| Plan | issue #42, batch of the easiest routines left in Fortran |

## Arithmetic

The reference build used gfortran 16.2.0, `switch_lab_shrd` and WW3's CMake Release flags (`-O3`).
On 2026-10-16, a second build of `w3profsmd.F90` with `-fdump-tree-optimized-lineno` gave the same object.
The comparison used a temporary C++ unit with the openmp-release flags and `-ffp-contract=off`.

- (v) Same double-precision sequence in both objects: per column `t` loaded once from `x(k)`
  (`:3615`), then per entry `x(jau(j)) = x(jau(j)) - (au(j) * t)` as one `mulsd` then one `subsd`,
  stored back before the next entry is loaded, in increasing `j`, columns from `n` down to 1
  (SSE in the Fortran object, VEX in the C++ one from `-march=x86-64-v3`, the same IEEE operations).
  The product is `au(j) * t` in the Fortran GIMPLE and `t * au[j]` in the C++; IEEE multiplication
  is commutative, so the bits are the same.
- (v) No FMA, no reciprocal, no libm or libmvec call.
- (v) Only the copy loop `x(k) = y(k)` (`:3611-3613`) is vectorised: 16-byte vectors in the
  Fortran object, 32-byte vectors with a runtime alias check in the C++ one. A copy has no
  rounding, so the vector width does not change bits. The elimination loop is scalar in both.
- ⚠ The Fortran assumes `x` and `y` do not overlap (dummy arguments); the C++ handles an overlap
  through its alias check. With distinct arrays, the only legal Fortran call, both agree.
- ⚠ If `jau(j)` equals the column `k` (a diagonal entry stored despite the unit diagonal), `x(k)`
  is updated after `t` was read and the update does not feed back into `t`; reproduced as written.
- ⚠ CUDA not compiled.
- (v) Fresh review 2026-10-16: no defect. Recompiled `w3profsmd.F90` under `switch_lab_shrd` (object identical to the CMake one) and the header in a throwaway unit; the GIMPLE and assembly of the elimination loop agree operation by operation (one `mulsd`/`vmulsd`, one `subsd`/`vsubsd`, `x(jau(j)) - t*au(j)`, scalar, no FMA), the copy loop only is vectorised; no `#ifdef` in the routine; nothing changed.

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

The port did not run. Nothing in WW3 calls `usolc`, so the WW3 regtests cannot exercise it.
