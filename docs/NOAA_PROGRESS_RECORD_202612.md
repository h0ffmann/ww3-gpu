# A bit-identical Kokkos runtime for WAVEWATCH III: 24-hour results on four builds

15 December 2026. This record is for wave-modelling physicists and WW3 developers. It states what
has run since the [October record](NOAA_PROGRESS_RECORD_202610.md) of 18 October: one 24-hour
forecast on a quarter-degree grid through four builds, a 12-hour case with same-executable byte
parity on two Kokkos backends, and the regtest matrix verdicts behind them. Status: **WIP.** The
October record stays as it was written; where the two disagree, this one is current.

Code references are `file:line`. A number links the `docs/log/` entry and the `docs/data/` or
`site/data/` table that holds its raw runs. Nothing here is measured on a machine this repository
does not name.

## Status at a glance

| Question | Answer | Where |
|---|---|---|
| Does the default build change WW3? | Unchanged since October: every added line sits inside an `#if` on `W3_KOKKOS`, and with no flag the Fortran runs | October record, section 2 |
| Bit-identical to the Fortran on the CPU? | Yes, and the serial OpenMP matrix replay now covers 104 model entries with zero differences across 2317 file comparisons | section 5 |
| Bit-identical on a GPU? | Yes against the Fortran of the same executable on the serial CUDA matrix: 41 entries, zero differences across 946 comparisons, and 7 entries on the resident preset, zero across 190 | section 5 |
| Faster than the Fortran on a 24-hour forecast? | 12.46 times less `ww3_shel` wall time than NOAA WW3 on 32 OpenMP threads, median of three, one RTX 4090 against an i9-14900 | section 2 |
| Bit-identical on all four 24-hour builds? | Not claimed. Byte-for-byte holds for the native gridded file across NOAA and both Kokkos builds; MetOcean agrees on every common numeric field, and its file bytes differ | section 3 |
| Under MPI? | Being measured, not settled. The single-rank resident CUDA matrix has 41 strict passes of an 82-entry selection; [ADR-0020](ADRs.md#adr-0020) is still Proposed | section 5 |
| Ready for operations or for upstream? | Not yet. The gaps of the October readiness record stand, with three of them now narrower | [PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |

## How to read the marks

| Mark | Meaning |
|---|---|
| **Checked (v)** | Compared with a run output, a data file or the source code. The source is given. |
| **Assumption ⚠** | Not checked. A projection or an inference, not a measurement. |
| **Position** | The opinion of the author, given as a recommendation. |
| **WIP** | Work that started and is not complete. |

## 1. Summary

- **Checked (v).** One 24-hour forecast on a 241 × 41 quarter-degree grid ran on four builds of
  WW3 7.14 on the same inputs. Resident Kokkos on CUDA took 6.020 s against 75.020 s for NOAA
  WW3 on 32 OpenMP threads, 42.630 s for the same port on OpenMP, and 136.990 s for MetOcean's
  Fortran on 32 MPI ranks. Each figure is the median of three timed runs of `ww3_shel`
  (section 2).
- **Checked (v).** On that case, the CUDA build and the OpenMP build write the same bits: all
  three repeats of each, and the two backends against each other, byte-identical in
  `out_grd.ww3` and `ww3.field.nc`. The native gridded file of the standalone NOAA build is
  byte-identical to both Kokkos runs (section 3).
- **Checked (v).** Across a build boundary the NetCDF comparison is by field, not by file. NOAA
  and Kokkos agree on every common numeric field with `nccmp-tol`; their headers record different
  build switches. MetOcean's output agrees with NOAA on every common numeric field, and its file
  bytes differ. No claim of byte identity across that boundary is made here (section 3).
- **Checked (v).** Inside one executable, where the Fortran path and the Kokkos path are both
  compiled, the Kokkos output is byte-identical to the Fortran output on both backends. The
  12-hour `full` case records this for three repeats each of OpenMP and CUDA, and the serial CUDA
  matrix records it for 41 entries (sections 4 and 5).
- **Checked (v).** The port now covers 99.3 % of the profiled run time as translated code, 91
  routines wired into WW3 at the pin, and 28 routines with a regtest run recorded
  (section 6). The ledger block of [`kokkos/PORT_STATUS.md`](../kokkos/PORT_STATUS.md) is what a
  machine checks; this document quotes it.
- **Checked (v).** A defect on the Fortran side, not the port, explains two MPI entries that
  failed strict comparison on both paths (section 7).
- **Assumption ⚠.** Every December figure comes from one shared workstation, an Intel Core
  i9-14900 with one NVIDIA GeForce RTX 4090. Load averages were recorded around the runs and other
  jobs shared the machine. No number here is from the `piabrota3` runner: its GPU and MPI jobs are
  dispatch-only and none has run.

## 2. One 24-hour forecast through four builds

The case is the first member of the five-member quarter-degree ensemble: a 241 × 41 grid at 0.25°
spacing, 9321 sea points, 8 m/s uniform wind, and 25 hourly output times across a 24-hour
forecast. The grid step had already run, so each timing covers `ww3_shel` only.

Machine: Intel Core i9-14900, 24 cores, 32 hardware threads, one NVIDIA GeForce RTX 4090, shared
with other GPU jobs. Builds: NOAA WW3 at `dea641c4` with `switch_lab_ompg` on 32 OpenMP threads;
MetOcean's WW3 7.14 at `92e2cf6` on 32 MPI ranks; the fork at `cd057c92` with the resident preset,
on `switch_lab_shrd`, 32 host threads for OpenMP and one GPU for CUDA. ww3-gpu `bac8359`.

| Build | Threads or ranks | Runs (s) | Median (s) | Times the CUDA median |
|---|---|---|---:|---:|
| NOAA WW3 7.14, OpenMP | 32 threads | 74.789, 76.356, 75.020 | 75.020 | 12.46 |
| MetOcean WW3 7.14, MPI | 32 ranks | 132.210, 141.070, 136.990 | 136.990 | 22.76 |
| ww3-gpu, Kokkos OpenMP resident | 32 host threads | 42.630, 41.990, 43.280 | 42.630 | 7.08 |
| ww3-gpu, Kokkos CUDA resident | 1 GPU | 6.020, 6.240, 5.980 | 6.020 | 1.00 |

**Checked (v).** The 12.46 for NOAA against CUDA is the ratio the run record states, and the other
two are the quotients of the medians in the same column, to two decimals. The run record is
[the 24-hour spot of 6 December](log/2026-12-06-quarter-degree-24h-cuda-spot.md), and its raw times
and revisions are in [the table beside it](data/ww3_quarter_degree_24h_spot_20261206.tsv).

**Checked (v).** The command that reproduces the case, and the recipe behind it:

```bash
just benchmark-quarter-degree-heavy \
  --noaa-ref dea641c427588e5abae00c2fc16de283bf0cf67d --jobs 12
```

`benchmark-quarter-degree-heavy` runs `scripts/quarter_degree_benchmark.py --grid 241 41 --members
5 --hours 24 --parallel` (`justfile:83-84`). The timed leg inside the pinned CUDA shell, in a fresh
member directory, is:

```bash
env OMP_NUM_THREADS=32 OMP_DYNAMIC=FALSE OMP_PROC_BIND=false \
  WW_KOKKOS_ALL=0 WW_KOKKOS_PRESET=resident WW_KOKKOS_VA_POISON=1 \
  /usr/bin/time -f '%e' /path/to/ww3_shel
```

**WIP.** These are the times of member 1 of 5. The recipe takes five members, and the full
ensemble timing is recorded as pending ⚠ at that revision. The README carries the same caveat
("Full timing run pending ⚠").

## 3. What is byte-identical at 24 hours, and what is not

Each row is a comparison the December record states, with the files it covers. Nothing is inferred
from a transitive agreement.

| Compared | Files | Verdict |
|---|---|---|
| CUDA repeat 2 and 3 against repeat 1 | `out_grd.ww3`, `ww3.field.nc` | byte-identical (v) |
| CUDA resident against OpenMP resident | `out_grd.ww3`, `ww3.field.nc` | byte-identical (v) |
| Standalone NOAA against each Kokkos build | `out_grd.ww3` | byte-identical (v) |
| Standalone NOAA against each Kokkos build | `ww3.field.nc` | equal on every common numeric field, zero missing values in either direction by `nccmp-tol`; headers differ on the recorded build switches (v) |
| Kokkos OpenMP against the Fortran path of its own executable | `out_grd.ww3`, `ww3.field.nc` | byte-identical (v) |
| MetOcean against standalone NOAA | common numeric fields | equal, checked in both directions against the first snapshot (v) |
| MetOcean against a Kokkos build | any | not run as a pair ⚠ |

**Checked (v).** The CUDA runs used `WW_KOKKOS_VA_POISON=1`, so a host read that missed its device
sync would change an output file rather than pass.

**Assumption ⚠.** Two of the October limits are still open on this case. Same-executable CUDA
parity, the Fortran path against the CUDA path inside one executable on this member, is recorded
as pending, and the strict matrix regtest for the 24-hour case is recorded as pending. Section 4
closes the first of these on the 12-hour case, and section 5 on matrix entries, so the arithmetic
is proven elsewhere. It is not proven on this grid at this forecast length.

## 4. The 12-hour `full` case, where the parity is same-executable

The `full` case is `bench_small` on a 120 × 80 grid, `NK = 24`, `NTH = 24`, 12 hours, ST4 with the
DIA. The saved `ww3_grid.out` reports 9204 wet points
([the December timing page](WW3_FULL_MODEL_TIMING_202612.md)). Compilers: GNU
Fortran 16.2.0, Kokkos 5.2.2, CUDA 12.9, driver 595.112.07. Same machine as section 2.

| Build | Median (s) | Speed-up against NOAA |
|---|---:|---:|
| NOAA WW3 7.14, OpenMP | 27.75 | 1.00 |
| MetOcean WW3 7.14, MPI | 58.32 | 0.48 |
| ww3-gpu, Kokkos OpenMP | 13.89 | 2.00 |
| ww3-gpu, Kokkos CUDA | 2.29 | 12.12 |

**Checked (v).** Against the MetOcean MPI median, the CUDA median is 25.47 times smaller. Both
ratios and the three runs behind each median are in [the timing table](../site/data/full-model-timing.tsv).

**Checked (v).** This case carries the parity that section 3 lacks. For both Kokkos backends, all
three copies of `out_grd.ww3` and `ww3.field.nc` matched the same-executable Fortran run under
`cmp`. The first comparison against standalone NOAA matched the raw grid output and reported zero
difference in significant wave height with `nccmp-tol`. The three standalone NOAA runs matched
each other byte for byte on both files. The `cmp` loop that reproduces this is quoted in the
timing document.

**Assumption ⚠.** The one-minute load averages around the timed windows were 15.87 and 19.88 for
the CUDA series and 26.55 and 22.22 for the OpenMP series. The standalone NOAA series ran after
them. A sweep of CPU configurations and a strict matrix replay at the timing revision are recorded
as pending.

## 5. Regtest matrix verdicts since October

Every row: strict `test.comp`, the port's own banner lines excused by the rule of 4 December
(section 7), and `nccmp-tol` as a diagnostic that never turns a difference into a pass. October had
22 entries. These are the runs since.

| Selection | Entries | Files compared | Differences | Revisions | Log |
|---|---|---:|---:|---|---|
| Serial matrix, OpenMP backend, 1 thread | 104 model entries, 4 driver checks | 2317 | 0 | ww3-gpu `a63f08e` plus local edits, WW3 `30cd0999` | [2026-12-06](log/2026-12-06-serial-matrix-and-cuda-resident-batches.md) |
| Serial CUDA matrix, all parts, lab switch | 41 | 946 | 0 | ww3-gpu `5083a44`, WW3 `cd057c92` | [2026-12-05](log/2026-12-05-strict-cuda-serial-replay.md) |
| Serial CUDA matrix, resident preset | 7, plus 4 fixtures and checks | 190 | 0 | ww3-gpu `f31d181`, WW3 `cd057c92` | [2026-12-06](log/2026-12-06-st4-cuda-resident-serial.md) |
| CUDA ST1 OpenMP selection | 10 | 94 and 74 | 0 | 2026-12-05 | [log](log/2026-12-05-cuda-st1-omp-completion.md) |
| Resident CUDA, MPI profile, 1 rank per GPU | 41 of 82 at the 6 December checkpoint | per entry, all zero | 0 | ww3-gpu `f31d181` to `511a2e0`, WW3 `cd057c92` | [2026-12-06](log/2026-12-06-resident-cuda-validation.md) |

**Checked (v).** The serial OpenMP replay took 4715.28 s of wall time for 108 CTest passes. Summing
the `test_comp` column of its `summary.tsv` gives zero differences.

**Checked (v).** On the all-parts CUDA matrix, the `W3SRCE` counter was positive in 37 of the 41
entries. Entries 001, 002, 013 and 014 recorded no `W3SRCE` work, so they prove the wiring and not
the source term. On the resident preset, the 5 km Adriatic entry `004:ww3_tp2.15:default` was the
longest case at 512.57 s, with zero differences across 23 files and 137000 spectra through the
fused CUDA `W3SRCE`.

**Checked (v), partial.** The MPI selection at `cd057c92` has 82 entries. The one-job batch passed
001 through 011, a two-job batch added 18, and the checkpoint after entry 049 recorded 41 distinct
strict passes. The replays of 7 December add strict passes for 013 (`test.comp` 0/25), 038 (0/44),
the ESMF pair 077 and 078 (0/33 each, ESMF 8.9.0 at `84c0efc`) and the UFS entries 073, 074 and
075 at `511a2e0`. No single summary re-counts the total after those replays ⚠.

**Checked (v), open.** Entries 021 and 035 stay strict failures, 032 has no verdict, and four
groups stop for reasons outside the model arithmetic: 049 through 061 stop on both paths reading
an input, 062, 063 and 065 through 068 need the OASIS archive library, 064 and 070 need a launcher
change, and 081 and 082 need the ESMF cap. A full strict MPI verdict is pending ⚠.

## 6. How far the port is

The numbers below are the generated ledger block of [the port ledger](../kokkos/PORT_STATUS.md),
written by `python3 scripts/port_score.py --write` and checked by CI. `just port-score` prints them. The three levels are the ones AGENTS.md
defines: *translated*, *ported* (wired into WW3 at the pin behind its flag) and *regtested*.

| Level | Share of profiled run time | Lines of WW3 | Routines | Files |
|---|---:|---:|---:|---:|
| Translated | 99.3 % | 77268 of 263375 (29.34 %) | 344 of 1023 (33.63 %) | 70 of 147 |
| Ported | 99.3 % | 23995 of 263375 (9.11 %) | 91 of 1023 (8.90 %) | 35 of 147 |
| Regtested | 99.2 % | 9941 of 263375 (3.77 %) | 28 of 1023 (2.74 %) | 14 of 147 |

**Checked (v).** The port itself is 75140 lines in 380 files of C++ under `kokkos/src`. Five
routines carry the GPU status in [`ports.tsv`](../kokkos/ports.tsv): `w3srcemd:w3srce`,
`w3pro3md:w3xyp3`, `w3uqckmd:w3qck3`, `w3uqckmd:w3qck1` and `w3pro3md:w3ktp3`. Four rows are at L2,
which needs a regtest replay: `w3snl1md:w3snl1`, `w3snl1md:insnl1`, `w3profsmd:w3xypug` and
`w3profsmd:w3xypfsn2`.

**Checked (v).** The gap between 344 translated routines and 28 with a regtest run is the state of
the validation phase of [ADR-0016](ADRs.md#adr-0016). Most of the translated code has a static
parity argument and no run.

## 7. What changed since October

1. **The reference build moved.** Since 11 November the `--ww3` runtime is MetOcean's WW3 7.14 at
   tag `7.14.mos-92e2cf6`, and `--ww3-noaa` writes pure NOAA WW3 from the fork's own history. The
   pair-to-pair parity comparison still runs against `--ww3-noaa`, the fork's own base
   ([log](log/2026-11-11-one-ww3-reference-submodule.md)). October compared against the NOAA build
   as the reference.
2. **The GPU has run.** October stated the CUDA build compiles and had never run on a device.
   Section 5 gives 41 serial CUDA entries and 7 resident entries with zero differences, and
   sections 2 and 4 give device timings.
3. **MPI entered the port.** October held MPI out of scope under
   [ADR-0017](ADRs.md#adr-0017), which accepted that an MPI build keeps the Fortran path.
   [ADR-0020](ADRs.md#adr-0020) takes `DIST MPI` into the port and stands Proposed until the
   owner accepts it, and the units it plans are merged: the case runner, the partition and
   propagation paths, the restart pair, the PDLIB block solver, the per-output sync, and one device
   per node-local rank without launcher help
   ([M8](log/2026-12-04-m8-local-rank.md)). Six `switches/switch_lab_mpi_*` files build the
   configurations the section 5 MPI rows ran.
4. **A matrix rule changed, with a human review.** A `fort.*` text unit whose every differing line
   begins `  Kokkos ` is the port reporting its own banner. Since 4 December the driver records
   those as `port_banner`, keeps them out of the `test.comp` count, and lists them in the entry's
   `.test_comp.banner.log`. Nothing else is excused
   ([log](log/2026-12-04-port-banner-rule.md)).
5. **A Fortran defect was found, not a port defect.** Entries 021 and 035 differ on both paths.
   The cause is an uninitialized read in the Fortran: `w3uqckmd.F90:1276` reaches a value that
   `wmgridmd.F90:4718-4725` leaves unset
   ([log](log/2026-12-07-resident-cuda-mpi-replays.md)). Under the bit-for-bit rule this is reported
   as a difference, and the second Fortran run is what shows it is not the port.
6. **Resident CUDA no longer needs an operator at a terminal.** The rule was narrowed on 6
   December for `--ww3-gpu --gpu --kokkos resident` and the `mpi-resident` matrix profiles, which
   is what allowed the timings of section 2 to be measured in a batch. Every other CUDA run still
   asks for a typed yes, and no agent sets `WW3GPU_GPU_CONFIRMED`
   (commits `4ba0344` and `46a749b`).
7. **CI grew one host and no results.** Beyond h1, the CPU health job that runs on every pull
   request, `health-piabrota3.yml` adds h2 for the GPU smoke and h3 for a two-rank MPI smoke on
   the owner's runner. Both are dispatch-only and owner-only, and none has run ⚠
   ([log](log/2026-12-04-health-piabrota3.md)).

## 8. Limits

- **Checked (v).** Every timing of sections 2 and 4 is one process of `ww3_shel` on a shared
  workstation, median of three. The GPU is an RTX 4090, one device, one rank. Nothing here is an
  H100 figure, a multi-GPU figure, or a production grid.
- **Assumption ⚠.** The 24-hour case uses 8 m/s uniform wind. It exercises the source terms,
  propagation and output on a resident spectrum. It does not exercise time-varying forcing, ice,
  or the coupled paths.
- **Checked (v).** Two of the six runtimes `just run` offers have no 24-hour record. `--chaceon`
  has a counted but not judged byte diff on the smoke case and one three-hour case, and `--chaceon
  --gpu` stops before it builds. `--ww4` exits while a part is unported. Neither enters a table
  here ([log](log/2026-11-11-run-command-metocean-reference.md)).
- **Checked (v).** The unstructured PDLIB path stays translated, not wired: `pdlib_w3xypug`,
  `pdlib_w3xypfsn2` and the block solver are at status `ported` in the ledger sense of a
  translation that exists, and the MPI matrix rows that need PDLIB are among the stops of section
  5.
- **Checked (v).** Bit parity is shown for gfortran and g++ on x86-64, and on CUDA 12.9 with
  `WW_KOKKOS_LIBM` sending device libm calls to glibc copies. No device run has compared those
  copies to the host function by function, so a GPU figure is judged by `nccmp-tol` as well as by
  `cmp` ([`docs/GPU_LIBM_BITS_202610.md`](GPU_LIBM_BITS_202610.md)).
- **Assumption ⚠.** No number in this record is reproduced by CI. h1 runs one CPU smoke pair on
  every pull request. The matrix rows of section 5 ran on the owner's machine, from the commands
  quoted in each log.

## 9. What would close this record

1. Run the remaining four members of the 24-hour ensemble, so section 2 is a five-member median
   rather than a spot: `just benchmark-quarter-degree-heavy --noaa-ref dea641c4… --jobs 12`.
2. Close same-executable CUDA parity and the strict matrix replay on the 24-hour grid, the two
   pending marks of section 3.
3. Finish the 82-entry MPI selection, which needs the OASIS archive library, the launcher change
   for 064 and 070, and the ESMF cap for 077, 078, 081 and 082.
4. Re-count the MPI passes from one summary after those replays, so the total is one number from
   one file.
5. Dispatch h2 and h3 on `piabrota3`, so a GPU and an MPI smoke exist outside the workstation that
   measured everything here.
6. Record the 24-hour medians in `bench/results/` once the strict replay of item 2 exists. That is
   the store `scripts/results.py check` gates, and it is the step 9.1 of the October record that
   was never taken.

## 10. How to repeat

| What | Recipe |
|---|---|
| The 24-hour case on four builds, and its figure | `benchmark-quarter-degree-heavy`, `full_model_timing_plot.py` |
| The 12-hour `full` parity and timing pair | `scripts/ww3-gpu.sh` |
| The three matrix selections of section 5 | `just ww3-gpu-matrix`, `just ww3-gpu-matrix-cuda` |
| The ledger of section 6 | `just port-score`, gated by `scripts/port_score.py --check` |
| The timings store of item 6 of section 9 | `just results check` |

```bash
# One 24-hour member on four builds (section 2), and the README figure of it.
just benchmark-quarter-degree-heavy \
  --noaa-ref dea641c427588e5abae00c2fc16de283bf0cf67d --jobs 12
python3 scripts/full_model_timing_plot.py --heavy-quarter-degree-spot

# The 12-hour case: the Fortran path and the Kokkos path of one executable (section 4).
bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --kokkos resident

# The matrix selections of section 5. Each summary.tsv records strict file comparison.
WW3GPU_ROUTINES=SNL1,SDS4,SIN4,SPR4 WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix 2 serial
WW3GPU_KOKKOS=resident WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix-cuda 1 serial
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 1 mpi

# The ledger of section 6, and the store that item 6 of section 9 would write.
just port-score
python3 scripts/port_score.py --check
just results check
```

A run of any of these can carry `WW_KOKKOS_STRICT=1 WW_KOKKOS_VA_POISON=1` to stop at a fallback to
the Fortran and to turn a missed device sync into a changed output file.
