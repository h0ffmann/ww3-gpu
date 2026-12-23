# PDLIB_W3XYPUG_KOKKOS

**Status:** ported, wired (unit M6b of
[docs/plans/2026-11-01-002-mpi-kokkos-plan.md](../../docs/plans/2026-11-01-002-mpi-kokkos-plan.md)).
WW3 at the fork branch `ww3-gpu/m6b-pdlib-rest` calls it behind `WW_KOKKOS_PDLIB`
(opt-in, [PATCH.md section 42](../src/fortran_iface/PATCH.md)); the build gates ran, no model
run and no regtest (ADR-0016).
Call site: `w3wavemd.F90:2014` at fork `013821bd` -> `W3KOKKOS_PDLIB_XYPUG`
(`model/src/w3kokkos_pdlibmd.F90:591-602`) -> `ww_pdlib_xypug` (`kokkos/src/fortran_iface/pdlib_shim.cpp`).


The per-component driver of the explicit unstructured-grid schemes: it turns `VA` into the
action `AC`, builds the advection velocities, calls the selected scheme
([N](PDLIB_W3XYPFSN2_KOKKOS.md), [PSI](PDLIB_W3XYPFSPSI2_KOKKOS.md) or
[FCT](PDLIB_W3XYPFSFCT2_KOKKOS.md)) and stores the result back into `VA`, under `PDLIB`.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `PDLIB_W3XYPUG`, `model/src/w3profsmd_pdlib.F90:626-866` at NOAA-EMC/WW3 `03adda91`; its `REF1` object is the plain one plus padding, so `kRef1` only reaches the schemes |
| Kokkos code | [`../src/ww_kokkos/pdlib_w3xypug.hpp`](../src/ww_kokkos/pdlib_w3xypug.hpp), `pdlib_w3xypug<kRef1>`; returns `kXypugStopFsnimp` where the Fortran stops for `FSNIMP` (`:837`), with `VA` untouched |
| C shim | `ww_pdlib_xypug` of `kokkos/src/fortran_iface/pdlib_shim.cpp` (unit M6b); `boundary_times` (the two `DSEC21`, only with `FLBPI`) is a host callable, and `allreduce_min` and `exchange` pass through to the scheme. nvcc refuses local lambdas as callables, so the shim passes named functors; the caller is `W3KOKKOS_PDLIB_XYPUG` (fork `w3kokkos_pdlibmd.F90`, PATCH.md section 42) |
| Plan | [`NOAA_OPS_KOKKOS_PLAN_202610.md`](../../docs/NOAA_OPS_KOKKOS_PLAN_202610.md), batch A, issue #42 |

## Arithmetic

Reference: the `-O3` objects of `w3profsmd_pdlib.F90` for `switch_PDLIB` and with `REF1`
(gfortran 16.2), identical to the CMake builds', read by the translator and a fresh reviewer,
2026-10-16.

- (v) The first true flag selects the scheme, `FSN`, `FSPSI`, `FSFCT`, as at `:830-838`; with none set
  no scheme runs and `VA` is still written back, as in the Fortran.
- (v) `AC = (VA/CG)*CLATS`; `VLCFLX = (CG*CCOS)/CLATS`, `VLCFLY = CSIN*CG`; the current terms
  `(FACX*CX)/CLATS` added; `C = REAL(IOBDP_LOC)*VLCFL`; all `REAL`, no FMA.
- (v) The store `VA = MAX(0., CG/CLATS*AC)` (`:853-858`) is `divss`, `mulss`, then `maxss` with +0 as
  the source, so NaN and −0 store +0, in both objects.
- (v) `MAPSTA_HACK` is `.FALSE.` (`:113`) and never set; its branches are translated and its restore
  is serial. `VGX`, `VGY` are read only under `W3_MGP`, in no `PDLIB` switch. `JSEA = IP` is the
  Fortran's own assumption (`:762`), copied.
- ⚠ CUDA compiled (`sm_89`, `--fmad=false`; `max.f32` for the store), never run; `max.f32` on −0 taken
  from the PTX ISA, not re-read.

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

Wired 2026-12-04 (unit M6b): `just kokkos-test serial-debug` and `openmp-release` build the
shim; the fork built with `WW3GPU_SWITCH=switch_lab_pdlib bash scripts/ww3-gpu.sh --ww3-gpu full
--cpu --build-only`. No model run, no regtest (ADR-0016).
