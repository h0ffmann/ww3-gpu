# PDLIB_W3XYPFSN2_KOKKOS

**Status:** ported, wired (unit M6b of
[docs/plans/2026-11-01-002-mpi-kokkos-plan.md](../../docs/plans/2026-11-01-002-mpi-kokkos-plan.md)).
WW3 at the fork branch `ww3-gpu/m6b-pdlib-rest` calls it behind `WW_KOKKOS_PDLIB`
(opt-in, [PATCH.md section 42](../src/fortran_iface/PATCH.md)); the build gates ran, no model
run and no regtest (ADR-0016).
Call site: reached through `ww_pdlib_xypug`, called at `w3wavemd.F90:2014` at fork
`013821bd` (`model/src/w3kokkos_pdlibmd.F90:591-602`).


Explicit advection of one spectral component on the unstructured grid by the N scheme
(fluctuation splitting), with its CFL sub-stepping, called through `PDLIB_W3XYPUG` under `PDLIB`.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `PDLIB_W3XYPFSN2`, `model/src/w3profsmd_pdlib.F90:868-1200` at NOAA-EMC/WW3 `03adda91`, as `WW3/regtests/ww3_tp2.17/input/switch_PDLIB` compiles it |
| Kokkos code | [`../src/ww_kokkos/pdlib_fsn2.hpp`](../src/ww_kokkos/pdlib_fsn2.hpp) (stages and the driver `w3xypfsn2`) and the shared mesh struct [`../src/ww_kokkos/pdlib_params.hpp`](../src/ww_kokkos/pdlib_params.hpp) |
| C shim | run through `ww_pdlib_xypug` (`kokkos/src/fortran_iface/pdlib_shim.cpp`, unit M6b); the driver takes the MPI `ALLREDUCE(MIN)` (`:1063`, only with `LCALC`) and `PDLIB_exchange1DREAL` (`:1188`, after each sub-step) as host callables, outside every kernel |
| Plan | [`NOAA_OPS_KOKKOS_PLAN_202610.md`](../../docs/NOAA_OPS_KOKKOS_PLAN_202610.md), batch A, issue #42 |

## Arithmetic

The reference is the `-O3` object of `w3profsmd_pdlib.F90` (WW3's CMake Release flags,
gfortran 16.2, `switch_PDLIB`), rebuilt by the translator identical to the CMake build's, read as
GIMPLE and assembly by the translator and by a fresh reviewer, 2026-10-16.

- (v) Sums into nodes: the Fortran adds `KKSUM` (`:1051`) and `ST` (`:1112`) one element corner
  at a time onto a zeroed array; each node's elements come in increasing `IE`
  (`yowpdlibmain.F90:1478-1485,1507-1514`), so the C++, one thread per node walking `IE_CELL` from
  +0, makes the same additions in the same order, with no atomics. `UTILDE` keeps the `+ 0` of
  `SUM` and `DOT_PRODUCT`.
- (v) Two loops stay serial in the Fortran's order: the `LCALC` loop (`DTMAXEXP` carries from node
  to node into `CFLXYMAX`) and the boundary loop (two boundary points on one node keep the last
  store).
- (v) Precision as the object has it: arrays `REAL` (`rkind = 4`, `yowdatapool.F90:48`, MPI type
  `MPI_REAL4`), double only for `FL111..FL312` (`:1033-1038`), `DTMAXEXP`, `CFLXYMAX`, the `MOD`,
  `DTSI` and the `:1124` update; `:1025` and `:1065` narrowed to `divss` by `-O3`, as in the C++.
- (v) Every `MIN`/`MAX` operand order from the assembly. At `:1060` gfortran emits two loop copies
  with opposite order, chosen by `IOBDP_LOC`'s stride; it points at a whole array
  (`w3profsmd_pdlib.F90:600,608`), so the contiguous copy runs, and the header follows it.
- (v) Constants with the object's bits (`-THR` `0x80800000`, the `DBLE(10.E-10)` floor), `NINT` as
  `lroundf`, `MOD` as the inline x87 `fprem`; no FMA in either object; no warnings with
  `-Wconversion`.
- (v) A mesh with a repeated corner in an element cannot reach the solver (its area is exactly 0
  and `PDLIB_INIT` stops, `yowpdlibmain.F90:1399-1405`); `check_cell_adjacency` refuses one.
- (v) CUDA (`sm_89`, `--fmad=false`, compiled, never run): no `fma` in the PTX, `div.rn`
  divisions. `min.f32(-0,+0)` is −0 where `minss` in this order gives +0 (PTX ISA §9.7.3.11-12);
  the only such tie is at `:1025`, whose sign the following sums erase.
- ⚠ The SASS was not read; `NINT`/`MOD` on NaN or Inf not compared; the shim's `cell_off` and
  `check_cell_adjacency` do not exist yet.
- (v) `W3_REF1` (`:923, :959, :1002, :1125`), added 2026-10-16 as `template <bool kRef1 = false>` with a trailing
  `refpars3` argument (`REFPARS(3)` of the grid): at `:1125`, `U(IP) = AC(IP)` when
  `REFPARS(3) < 0.5` (false for NaN) and `IOBPD_LOC(ITH,IP) = IOBPA_LOC(IP) = 0`, reading the
  old `AC`, after the `U` update and before `AC = REAL(U)`; checked against an object built with
  `ww3_tp2.17/input_deep/switch_PDLIB`, and by a second fresh review. `IOBPDR` is filled but never
  read, so it is not translated. With `kRef1 = false` the kernels are the reviewed ones, token for
  token (the diff re-indents them inside `if constexpr`).
- (v) The shim passes `REFPARS(3)` of the bound grid: `RPAR(1)` of the M6b setup packet
  is filled from `REFPARS(3)` in `PDLIB_EXPL_BIND` (w3kokkos_pdlibmd.F90).

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

Wired 2026-12-04 (unit M6b): `just kokkos-test serial-debug` and `openmp-release` build the
shim; the fork built with `WW3GPU_SWITCH=switch_lab_pdlib bash scripts/ww3-gpu.sh --ww3-gpu full
--cpu --build-only`. No model run, no regtest (ADR-0016).

The explicit scheme does not run on `ww3_tp2.17` grid c, the profiled case (implicit), so its
share of NOAA's run time is not measured ⚠.
