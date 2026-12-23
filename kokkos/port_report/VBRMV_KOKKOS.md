# VBRMV_KOKKOS

**Status on 2026-10-16:** Phase 1 translation only, as the owner requested.
WW3 did not call the Kokkos routine. No tests ran.

Computes `b = A x` for a `REAL*8` matrix in variable block row (VBR) form: `kvstr(1:nr+1)` and
`kvstc(1:nc+1)` give the first row and column of each block row and block column, `ia(1:nr+1)`
points into the block column numbers `ja`, and `a` holds the dense blocks column by column, read
in storage order through the running counter `k`. A SPARSKIT routine (Y. Saad) kept in
`w3profsmd.F90`.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `vbrmv`, `model/src/w3profsmd.F90:3203-3251` at NOAA-EMC/WW3 `03adda91`, 49 lines; no `#ifdef` inside it |
| Callers | none: `git grep -wi vbrmv` in `model/src` finds only its definition, the module's `PRIVATE` list at `:63` and the index comment at `:2840`. It is translated for completeness and can never be exercised |
| Switches | The build includes `w3profsmd.F90` with `PR1`, `PR2` or `PR3` (`model/src/cmake/switches.json`). Nearly every switch file selects one of these options, including `switch_lab_shrd` |
| Kokkos code | [`../src/ww_kokkos/profs_vbrmv.hpp`](../src/ww_kokkos/profs_vbrmv.hpp), `ww::profs::vbrmv`, `KOKKOS_INLINE_FUNCTION`, `double` as `REAL*8`, arrays 0-based holding the Fortran 1-based indices; `ka` is declared and never read, in the Fortran as here |
| C shim | none yet |
| Plan | issue #42, batch of the easiest routines left in Fortran |

## Arithmetic

The reference build used gfortran 16.2.0, `switch_lab_shrd` and WW3's CMake Release flags (`-O3`).
On 2026-10-16, a second build of `w3profsmd.F90` with `-fdump-tree-optimized-lineno` gave the same object.
The comparison used a temporary C++ unit with the openmp-release flags and `-ffp-contract=off`.

- (v) The zeroing of `b(1:n)` (`:3231`) is vectorised in both objects (16-byte stores in the
  Fortran, 32-byte in the C++); every element gets `+0.0` either way.
- (v) The accumulation (`:3243`) is scalar in both: per element one multiply of `a(k)` and `xjj`
  (`mulsd` / `vmulsd`), then the product plus `b(ii)` (`addsd` / `vaddsd`, product as first
  operand in both) stored back to `b(ii)`, in the Fortran's order of `i`, `j`, `jj`, `ii`. `xjj`
  is loaded once per `jj` in both.
- (v) The bounds `ia(i+1)-1`, `kvstc(ja(j)+1)-1` and `kvstr(i+1)-1` are read once per loop entry,
  as the Fortran `DO` defines.
- (v) No FMA, no libm or libmvec call, no reduction.
- ⚠ Operand order of the multiply: the Fortran object computes `a(k) * xjj` (`a(k)` in the
  destination register), the C++ object `xjj * a(k)`; g++ emits the same instruction whichever
  order the source writes. The product's bits differ only when both operands are NaN with
  different payloads (x86 returns the first source's NaN).
- ⚠ CUDA not compiled.
- (v) Fresh review 2026-10-16: no defect. The Fortran object, recompiled from the `build_lab`
  `flags.make`, is identical to the CMake object; its `vbrmv` GIMPLE and assembly were compared
  with the C++ unit's operation by operation (zeroing, `a(k)*xjj` then product plus `b(ii)`, one
  `xjj` load per `jj`, one `a(k)` and `b(ii)` load per `ii`, so the memory order matches even if
  a caller aliased `b` with `x` or `a`). The multiply's operand order stays ⚠: g++ canonicalises
  it to `xjj * a(k)` whether the source writes `a[k - 1] * xjj` or loads `a(k)` into a local
  first (both tried), so it differs from the Fortran only when both operands are NaN.

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

The port did not run. Nothing in WW3 calls `vbrmv`, so no regtest can reach it.
