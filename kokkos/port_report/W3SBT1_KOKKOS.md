# W3SBT1_KOKKOS

**Status:** Ported. A strict serial OpenMP replay passed with BT1
inside the Kokkos `W3SRCE` batch (v). Wired: WW3 at the `WW3/` pin (`357f575c`) runs it inside the Kokkos `W3SRCE`, behind `WW_KOKKOS_SRCE` (default off).

JONSWAP bottom friction (`BT1`).

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `W3SBT1`, `model/src/w3sbt1md.F90:88-285` at NOAA-EMC/WW3 `03adda91`, as `switches/switch_lab_shrd` compiles it |
| Kokkos code | [`../src/ww_kokkos/srce_bt1.hpp`](../src/ww_kokkos/srce_bt1.hpp), a per-point device function `w3sbt1_point`, called by `w3srce_team` ([`W3SRCE_KOKKOS.md`](W3SRCE_KOKKOS.md)) |
| C shim | none of its own: [`../src/fortran_iface/srce_shim.cpp`](../src/fortran_iface/srce_shim.cpp) |
| Plan | [`W3SRCE_KOKKOS_PLAN_202610.md`](../../docs/W3SRCE_KOKKOS_PLAN_202610.md), issue #42 |

## Arithmetic

The reference is the `-O3` object of the Fortran file (WW3's CMake Release flags, gfortran 16.2),
read as GIMPLE and as assembly, 2026-10-15.

- (v) No libm call, no power. `CBETA = FACTOR*MAX(CG*WN/SIG-0.5, 0.)` in the object's `maxss` order; `S = D*A` element by element.
- (v) `NSCUT = (IK-1)*NTH` after the `EXIT` at `WN*DEPTH > 6.`, with `IK = NK+1` when the loop completes; `MAPWN` values are 1-based.
- (v) A fresh reviewer found it bit for bit with the build for every input it could construct, statically.

## Benchmarks

None. Verify parity before you report a time (`AGENTS.md`).

<a id="how-it-was-regtested"></a>

## WW3 regtests

(v) The SRCE-only OpenMP replay of the 15 km Adriatic case passed strict
comparison. See the [run record](../../docs/log/2026-12-06-adriatic-st1-openmp-replays.md#bt1-in-the-openmp-source-term-batch)
for the switch, source revisions, execution evidence and comparator result.
