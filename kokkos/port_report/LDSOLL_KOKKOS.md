# LDSOLL_KOKKOS

**Status on 2026-10-16:** Phase 1 translation only, as the owner requested.
WW3 did not call the Kokkos routine. No tests ran.

Solves `L x = y` for a lower triangular `L` stored in modified sparse row form (`al`, `jal`, with
the diagonal `al(1:n)` already inverted) by level scheduling: for each level `ii` in turn, each row
`jrow = lev(i)` of that level takes the inner product of its off-diagonal entries with `x`,
`x(jrow) = (y(jrow) - sum al(k)*x(jal(k))) * al(jrow)`. A SPARSKIT routine kept in `w3profsmd.F90`.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `ldsoll`, `model/src/w3profsmd.F90:3439-3490` at NOAA-EMC/WW3 `03adda91`, 52 lines; no `#ifdef` inside it |
| Callers | none: `git -C WW3-noaa grep -n -i -w ldsoll -- model` finds only its definition, the `PRIVATE` list at `:61-65` and the index comment at `:2848`, so nothing outside the module can call it either. Translated for completeness; it can never be exercised |
| Switches | The build includes `w3profsmd.F90` with `PR1`, `PR2` or `PR3` (`model/src/cmake/switches.json:116-125`). Nearly every switch file selects one of these options, but no regtest can reach a routine nothing calls |
| Kokkos code | [`../src/ww_kokkos/profs_ldsoll.hpp`](../src/ww_kokkos/profs_ldsoll.hpp), `ww::profs::ldsoll`, `KOKKOS_INLINE_FUNCTION`, `double` as `REAL*8`, arrays 0-based holding the Fortran 1-based indices |
| C shim | none yet |
| Plan | issue #42, batch of the easiest routines left in Fortran |

## Arithmetic

The reference build used gfortran 16.2.0, `switch_lab_shrd` and WW3's CMake Release flags (`-O3`).
On 2026-10-16, a second build of `w3profsmd.F90` with `-fdump-tree-optimized-lineno` gave the same object.
The comparison used a temporary C++ unit with the openmp-release flags and `-ffp-contract=off`.

- (v) The GIMPLE of both has the same three floating-point operations: `al(k)*x(jal(k))` and
  `t - (al(k)*x(jal(k)))` (`:3483`), and `al(jrow)*t` (`:3485`; the C++ writes `t*al(jrow)`, a
  commuted product). The objects emit them as `mulsd`/`subsd`/`mulsd` (Fortran) and
  `vmulsd`/`vsubsd`/`vmulsd` (C++, `-march=x86-64-v3`) with the same first source in each
  (`x(jal(k))` for the inner product, `t` for the diagonal scaling), so even a NaN's payload
  is the same.
- (v) The inner product is a sequential sum in `k` order in both; neither object vectorises any
  loop of `ldsoll`. No FMA, no reciprocal, no libm or libmvec call.
- (v) The level loop is sequential in the Fortran and the row loop within a level, marked
  "PARALLEL loop" in a comment, is serial too (no OpenMP directive); the C++ keeps both serial.
- ⚠ CUDA not compiled.
- (v) Fresh review 2026-10-16: no defect. Recompiled `w3profsmd.F90` from `build_lab`'s flags (object identical to the CMake one) and the header in a throwaway unit with the openmp-release flags; the assembly of `ldsoll` matches operation by operation (load `x(jal(k))`, multiply by `al(k)`, subtract from `t`, multiply `t` by `al(jrow)`, same first source each time, loop bounds read once per loop, no vectorisation); no `#ifdef` in `:3439-3490`. Fixed only the header comment's loop cite, `:3476` to `:3472`.

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

The port did not run. Nothing in WW3 calls `ldsoll`, so the WW3 regtests cannot exercise it.
