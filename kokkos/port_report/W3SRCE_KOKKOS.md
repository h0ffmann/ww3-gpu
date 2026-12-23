# W3SRCE_KOKKOS

**Status:** Ported. Strict comparison passed for the resident serial CUDA selection. Selected by `WW_KOKKOS_SRCE=1`; the flag
defaults to 0, so WW3 runs the Fortran. Wired: WW3 at the `WW3/` pin (`513954a6`,
`ww3-gpu/kokkos-resident`) calls it for every sea point of a time step in one call at
`w3wavemd.F90:2383-2384` (`W3KOKKOS_SRCE_BATCH`, set-up `w3initmd.F90:825`) behind
`WW_KOKKOS_SRCE` (default off), on the resident spectrum; see
[Batched path](#batched-path-phase-2-step-4), [Resident spectrum](#resident-spectrum-wfip-0005-units-1-and-2)
and [Inputs kept on the device](#inputs-kept-on-the-device-wfip-0005-unit-4).

The source-term integration of one sea point: the semi-implicit dynamic time step with its
limiter, the MLIM shallow-water cap, the high-frequency tail, and the flux diagnostics, with every
source term it calls on the device.

## MetOcean 7.14 GFS comparison

(v) `WW_KOKKOS_METOCEAN_714=1` selects the initial friction velocity and
both 0.001 m/s minima from `model/src/w3srcemd.F90:1071,1178,1891` at
`7b9081da` in the scalar and team paths. The NOAA path remains the default.
See the [GFS replay and scope](../../docs/WW3_FULL_MODEL_TIMING_202612.md#metocean-714-physics-on-the-three-accelerated-runtimes).
WW3 regtest pending ⚠.

<a id="what-was-ported"></a>

## Routine and implementation

| | |
|---|---|
| WW3 routine | `W3SRCE`, `model/src/w3srcemd.F90:190-2412` at NOAA-EMC/WW3 `03adda91`, the `srce_direct` path as `switches/switch_lab_shrd` compiles it (ST4 NL1 LN1 BT1 DB1 MLIM) |
| Kokkos code | [`../src/ww_kokkos/srce_kernel.hpp`](../src/ww_kokkos/srce_kernel.hpp), a team function `w3srce_team`, one team per point; it calls the ST4 point functions, the DIA as a team ([`snl1_team.hpp`](../src/ww_kokkos/snl1_team.hpp)), [`W3SLN1`](W3SLN1_KOKKOS.md), [`W3SBT1`](W3SBT1_KOKKOS.md), [`W3SDB1`](W3SDB1_KOKKOS.md) |
| C shim | [`../src/fortran_iface/srce_shim.cpp`](../src/fortran_iface/srce_shim.cpp) (`ww_srce_init`, `ww_srce`, `ww_srce_batch`); parameters in [`srce_params.hpp`](../src/ww_kokkos/srce_params.hpp); the DIA and ST4 tables of the same grid through [`shim_state.hpp`](../src/fortran_iface/shim_state.hpp) |
| WW3 side | `w3kokkosmd.F90` (interfaces, `W3KOKKOS_SRCE_SETUP`, `W3KOKKOS_SRCE_ON`, `W3KOKKOS_SRCE`), `w3initmd.F90` (init and log line), `w3wavemd.F90` (the `srce_direct` call) on the h0ffmann/WW3 branch `ww3-gpu/kokkos-srce` (`e062ff0b`), off `ww3-gpu/kokkos-st4`; the `WW3/` pin is not moved |
| Phase | `ww_srce`: 1, copy in, kernel, copy out, one point per call, inside `!$OMP CRITICAL (WW_KOKKOS_SRCE)`; Kokkos::Serial inside an OpenMP region. `ww_srce_batch`: every active point of a time step per call, one copy in, one launch, one copy out per chunk, called outside W3WAVE's OpenMP region |
| Plan | [`W3SRCE_KOKKOS_PLAN_202610.md`](../../docs/W3SRCE_KOKKOS_PLAN_202610.md), issue #42 |

Left to the Fortran `W3SRCE`, call by call (`W3KOKKOS_SRCE_ON`): `IQTPE <= 0` (GQM,
`:1259`); `INFLAGS2(4)` with `IICEDISP` (Liu's dispersion, `:2124-2126`); `TAUWBUG = 0`
(`SINTAILPAR(4) <= 0.5`) with `IT > 0`, where the `W3SPR4` call at `:1119` reads the local `LLWS`
before anything sets it (`w3src4md.F90:302`): undefined in the Fortran, so not translatable. Any
other source-term switch makes `ww_srce_init` refuse (error 5).

## Arithmetic

The reference is the `-O3` object of `w3srcemd.F90` (WW3's CMake Release flags, gfortran 16.2,
`-march=x86-64`), read as GIMPLE and as assembly.

- (v) No libmvec call, no power call, no FMA in W3SRCE; `logf` (`:1427`, `:1937`), `tanhf`
  (`:1932`, `:1958`) and one `sincosf` for `COS`/`SIN(USTDIR)` (`:2099-2100`), all called the
  same way here. `WN1**3` is `w*(w*w)`; `OFFSET*x` is folded to `x`; `/16.` is `*0.0625`;
  `FFXFM + FAGE` keeps the build's `+ 0.0` at `:1178` and the tail keeps `+ 0.` at `:1995`.
- (v) Every sum is serial and in source order in the build except the time-step `MIN` over `IS`
  (`:1532`, `.REDUC_MIN`, 4 lanes). Every candidate is positive or `+inf`, so a serial `MIN`
  gives the same bits; ⚠ only a NaN candidate could differ.
- (v) Each `MAX`/`MIN` takes its operands in the order of the object's `maxss`/`minss`/`maxps`,
  which is not always the GIMPLE order: `:951`, `:956`, `:1427`, `:1436`, `:1523`, `:1549`,
  `:1937`, `:1958` were reordered after the review. They matter for a NaN or a `+0`/`-0` tie only.
- ⚠ `:2350`: the final `MAX(0., SPEC)` is a 4-wide `maxps` with a scalar remainder whose third
  element has the other operand order; the kernel reproduces it for `NSPEC mod 4 = 3`. It is tied
  to the build's vector width.

## Quirks kept

The `DT = MAX(0.5, DT)` floor (`:1539`); the `TAUWX`/`TAUWY` reset that "keeps the bug as an
option" (`:1069`); `W3SDB1`'s early return leaving `VSDB`/`VDDB` of the previous sub-step;
`ECOS(ITH)` (not `ECOS(IS)`) in the momentum sums (`:2073`); the ice block with `ATT = 1.`, kept for
its signed zeros. Dead under this switch and not ported: `PHINL`, `HSTOT`, `COSI`, `TAUSCX/Y`,
`FHIGI`, `FIRST`, `TAUNUX/Y`.

## Static parity

Two fresh reviewers compared the C++ object (`openmp-release` flags, g++ 16.2) with the Fortran
dump and assembly section by section, 2026-10-15: the initialisation, the time-step limiter, the
spectrum updates, the flux sums, `FAGE`/`FHIGH`/`NKH`, MLIM, the tail, and the post-loop sums and
stresses match statement by statement for finite inputs; the `MAX`/`MIN` orders they found were
fixed. Static parity is still ⚠: only the regtests prove it.

## Batched path (phase 2, step 4)

Step 4 of [`H100_OPTIMIZATION_STRATEGY_202610.md`](../../docs/H100_OPTIMIZATION_STRATEGY_202610.md):
the source terms of a whole time step reach Kokkos in one call, without the per-point copies and
the `!$OMP CRITICAL`. The fork branch `ww3-gpu/kokkos-srce-batch` (`caa5da36`, from
`4a94a8f6`) adds `W3KOKKOS_SRCE_BATCH` to `w3kokkosmd.F90` and one hunk before the
`!$OMP PARALLEL` of W3WAVE's source-term loop (`w3wavemd.F90:2325-2331`, and its `END IF` at `:2469-2471`
after the loop), under `KOKKOS`, `ST4`, `NL1` and not `PDLIB`: when `W3KOKKOS_SRCE_ON(IT)`, it packs
the points with `MAPSTA(IY,IX) == 1` and `FLAGST(ISEA)`, calls `ww_srce_batch` once, unpacks,
and writes `UNDEF` to `UST`, `USTDIR`, `DTDYN`, `FCUT` of the other points as the loop's `ELSE`
does; otherwise the loop runs as before (v, read in the fork). The C ABI is `ww_kokkos` 0.4.

- **The arithmetic is the kernel's.** Team *i* of a `TeamPolicy(npts)` runs the same
  `w3srce_team` on point *i*, with its own `PointScalars`, `State` and slice of the work buffers.
  Point order cannot change a bit: a point reads and writes only its own `JSEA`/`ISEA` entries,
  which W3WAVE's own `!$OMP DO SCHEDULE (DYNAMIC,1)` already relies on (`w3wavemd.F90:2333-2335` at `caa5da36`).
- **Nothing shared is written** (v, read 2026-10-17): the teams share `Grid`, `st4::Params`,
  `st4::Fields`, the DIA `Config`/`Tables` and `SIG`. `w3spr4_point`, `w3sin4_point`,
  `w3sds4_point`, `calc_ustar` (`st4_*.hpp`), `w3sln1_point`, `w3sbt1_point`, `w3sdb1_point`
  (`srce_*.hpp`) and `snl1_team` write only their pointer arguments, which are the point's
  spectrum, outputs and work slice, and `snl1_team` its team scratch; none writes a table or
  holds a `static`.
- **Memory.** Per point the batch keeps about 56 KB on the device for `bench_small` (NK = NTH =
  24: the 12 624-float work of `srce_work_reals`, the spectrum, the inputs and outputs). The
  buffers hold at most `WW_KOKKOS_SRCE_BATCH_MIB` MiB (default 1024, about 19 000 such points, on
  Serial and OpenMP; 128, about 2 400, on a device since 2026-10-17, to keep one launch under the
  display watchdog, PATCH.md section 19 ⚠); a step with more points runs in chunks, one launch each. They are allocated outside the kernel,
  kept between calls and grown on demand. The Fortran pack buffers are `SAVE` and sized `NSEAL`.
- **Counters.** `WW_KOKKOS_SRCE_COUNT=1` prints, besides the spectra, `W3SRCE batched calls`,
  `launches` and `points`.

Checked 2026-10-17 on the CPU (Kokkos OpenMP backend; Intel Core i9-14900, 32 threads, the pinned
`ww3` shell), never on the GPU (v):

| Run | Switch | Batched calls / launches / points | Against the Fortran, same executable | Against `--ww3-noaa` |
|---|---|---|---|---|
| `bash scripts/ww3-gpu.sh --ww3-gpu smoke --cpu --kokkos SRCE` | `switch_lab_ompg` | 2 161 / 2 161 / 2 161 | byte-identical, `nccmp-tol` PASS | `out_grd.ww3`, `out_pnt.ww3`, `restart.ww3` equal (`cmp`), `nccmp-tol` PASS |
| `... --ww3-gpu full --cpu --kokkos SRCE` | `switch_lab_ompg` | 25 / 25 / 230 100 | byte-identical, PASS | `out_grd.ww3` equal, PASS |
| the same with `WW_KOKKOS_SRCE_BATCH_MIB=64` | `switch_lab_ompg` | 25 / 200 / 230 100 | byte-identical, PASS | `out_grd.ww3` equal, PASS |
| `WW_KOKKOS_SRCE_BATCH_MIB=128 ... full --cpu --kokkos resident` (the device default, 2026-10-17) | `switch_lab_ompg`, `switch_lab_shrd` | 25 / 100 / 230 100 | byte-identical, PASS | `out_grd.ww3` equal, PASS |
| the same, coast | `switch_lab_ompg`, `switch_lab_shrd` | 72 / 144 / 258 830 | byte-identical, PASS | `out_grd.ww3`, `out_pnt.ww3` equal, PASS |
| `WW3GPU_SWITCH=switch_lab_shrd ... smoke ...` | `switch_lab_shrd` | 2 161 / 2 161 / 2 161 | byte-identical, PASS | PASS |
| `WW3GPU_SWITCH=switch_lab_shrd ... full ...` | `switch_lab_shrd` | 25 / 25 / 230 100 | byte-identical, PASS | PASS |

`bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --build-only` compiled the shim for CUDA (Ada 8.9);
nothing ran on the GPU. ⚠ The batch on CUDA is not known to give the bits of the CPU (the libdevice
`logf`, `tanhf`, `sincosf` of the [arithmetic](#arithmetic) section). Since #178 a CUDA build with `WW_KOKKOS_LIBM` (its default) calls `ww::dm`'s copies of glibc's functions there instead (`../src/ww_kokkos/libm_device.hpp`, WFIP-0006); that they give glibc's bits on a device is ⚠ until `scripts/libm_bits.sh --device` runs.

## Resident spectrum (WFIP-0005, units 1 and 2)

Since `513954a6` (`ww3-gpu/kokkos-resident`, PATCH.md section 12) the batch no longer packs the
spectrum: `W3KOKKOS_SRCE_BATCH` passes `VA` and the list of active `JSEA`, and
`ww_srce_batch_va` runs team *i* on column `jsea[i]` of the resident device copy of `VA`, in
place. The arithmetic is the same `w3srce_team` on the same bits; only where the spectrum lives
changed. W3WAVE's sync calls copy `VA` back before the next host statement that touches it: in the
full case one host-to-device and one device-to-host copy of the whole `VA` (21.21 MB) per time
step, 25 each, where the batch of `caa5da36` packed the 9 204 active spectra (21.2 MB) in Fortran
and copied them both ways per step (v, `WW_KOKKOS_VA_COUNT=1`, below).

Checked 2026-10-17 on the CPU (Kokkos OpenMP backend; the machine above), never on the GPU (v):
every run byte-identical to the Fortran of the same executable (`ww3_ounf` NetCDF, `cmp`),
`out_grd.ww3` (and in the smoke `out_pnt.ww3`, `restart.ww3`) `cmp`-equal to the Fortran and to
`--ww3-noaa`, `nccmp-tol` PASS both:

| Run (`bash scripts/ww3-gpu.sh --ww3-gpu ... --cpu`) | Switches | `WW_KOKKOS_VA_RESIDENT` | VA copies H2D / D2H |
|---|---|---|---|
| `smoke --kokkos SRCE` | `switch_lab_ompg`, `switch_lab_shrd` | unset, `1` | 1 / 2 161; 1 / 2 166 |
| `full --kokkos SRCE` | both | unset, `1` | 25 / 25; 73 / 86 |
| `smoke --kokkos all` | both | unset, `1` | 1 / 2 161; 1 / 2 166 |
| `full --kokkos all` | `switch_lab_ompg` | unset, `1` | 25 / 25; 73 / 86 |
| `full --kokkos XYP3,KTP3,SRCE` | `switch_lab_ompg` | unset, `1` | 25 / 25; 73 / 86 (`W3XYP3` 13 824 spectra, `W3KTP3` 441 792 point calls) |

`WW_KOKKOS_SRCE_COUNT`: 2 161 batched calls and points in the smoke, 25 calls and 230 100 points
in the full, the counts of the Fortran loop before. The smoke's 2 161 device-to-host copies are
one per `W3WAVE` call (`ww3_ts1` returns from `W3WAVE` every step, and the return syncs `VA`).

`--timers`, full, `switch_lab_ompg`, one fenced run each, the machine shared with other sessions
(load average 45 for the first, 35 for the second), so the shares, not the seconds, are the reading ⚠:

| Region | Batch packing `VA` (unit 1 only) | Resident `VA` (unit 2) |
|---|---|---|
| `ww3_shel` | 70.39 s | 44.89 s |
| `srce.batch.kernel` | 46.124 s | 30.685 s |
| `srce.batch.h2d` / `.d2h` | 0.160 / 0.151 s | 0.064 / 0.032 s |
| `va.h2d` / `va.d2h` / `va.host.call` | none / none / 0.000 s | 0.032 / 0.031 / 0.031 s |
| outside Kokkos | 23.955 s (34.0 %) | 13.946 s (31.1 %) |


Since `2f35368a` (`ww3-gpu/kokkos-pnt`, PATCH.md section 17), with `WW_KOKKOS_IOPE=1` (in
`--kokkos resident`) the point output copies back from the resident `VA` only the columns `W3IOPE`
interpolates, and the state stays `DEVICE`. The batch is unchanged; what changes is how often its
output crosses: `VA` D2H 2 161 → 37 in the smoke and 36 → 24 in the coast case, every output
byte-identical to the Fortran and to `--ww3-noaa` on both switches, with and without
`WW_KOKKOS_VA_RESIDENT=1` (v, 2026-10-17, the table there).

## Inputs kept on the device (WFIP-0005 unit 4)

Since this change (`srce_shim.cpp` only; the fork pin `90631fad` and the ABI 0.6 unchanged,
`PATCH.md` section 14), `ww_srce_batch_va` reads and writes the arrays `W3KOKKOS_SRCE_BATCH`
packs (`BJSEA`, `BWN1`, `BCG1`, `BPIN`, `BPSC`, `BWC`, `BTB`, `BTI`, `BSH`) in place on Serial and
OpenMP, and on a device copies an input only when its bits differ from a host shadow of its
buffer. The kernel and its arithmetic are unchanged; the values it reads are the same bits.

Checked 2026-10-17 on the CPU (the machine above, never the GPU) (v): 15 runs of
`bash scripts/ww3-gpu.sh --ww3-gpu full|smoke --cpu --kokkos resident` and `smoke --kokkos all`, on
`switch_lab_ompg` and `switch_lab_shrd`, plain, with `WW_KOKKOS_VA_RESIDENT=1` and with
`WW_KOKKOS_SRCE_STAGED=1` (the device's copy-and-skip run on the host), each byte-identical to the
Fortran of the same executable and to `--ww3-noaa` (`ww3_ounf` NetCDF but its switches attribute,
`out_grd.ww3`, and in the smoke `out_pnt.ww3`, `restart.ww3`). Source-term input traffic from
`WW_KOKKOS_SRCE_COUNT=1`, per run (on the CPU, projected for a device ⚠):

| Run | H2D before (every call) | H2D after | D2H (both) |
|---|---|---|---|
| full, 25 calls | 78.23 MB (3.13 MB per step) | 3.13 MB, all at the first call | 27.61 MB (1.10 MB per step) |
| smoke, 2 161 calls | 0.94 MB (436 B per step) | 41 092 B (`BPIN` changes 1 441 times, `BPSC` 5) | 0.26 MB |

`--timers`, full, `switch_lab_ompg`, one fenced run each on the same tree with and without the
change, the machine shared (not a timing) ⚠:

| Region | Before (`5eca265`) | After |
|---|---|---|
| `ww3_shel` | 27.86 s | 24.66 s |
| `srce.batch.kernel` | 23.452 s | 21.295 s |
| `srce.batch.h2d` / `.d2h` | 0.035 / 0.024 s | 0.010 / 0.000 s |
| outside Kokkos | 1.974 s | 1.368 s |

The copies removed are about 0.05 s of host `memcpy` per run on this CPU; the kernel and wall time
differences are the machine's load, not the change. What the change exists for is a device, where
3.13 MB per step no longer crosses PCIe ⚠ (never run).

## Points per team (plan 005, unit L1)

The batched kernel's sections are member functions of `SrcePoint`
(`kokkos/src/ww_kokkos/srce_kernel.hpp`): `init`, `step_a`, `dia`, `step_c` and `finish`, whose
bodies are the statements of the one-point kernel moved without a change (v, every line of the
four bodies found verbatim, in order, in the new file, 2026-10-18). `w3srce_team` composes them
for one point as before. `w3srce_lanes` runs them for up to eight points per team: each section for
every point still in the integration loop, one after the other, and each point's DIA on the whole
team. A point reads and writes only its own arguments and work arrays, so the order in which the
points of a team take their turns cannot change a bit. `WW_KOKKOS_SRCE_LANES` (1 to 8, host
backends only) sets the most points per team; the exit counters print it. It defaulted to 1 in
L1; since L2 the default is 8 (the owner, 2026-10-18), and a launch with fewer points than
8 x threads takes one point per team, so every thread still gets a team. This unit vectorises nothing yet:
it is the layer the later units of
[plan 005](../../docs/plans/2026-10-18-005-srce-points-in-lanes-plan.md) vectorise across.

| Check, 2026-10-18, `WW3@50a10730`, `switch_lab_ompg` | `WW_KOKKOS_SRCE_LANES` | Result |
|---|---|---|
| `bash scripts/ww3-gpu.sh --ww3-gpu smoke --cpu --kokkos resident`, `WW_KOKKOS_STRICT=1 WW_KOKKOS_VA_POISON=1` | 1 and 8 | every model file byte-identical to the Fortran of the same executable (`out_grd.ww3`, `out_pnt.ww3`, `restart.ww3`, `ww3.196806.nc`); every file but the NetCDF to `--ww3-noaa`'s, `nccmp-tol` PASS (v) |
| the same on `full` | 1 and 8 | the same verdicts (`out_grd.ww3`, `ww3.field.nc`) (v) |
| `just kokkos-test openmp-release`, `serial-debug` | | 11/11, 11/11, no warning (v) |

One run each on a machine shared with another session's regtests (load 9 to 25): `full`'s Kokkos
run took 19.20 s with 1 point per team and 19.23 s and 19.60 s with 8 ⚠, so the layer costs
nothing visible, and gains nothing yet, as designed.

### `W3SIN4` with one point per vector lane (plan 005, unit L2)

With more than one point per team, `w3srce_lanes` calls `st4::w3sin4_lanes<8>` at both `W3SIN4`
sites of the integration step (`:1239`, `:2007`): section 1 and the rest of `W3SIN4` per point,
the stress scan (`w3src4md.F90:696-797`) on vectors of eight `REAL`, one point per lane, each
lane's operations those of the scalar statement in its order, each lane's stress sums its own
(`kokkos/src/ww_kokkos/st4_sin4.hpp`, `sin4_scan_lanes`). The scalar `w3sin4_point` is now
`sin4_prep`, `sin4_scan` and `sin4_tail` with its lines moved verbatim (v, a line comparison).

| Check, 2026-10-18 | Result |
|---|---|
| `smoke`, `full`, `WW_KOKKOS_SRCE_LANES=8`, strict, poisoned | every model file byte-identical to the Fortran of the same executable; every file but the NetCDF to `--ww3-noaa`'s (v) |
| `srce.batch.kernel`, `full`, one thread on a performance core, 3 alternated runs each | 105.17 s with 1 point per team, 99.77 s with 8: 5.1 % less (v, [log](../../docs/log/2026-10-18-srce-lanes-sin4.md)) |
| `ww3_shel`, `full`, 32 threads, 3 alternated runs each | 15.88 s with 1, 15.47 s with the default 8: 2.6 % less (v, the same log) |
| `bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --kokkos resident --build-only` | compiles and links, no warning; the lane path is host-only and a device keeps one point per team; nothing run on a device (v) |

### `W3SDS4` with one point per vector lane (plan 005, unit L3)

`w3srce_lanes` calls `st4::w3sds4_lanes<8>` once per step for the points still in the loop
(`:1303`). `w3sds4_point` is now the parts `sds4_prep`, `sds4_mss`, `sds4_sat`, `sds4_case1`,
`sds4_case2`, `sds4_case3`, `sds4_turb` and `sds4_whitecap` (`kokkos/src/ww_kokkos/st4_sds4.hpp`),
its lines moved without a change (v, a line comparison). The mean-square-slope sums
(`w3src4md.F90:2228-2254`), the saturation integral (`:2262-2290`) and the wave-turbulence and
cumulative loops (`:2533-2575`) run on vectors of eight `REAL`, one point per lane, each lane's
sums its own and in the routine's order; the libmvec sites stay one grouped call per point.

| Check, 2026-10-18 | Result |
|---|---|
| `smoke`, `full`, `WW_KOKKOS_SRCE_LANES` 1 and 8, strict, poisoned | every model file byte-identical to the Fortran of the same executable; every file but the NetCDF to `--ww3-noaa`'s (v) |
| `just regtest-selected` | `ww3_tp2.15` x4 and `ww3_ts2` `ST4_PR3_UQ`: `test.comp` 0 files different, `nccmp-tol` PASS (v) |
| `srce.batch.kernel`, `full`, one thread on a performance core, 3 alternated runs each | 104.99 s with 1 point per team, 80.55 s with 8: 23.3 % less, L2 and L3 together (v, [log](../../docs/log/2026-10-18-srce-lanes-sds4.md)) |
| `--gpu --build-only` | compiles and links, no warning; nothing run on a device (v) |

## Benchmarks

One CPU measurement of the batched path, after the replay above passed on the same tree
(2026-10-17, v): `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --kokkos SRCE --repeat 3`,
`switch_lab_ompg`, the machine above, `OMP_NUM_THREADS` unset (32 threads), `ww3_shel` wall time.

| Run | Three runs (s) | Median (s) |
|---|---|---|
| `--ww3-noaa` (pure NOAA WW3, OpenMP) | 25.26, 25.86, 24.26 | 25.26 |
| `--ww3-gpu`, Kokkos `W3SRCE` batched, OpenMP backend | 31.20, 31.71, 31.87 | 31.71 |

On this CPU the batch is 0.80x of WW3's own OpenMP loop. It is a CPU number on the OpenMP
backend, not a GPU one and not a projection of one. Why it is slower here was not measured ⚠ (one
guess: most of `w3srce_team` runs in `Kokkos::single`, so every thread of a team past the first
waits). With `switch_lab_shrd`, where WW3 has one thread, the full ran 34.71 s with the batch
against 154.70 s for `--ww3-noaa` (one run each, not a median).

On the resident spectrum (`513954a6`), the same command after the replay of
[Resident spectrum](#resident-spectrum-wfip-0005-units-1-and-2) passed on the same tree,
2026-10-17, with the machine shared with other sessions (load average about 35) ⚠:

| Run | Three runs (s) | Median (s) |
|---|---|---|
| `--ww3-noaa` (pure NOAA WW3, OpenMP) | 46.46, 29.33, 45.48 | 45.48 |
| `--ww3-gpu`, Kokkos `W3SRCE` on the resident `VA`, OpenMP backend | 67.35, 47.84, 67.43 | 67.35 |

0.68x; the spread of `--ww3-noaa` itself (29 to 46 s) says the load, not the change, sets these
numbers, so they are not a speed-up or slow-down of unit 2 ⚠. A quiet machine is needed.

<a id="how-it-was-regtested"></a>

## WW3 regtests

(v) The resident CUDA selection passed all seven model entries on 2026-12-06.
Five entries recorded W3SRCE execution. See the
[serial CUDA run record](../../docs/log/2026-12-06-st4-cuda-resident-serial.md)
for the command, source pins and comparator results.

Earlier CPU smoke and full replays are described above. On 2026-10-15 (v), `openmp-release` and `serial-debug` built with no warning, ctest
10/10 each (the intro programs' and tools' tests; the port has none, ADR-0010); `cuda-release`
compiled, never run; the fork branch built and linked `ww3_shel` with `KOKKOS`, not run. The
checkpoint (plan §7) adds `SRCE` to `WW3GPU_ROUTINES` and runs `just smoke-ww3-gpu`,
`just full-ww3-gpu` and `just ww3-gpu-matrix` on the CPU.

## SEED, FLD2 and no LN1 (2026-10-19, goal be5bdbea-3817)

The kernel also translates, each chosen by a flag of the packet, the switch without `LN1` (`VSLN` stays 0, no `W3SLN1`
call; `LN0` or `SEED` in its place), `SEED` (`w3srcemd.F90:1970-1982`) and `FLD2` (`CALC_FPI` and `W3FLD2`, `:2278-2301`,
with the `HSTOT` of `:1816-1847`; [W3FLD2](W3FLD2_KOKKOS.md), [APPENDTAIL](APPENDTAIL_KOKKOS.md)). The fork gate admits them
(`PATCH.md` section 32, fork branch `ww3-gpu/gfs-srce-be5bdbea`); `FLD1` and the other switches stay refused. The switch of
WW3's GFS-Wave regtests (`ww3_ufs1.2/input/switch_MPI_OMPH`) now takes the batched path. Static parity and the CPU runs:
[`docs/log/2026-10-19-gfs-srce-seed-fld2.md`](../../docs/log/2026-10-19-gfs-srce-seed-fld2.md); regtests postponed (ADR-0016).
`FPI` is a new row of the batch's scalar packet, written back to `FPIS` under `FLD2`.
