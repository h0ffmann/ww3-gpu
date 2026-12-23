# APPLY_BOUNDARY_CONDITION_KOKKOS

**Status on 2026-10-16:** Phase 1 translation only, as the owner requested.
WW3 did not call the Kokkos routine. No tests ran.

Sets the open-boundary spectra of an unstructured grid, interpolated in time, for the PDLIB
schemes; the body behind `PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK`'s `apply_boundary_condition` hook.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `APPLY_BOUNDARY_CONDITION`, `model/src/w3profsmd_pdlib.F90:5150-5336` at NOAA-EMC/WW3 `03adda91` |
| Kokkos code | [`../src/ww_kokkos/pdlib_boundary.hpp`](../src/ww_kokkos/pdlib_boundary.hpp), `apply_boundary_condition`; returns at once without `FLBPI` |
| C shim | none yet; `DSEC21` is computed on the host, only with `FLBPI` |
| Plan | [`NOAA_OPS_KOKKOS_PLAN_202610.md`](../../docs/NOAA_OPS_KOKKOS_PLAN_202610.md), batch A, issue #42 |

## Arithmetic

Reference: the `-O3` object of `w3profsmd_pdlib.F90` (`switch_PDLIB`), read by the translator and
a fresh reviewer, 2026-10-16.

- (v) Parallel over spectral components, serial over boundary points in order, so the last write
  wins; `maxss`/`minss` with the quotient as destination; four `mulss`/`addss` roundings in order.
- (v) The `ELSE` at `:5254-5256` is dead: `RD10`, `RD20` are read only under the second `IF (FLBPI)`.
- ⚠ CUDA compiled, never run.

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

The port did not run.
