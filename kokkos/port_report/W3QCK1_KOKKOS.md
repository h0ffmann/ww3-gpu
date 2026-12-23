# W3QCK1_KOKKOS

**Status:** ported, phase 1, wired inside the Kokkos `W3KTP3` (`WW_KOKKOS_KTP3=1`) (2026-10-17). Strict parity passed in the resident serial selection (v).

UQ (ULTIMATE QUICKEST) advection in one direction with closure: the direction pass of `W3KTP3`.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `W3QCK1`, `model/src/w3uqckmd.F90:117-480` at NOAA-EMC/WW3 `03adda91`, as `switches/switch_lab_shrd` compiles it (`PR3`, `UQ`) |
| Kokkos code | [`../src/ww_kokkos/prop_qck1.hpp`](../src/ww_kokkos/prop_qck1.hpp), a header-only device function `w3qck1`, serial, in the Fortran's structure and order |
| C shim | [`../src/fortran_iface/prop3_shim.cpp`](../src/fortran_iface/prop3_shim.cpp) (`ww_xyp3_batch`, `ww_ktp3_batch`), bound by `w3kokkos_prop3md.F90` on h0ffmann/WW3 `ww3-gpu/kokkos-prop3` (`fcdfabef`); [PATCH.md section 11](../src/fortran_iface/PATCH.md#11-the-pr3-propagation-batched-on-ww3-gpukokkos-prop3) |
| Plan | [`PROPAGATION_KOKKOS_PLAN_202610.md`](../../docs/PROPAGATION_KOKKOS_PLAN_202610.md), issue #42 |

## Arithmetic

The reference is the `-O3` object of the Fortran file (WW3's CMake Release flags, gfortran 16.2,
`-march=x86-64`, byte-identical to the CMake build's), read as GIMPLE and as assembly by a parser,
the translator and a fresh reviewer, 2026-10-16.

- (v) No libm or libmvec call, no FMA, no reduction. The central loop is vectorised four points at a time in the Fortran; every operation there is per element, so the scalar C++ loop gives the same bits.
- (v) Every `MIN`/`MAX` in the operand order of the object's `minss`/`maxss`, in the vector body and every scalar copy; the `MIN(0.,SIGN(1.1,CFL))` swap in the scalar copies cannot change bits, since `SIGN(1.1,.)` is +-1.1 for every input. `SIGN` is copysign (`CFL = -0.0` picks the other upwind cell); `INT` truncates; `2*Q` is `Q+Q` in both.
- (v) A fresh reviewer found it bit-identical to the object for every input, NaN and signed zeros included, statically.

## Benchmarks

None of its own: it runs inside `W3KTP3`, whose report has the timings of 2026-10-17 ([W3KTP3_KOKKOS.md](W3KTP3_KOKKOS.md)).

<a id="how-it-was-regtested"></a>

## WW3 regtests

On 2026-12-06, strict comparison passed for all seven resident serial ST4/NL1 entries (v).
Entries 003 to 006 recorded positive KTP3 counters and enabled refraction.
The [propagation parity log](../../docs/log/2026-12-06-resident-propagation-parity.md)
records the commands and the scope of the verdict.

### Earlier checks

The port did not run. Checks on 2026-10-16 (v): the `serial-debug`, `openmp-release`
and `cuda-release` presets compiled with the header included (`prop.cpp`), with no warning from it.
Nothing calls the function yet, so the compilers parse and type-check it without generating its
code; code generation, CUDA's included, comes with the shim ⚠.

Update 2026-10-17, the wiring (v): `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --kokkos
XYP3,KTP3,SRCE`, with `switch_lab_ompg`, with `WW3GPU_SWITCH=switch_lab_shrd`, and with
`WW_KOKKOS_PROP3_BATCH_MIB=64` (six and three launches per call instead of one): `out_grd.ww3` and
the NetCDF field byte-identical (`cmp`) to the Fortran of the same executable, `out_grd.ww3`
byte-identical to `--ww3-noaa` (the NetCDF differs from it only in the `WAVEWATCH_III_switches`
attribute), `nccmp-tol` PASS. The counters: `W3XYP3` 13 824 spectra in 24 calls, `W3KTP3` 441 792
point calls in 48 calls. The smoke case (one point) makes no call of either. Not exercised by
`bench_small` ⚠: currents (`FLCUR`), the wavenumber shift (`FLCK`, so `W3QCK2`), index closure
and boundary input. The CUDA build compiles (`--gpu --build-only`), never run. The regtest matrix
did not run.
