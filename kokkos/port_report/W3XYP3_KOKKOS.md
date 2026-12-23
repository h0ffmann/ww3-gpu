# W3XYP3_KOKKOS

**Status:** ported, phase 1, wired, opt-in (`WW_KOKKOS_XYP3=1`), batched: every spectral component of a step in one call (2026-10-17). Strict parity passed in the resident serial selection (v).

Spatial propagation of one spectral component on a regular grid with UQ: the sub-steps, the garden-sprinkler averaging, the two `W3QCK3` sweeps and the boundary input.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `W3XYP3`, `model/src/w3pro3md.F90:641-1477` at NOAA-EMC/WW3 `03adda91`, as `switches/switch_lab_shrd` compiles it (`PR3`, `UQ`) |
| Kokkos code | [`../src/ww_kokkos/prop_xyp3.hpp`](../src/ww_kokkos/prop_xyp3.hpp), a header-only device function `w3xyp3`, serial, in the Fortran's structure and order |
| C shim | [`../src/fortran_iface/prop3_shim.cpp`](../src/fortran_iface/prop3_shim.cpp) (`ww_xyp3_batch`, `ww_ktp3_batch`, and on the resident spectrum `ww_xyp3_batch_va`, `ww_ktp3_batch_va`), bound by `w3kokkos_prop3md.F90` on h0ffmann/WW3 `ww3-gpu/kokkos-prop3` (`fcdfabef`) and `ww3-gpu/kokkos-prop3dev` (`90631fad`, which calls the `_va` forms); [PATCH.md sections 11](../src/fortran_iface/PATCH.md#11-the-pr3-propagation-batched-on-ww3-gpukokkos-prop3) and [13](../src/fortran_iface/PATCH.md#13-the-propagation-on-the-resident-spectrum-ww3-gpukokkos-prop3dev) |
| Plan | [`PROPAGATION_KOKKOS_PLAN_202610.md`](../../docs/PROPAGATION_KOKKOS_PLAN_202610.md), issue #42 |

## Arithmetic

The reference is the `-O3` object of the Fortran file (WW3's CMake Release flags, gfortran 16.2,
`-march=x86-64`, byte-identical to the CMake build's), read as GIMPLE and as assembly by a parser,
the translator and a fresh reviewer, 2026-10-16.

- (v) No libm call but `lroundf` (`NINT`, the C++ uses `roundf` with the same parity for every input), no FMA, no vectorised arithmetic; `MINVAL`/`MAXVAL` as gfortran inlines them (NaN-skip scan, in-order reduction, `HUGE` when empty); the `CGN` maximum as the tree -O3 emits; `FCG` divided by `NTLOC` twice, as the Fortran does.
- (v) The scatter stores in the Fortran's order (centre, +1..+4, -1..-4 for central points; centre, +-1..+-4 near the coast), the closure fold, the `W3QCK3` sweeps in `YFIRST` order, the store back skipping `MAPSTA <= 0`.
- ⚠ The Fortran writes one element below `VQ`'s lower bound for a sea point at row 1, column 1; the port keeps that write. The maps (`MAPX2`, `MAPAXY`, `MAPCXY`, `MAPTRN`, ...) and the transparencies are to be copied from the Fortran, not rebuilt: `W3MAP3` reads `MAPSTA` out of bounds for sea on rows 1 and `NY`.
- (v) A fresh reviewer found it bit-for-bit with the object, NaN and signed zeros included, statically.

## Benchmarks

CPU measurements of the wired `W3XYP3` and `W3KTP3`, each after its replay passed on the same tree
(2026-10-17, v): `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --kokkos <parts> --repeat 3`,
`switch_lab_ompg`, `OMP_NUM_THREADS` unset (32 threads), an Intel Core i9-14900, `ww3_shel` wall
time. The machine was shared with other sessions (load average 40 to 50 on 32 threads, `uptime`),
so the spread is wide and the medians are not a clean benchmark ⚠.

| `--kokkos` | `--ww3-noaa` three runs (s), median | `--ww3-gpu` three runs (s), median | `--ww3-noaa` / `--ww3-gpu` |
|---|---|---|---|
| `SRCE` (before this change) | 39.94, 37.74, 40.46; 39.94 | 66.50, 62.74, 66.36; 66.36 | 0.60x |
| `XYP3,KTP3,SRCE` | 41.49, 36.81, 41.40; 41.40 | 46.46, 54.43, 48.88; 48.88 | 0.85x |
| `XYP3,KTP3` (the source terms Fortran) | 44.12, 46.15, 43.57; 44.12 | 37.42, 27.32, 21.14; 27.32 | 1.61x |
| `XYP3,KTP3,SRCE` on the resident `VA` (`90631fad`, WFIP-0005 unit 3b; load average 9 to 19) | 23.06, 23.08, 23.21; 23.08 | 18.58, 18.50, 18.54; 18.54 | 1.24x |

Where the time goes, one fenced run each (`--timers`, not a timing): with `--kokkos SRCE` the run
spent 19.35 s outside Kokkos, propagation included; with `XYP3,KTP3,SRCE`, 2.89 s, while
`xyp3.call` took 1.80 s (24 calls) and `ktp3.call` 0.60 s (48 calls); with `XYP3,KTP3` alone,
`xyp3.call` 1.33 s and `ktp3.call` 0.44 s of a 22.41 s run. The copies (`.h2d`, `.d2h`) are 0 on
the OpenMP backend: the kernels read WW3's arrays in place. The gain comes from running the
spectral components of `W3XYP3` in parallel, where WW3's `DO ISPEC` loop is serial under this
switch, not from any change of arithmetic.

<a id="how-it-was-regtested"></a>

## WW3 regtests

On 2026-12-06, strict comparison passed for all seven resident serial ST4/NL1 entries (v).
Entries 003 to 007 recorded positive XYP3 counters.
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
`bench_small`: currents (`FLCUR`), the wavenumber shift (`FLCK`, so `W3QCK2`), index closure
and boundary input; all but index closure ran in the coast case of 2026-10-17, below (v). The CUDA build compiles (`--gpu --build-only`), never run. The regtest matrix
did not run.

## Resident spectrum (WFIP-0005 unit 3b)

Since `90631fad` (`ww3-gpu/kokkos-prop3dev`, PATCH.md section 13) the fork calls `ww_xyp3_batch_va`: the
same kernels read and write the resident device copy of `VA` instead of WW3's array, so W3WAVE no
longer syncs `VA` to the host around the call when `WW_KOKKOS_XYP3=1` (the sync stays on the
Fortran path). Only the base pointer of the `VA` columns changed; the lambdas, the work arrays and
the order of every operation are those above. On a device the read-only inputs are copied only when
their bits change (a host shadow compared with `memcmp`); on the CPU nothing is copied either way.

Checked 2026-10-17 on the CPU (Kokkos OpenMP backend, the machine above, shared with other
sessions), never on the GPU (v): `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --kokkos
XYP3,KTP3,SRCE` on `switch_lab_ompg` and `WW3GPU_SWITCH=switch_lab_shrd`, each with and without
`WW_KOKKOS_VA_RESIDENT=1`, and on `switch_lab_ompg` `--kokkos SRCE`, `KTP3,SRCE` and `XYP3,SRCE`
under `WW_KOKKOS_VA_RESIDENT=1` (the mixed paths): `out_grd.ww3` and the NetCDF field `cmp`-equal
to the Fortran of the same executable, `out_grd.ww3` `cmp`-equal to `--ww3-noaa`, `nccmp-tol` PASS
both. The traffic of `VA` in the full case with `XYP3,KTP3,SRCE` (`WW_KOKKOS_VA_COUNT=1`) went
from H2D 25 / D2H 25 (one copy each way per step) to H2D 1 / D2H 13, the D2H only at the host reads
of the output block and of the return of `W3WAVE`. The `bench_small` branches listed above as not
exercised are not exercised by `bench_small`; the coast case below runs them, index closure apart. The same command with `--repeat 3` after the replay, on the same commit,
gave the row "on the resident `VA`" of the table above, a quieter machine than the earlier rows,
so the rows are not a before/after comparison ⚠. The CUDA build compiles (`--gpu --build-only`),
never run ⚠. The regtest matrix did not run ⚠.

## The coast case, 2026-10-17

`bench_small` has no current, no wavenumber shift and no boundary input, so `scripts/ww3-gpu.sh`
gained a third case, `coast` (`kokkos/tests/fixtures/coast/`, `scripts/coast_case.sh`,
[bench/README.md](../../bench/README.md#the-forced-case-coast)): 80 x 50 cells of 5 km, `FLCK` on,
hourly currents, water levels (with an intertidal strip that falls dry) and ice concentration
through `ww3_prnc`, and boundary spectra on the west edge through `ww3_bounc`. `log.ww3` lists
"Prescribed curents", "Prescribed water levels" and "Prescribed ice fields", `ww3_grid.out`
"Current-induced k-shift : YES" and 50 input boundary points. The Kokkos kernel reads `FLCK` and
`FLCUR` from the Fortran (`ipar`, `prop3_shim.cpp:638`) and calls `w3qck2` under `FLCK`
(`prop_ktp3.hpp:324-344`). The same `--ww3-noaa` case with `RUN%FLCK = F` changes `hs` by up to 0.073 m,
so the wavenumber shift reaches the output that is compared (v).

Checked on the CPU (OpenMP backend, Kokkos 5.2.2, gfortran/g++ 16.2.0, Intel Core i9-14900, 32
threads, shared with other sessions), never on the GPU (v): `bash scripts/ww3-gpu.sh --ww3-gpu coast
--cpu --kokkos <parts>` for `resident` (SRCE, XYP3, KTP3), `SRCE` and `all`, each on
`switch_lab_ompg` and `WW3GPU_SWITCH=switch_lab_shrd`, with and without `WW_KOKKOS_VA_RESIDENT=1`,
and `KTP3,SRCE` and `XYP3,SRCE` with `WW_KOKKOS_VA_RESIDENT=1` on `switch_lab_ompg`: 14 runs. In
every one, `out_grd.ww3`, `out_pnt.ww3` and the NetCDF field are `cmp`-equal to the Fortran of the
same executable, `out_grd.ww3` and `out_pnt.ww3` are `cmp`-equal to `--ww3-noaa`, whose NetCDF differs
only in the `WAVEWATCH_III_switches` attribute (`diff` of the two `ncdump`, read on the first run), and `nccmp-tol` PASS both. With `resident`, on both
switches: `W3XYP3` 41 472 spectra in 72 calls, `W3KTP3` 517 660 point calls in 144 calls, all on the
resident `VA`; `W3SRCE` 258 830 spectra; `VA` H2D 13, D2H 36 (host writes 26; that they are the 13 hourly `W3ULEV` and 13 `W3UICE`
sites is inferred from the forcing, not counted ⚠). Index closure never ran ⚠. The regtest matrix did not run ⚠.

## One team per component (`WW_KOKKOS_XYP3_TEAM`), 2026-10-17

A diagnostic for the device: with `WW_KOKKOS_XYP3_TEAM=AUTO` or a team size N, `ww_xyp3_batch`
runs each spectral component on a Kokkos team instead of one thread, the team's threads splitting
every loop of `W3XYP3` and `W3QCK3` in which each iteration writes its own elements, with a barrier
between loops; the averaging scatter, the boundary update and the `MINVAL`/`MAXVAL` scans stay on
one thread in source order. No statement of a loop body changed (the loops are written once,
`w3xyp3_loops` and `w3qck3_loops`, for both ways of running them, `prop_loops.hpp`). Unset, the
per-component kernel of the sections above runs. The dependency reading with `file:line`, the
`ptxas` registers and the parity table are in
[PATCH.md section 16](../src/fortran_iface/PATCH.md#16-w3xyp3-one-team-per-component-ww_kokkos_xyp3_team).

Checked on the CPU, never on the GPU (v): full and coast, `--kokkos resident`, both lab switches,
the flag unset, `AUTO`, 1, 4 and 16, 20 runs: every output `cmp`-equal to the Fortran of the same
executable and to `--ww3-noaa`, `nccmp-tol` PASS. On the CPU the team version is slower (`xyp3.kernel`
1.2 to 1.6 s unset, up to 36.5 s with teams of 16, one fenced run each, shared machine), so it is
not the default there. `ptxas` for `sm_89`: the per-component kernel 96 registers (unchanged), the team
kernel 80 registers, no spill; it would put 576 teams on the device instead of 576 threads. Whether
that is faster on a GPU, and whether CUDA gives the CPU's bits, is not known: nothing ran there ⚠.
The regtest matrix did not run ⚠.

## The team kernel as the device default, 2026-10-17

With `WW_KOKKOS_XYP3_TEAM` unset, a CUDA build now runs the team kernel above with teams of 128
threads, and Serial and OpenMP still run the per-component kernel; `0` forces the per-component
kernel anywhere. Why 128 (the team kernel's 80 registers on `sm_89`, 94 on `sm_90`, so every one
of the 576 components is resident at once on an RTX 4090 or an H100) is computed, not measured ⚠;
the reading and the `ptxas` table are in
[PATCH.md section 19](../src/fortran_iface/PATCH.md#19-device-defaults-w3xyp3-teams-and-w3srce-chunks-on-cuda).

Checked on the CPU, never on the GPU (v): full and coast, `--kokkos resident`, `switch_lab_ompg`
and `switch_lab_shrd`, the flag unset, `0`, `AUTO`, 4 and 16: every output `cmp`-equal to the
Fortran of the same executable, `out_grd.ww3` (and in coast `out_pnt.ww3`) `cmp`-equal to `--ww3-noaa`,
whose NetCDF differs only in the `WAVEWATCH_III_switches` attribute, `nccmp-tol` PASS both;
`W3XYP3 team launches` 0 for unset and `0`, one per call otherwise. A mutation on
`switch_lab_ompg` (full), the team gather skipping the last sea point, made the `AUTO` run fail (`out_grd.ww3` different, `nccmp-tol` FAIL on `hs`, `max|d|` 0.57 m) and
left the unset run byte-identical, as the CPU never takes the team kernel unasked; a second, every
team-split loop skipping its last index, failed under `AUTO` too (`max|d|` 1.74 m). Neither was
committed. Whether CUDA gives the CPU's bits is not known: nothing ran there ⚠. The regtest matrix
did not run ⚠.

## CUDA-aware MPI transport

(v) The structured MPI hook uses the existing rank and component order
for both the default host buffers and optional CUDA buffers. The host
sends and receives device addresses through the MPI C shim when all
grid ranks report CUDA-aware Open MPI support. See
[the fork patch record](../src/fortran_iface/PATCH.md#41-cuda-aware-mpi-buffers-for-structured-xyp3).
⚠ Transport parity and device execution have yet to be measured.
