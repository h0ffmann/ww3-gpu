# W3SREF_KOKKOS

**Status:** wired through the resident `W3SRCE` batch for non-PDLIB `W3_REF1` builds.
Runtime parity and GPU execution are pending ⚠.

Reflection of wave energy by shorelines, unresolved islands and icebergs (switch `REF1`), a
source term `W3SRCE` calls per sea point (`w3srcemd.F90:2311-2313`, `A = SPEC`, `DT = DTG`,
`S = VREF`). NOAA's `switch_NWS_rwps` selects it.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `W3SREF`, `model/src/w3ref1md.F90:111-670` at NOAA-EMC/WW3 `03adda91`, as `switches/switch_lab_shrd` with `REF0` replaced by `REF1` compiles it; the `IG1` pass is not compiled there and not ported |
| Kokkos code | [`../src/ww_kokkos/srce_ref1.hpp`](../src/ww_kokkos/srce_ref1.hpp), the device function `w3sref_point` |
| C shim | `ww_srce_ref1_init` caches `SIG(0:NK+1)` and grid parameters; `ww_srce_ref1` receives point inputs |
| Fortran hook | `W3KOKKOS_SRCE` in `w3kokkosmd.F90`, called from `w3wavemd.F90`; the resident batch calls `ww_srce_batch_ref1_va` |
| Plan | [`NOAA_OPS_KOKKOS_PLAN_202610.md`](../../docs/NOAA_OPS_KOKKOS_PLAN_202610.md), batch A, issue #42 |

## Arithmetic

The reference is the `-O3` object of `w3ref1md.F90` (WW3's CMake Release flags, gfortran 16.2,
the switch above), rebuilt by the translator and by the reviewer, both byte-identical to the CMake
build's, read as GIMPLE and assembly, 2026-10-16.

- (v) Every operation in the Fortran's order: the `EB` sum `(EB*DDEN)/CG`, the power trees
  (`SLOPE**5`, `MAX(FMEANA,0.001)**4` as `(m*m)*(m*m)`), the shoreline updates `(S+T1)+T2` in the
  three `CASE` arms of the structured and unstructured branches, `:614`, `:623`, `:631-634`, the
  subgrid loop; the only differences are commuted single products or sums.
- (v) The 16 folded constants with the object's bits; `powi` is libgcc 16.2's `__powisf2`
  (disassembled); `log10f`, `expf`, `powf` as the Fortran calls them (`powf` three calls in the
  C++ for two, same arguments); `SI` in `REAL(8)`; `NINT` as `lroundf`, 0 for NaN.
- (v) All 23 `minss`/`maxss` sites with the object's operand order; no FMA in either object.
- (v) All three `GTYPE` branches (rectilinear and SMC, curvilinear, unstructured); the direction
  wrapping by `MOD`/`ABS`; `IK = NK+1` after the loop, so `SIG(NK+1)` is read at `:614,:623`.
- (v) Not passed because the compiled code never reads them: `WN`, `EMEAN`, `FMEAN`, `DEPTH`,
  `CX1`, `CY1`, `JSEA`, `FMEAN2`.
- ⚠ The `sig` argument is `SIG(0:NK+1)` from `SIG(0)`. A shim that passes the `SIG(1:NK)` section
  the DIA uses would read `SIG(NK+1)` one slot off.
- ⚠ Not compiled here: the `PDLIB` arm (`PDLIB_SI`, `IOBPD_LOC`) and `IG1`. The shim must keep the
  Fortran under either switch, and those regtest entries (`ww3_tp1.7`, `ww3_ts4`,
  `ww3_tp2.17`) do not count toward this port's coverage.
- ⚠ CUDA (compiled for `sm_89` with `--fmad=false`, never run): 339 fused multiply-adds in the
  SASS, taken to be CUDA's `powf`, `log10f`, `expf` and division, not traced; whether those
  return glibc's bits is unknown.

## Integration added 2026-12-04

The `W3SRCE` Kokkos finalization calls `w3sref_point` after FLD2 and before the `IT=0` spectrum
restore and final clipping, matching `w3srcemd.F90:2765-2787`. It passes the full `SIG` range from
`SIG(0)`, the sea-point reflection data, grid spacing, iceberg factor and (for unstructured grids)
`IOBP`/`IOBPD`. The original `ww_srce` and `ww_srce_init` C entry points retain their signatures;
REF1 uses the new `ww_srce_ref1` and `ww_srce_ref1_init` calls (ABI 0.16).

The fork compiles the Kokkos path with a temporary switch derived from `switch_lab_shrd`, replacing
`REF0` with `REF1` and adding `KOKKOS`. `(v)` Both the OpenMP/Serial `ww_kokkos` library and the
WW3 `W3_REF1` + `KOKKOS` build completed with GNU Fortran 16.2.0. `w3ref1md.F90` and other WW3
physics source files were not edited.

`W3_PDLIB` and `W3_IG1` remain unsupported. ⚠ A successful compile does not establish runtime
parity; the WW3 regtests, CPU replay and CUDA run remain pending.

## Resident MPI batch

(v) `W3KOKKOS_SRCE_BATCH` packs REF1 inputs in local `JSEA` order, using
`INIT_GET_ISEA` for the grid arrays. The launch updates the same resident `VA`
columns as the other source terms. W3SREF uses `CLATS(MAPFS(IY,IX))` for the
regular grid and `SI(IX)` for non-PDLIB unstructured grids
(`model/src/w3ref1md.F90:271-293`). The reflection code and its order in
`W3SRCE` are the same for the point and batch calls. See
[the fork patch record](../src/fortran_iface/PATCH.md#38-ref1-in-the-resident-source-batch).

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

The port did not run. Checks on 2026-10-16 (v): a translator and a fresh reviewer
each compared the C++ object (`openmp-release` flags) with the Fortran object; the reviewer found
no arithmetic defect.
