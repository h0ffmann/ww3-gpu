# MPI regtest cases mapped to Kokkos parts (configure and list only)

Date: 2026-12-04. Author: agent (`goal/281-mpi-cases-kokkos-parts`). For: #281, #42,
[`docs/plans/2026-11-01-002-mpi-kokkos-plan.md`](../plans/2026-11-01-002-mpi-kokkos-plan.md).
Baseline: `f783275` (`origin/main`) with `WW3@30cd0999` (v, `git rev-parse --short HEAD` and
`git -C WW3 rev-parse --short HEAD`).

## Question

Which `DIST MPI` cases in `WW3/regtests/bin/matrix.base` (at `WW3@30cd0999`) and in this
repository's own fixtures map cleanly to the wired Kokkos parts (`resident`, `all`, and opt-in
parts including `ULEV`, `PDLIB`, and `IC4`), why does the default `WW3GPU_SELECTION=mpi` with
`WW3GPU_KOKKOS=resident` select zero entries, and which required physics or forcing paths have no
matching MPI regtest entry yet?

## What was done

Configure and list only inside the pinned Nix toolchain (`picasso/labs/pratico#ww3`, GNU Fortran
16.2.0, Open MPI 5.0.11, NetCDF-C 4.10.1 / NetCDF-Fortran 4.4.6-development). No WW3 executable
was built or run, no regtest was executed, and `regtests/CMakeLists.txt` kept its `SHRD` default
for `WW3GPU_KOKKOS=resident` (`regtests/CMakeLists.txt:131-133`, `f783275`).

Commands run at `f783275` with `WW3@30cd0999` in separate build directories:

```bash
cmake -S regtests -B build/mpi-readiness-default \
  -DWW3GPU_SELECTION=mpi -DWW3GPU_KOKKOS=resident
cmake -S regtests -B build/mpi-readiness-explicit \
  -DWW3GPU_SELECTION=mpi -DWW3GPU_KOKKOS=resident \
  '-DWW3GPU_SWITCH_WORDS=ST4;NL1;PR3;UQ;MPI;!PDLIB;!MGP;!MGG'
ctest --test-dir build/mpi-readiness-explicit -N -L entry -FA '.*'
```

Static inspection checked `regtests/CMakeLists.txt`, `regtests/cmake/ww3gpu_common.cmake`,
`kokkos/src/fortran_iface/presets.txt`, `kokkos/src/fortran_iface/part_flags.cpp`,
`kokkos/src/fortran_iface/parts.d/*.txt`, `kokkos/src/fortran_iface/PATCH.md` sections 33 to 49,
the fork's `WW3/model/src/w3kokkos*.F90` setup guards at `WW3@30cd0999`, every switch file named by
`-i` and `-s` in `WW3/regtests/bin/matrix.base`, and this repository's `switches/` and
`kokkos/tests/fixtures/coast/` inputs (v).

## Result

### 1. Default empty selection vs. explicit MPI filter

Default (`build/mpi-readiness-default`, exit 0) (v):

```text
-- ww3-gpu-matrix: 0 mpi entries of .../WW3/regtests/bin/matrix.base with ANY ST4;NL1;PR3;UQ;SHRD;!PDLIB;!MGP;!MGG; Kokkos --kokkos resident (SRCE;XYP3;KTP3;OUTG;IOPE;UPDV;CPRT) on openmp
```

Why it is empty (v): when `WW3GPU_KOKKOS=resident` and `WW3GPU_SWITCH_WORDS` is unset,
`regtests/CMakeLists.txt:131-133` injects `ST4;NL1;PR3;UQ;SHRD;!PDLIB;!MGP;!MGG`. Because
`ww3gpu_select_entries` (`regtests/cmake/ww3gpu_common.cmake:391-406`) requires `MPI` for
`WW3GPU_SELECTION=mpi` and `SHRD` is mutually exclusive with `DIST MPI` in WW3 switches, the
intersection is 0 entries (`_expected_ANY_ST4_NL1_PR3_UQ_SHRD_NOTPDLIB_NOTMGP_NOTMGG_mpi 0` at
`regtests/CMakeLists.txt:181`).

Explicit filter (`build/mpi-readiness-explicit`, exit 0) (v):

```text
-- ww3-gpu-matrix: 35 mpi entries of .../WW3/regtests/bin/matrix.base with ANY ST4;NL1;PR3;UQ;MPI;!PDLIB;!MGP;!MGG; Kokkos --kokkos resident (SRCE;XYP3;KTP3;OUTG;IOPE;UPDV;CPRT) on openmp
```

`ctest --test-dir build/mpi-readiness-explicit -N -L entry -FA '.*'` listed 35 entries (Tests #5 to
#39, exit 0) (v). Grouped by test, resolved switch file (`-i` and `-s`), rank/thread options, and
static compatibility with `resident` at `WW3@30cd0999`:

| Entries | Test (`-i`, `-s`) | Resolved switch highlights | Rank / thread opts in `matrix.base` | Static `resident` status at `WW3@30cd0999` |
|---|---|---|---|---|
| 001 to 003 | `ww3_tp2.15` (`input`, `input_rho`, `-s MPI`) | `DIST MPI PR3 UQ FLX0 LN1 ST4 NL1 BT1 DB1` (no `MLIM`); `CURV`, `NONE` closure; `ww3_shel` | `-p $mpi -n $np` (`WW3GPU_MPI_RANKS`, default 4) | `SRCE` refused without `MLIM` (`w3kokkosmd.F90:2051`); passes all 7 `resident` parts with `WW3GPU_LAB_SWITCH=ON` (v). Needs `WW3GPU_DATA` (`wind.nc`). |
| 004 | `mww3_test_08` (`input`, `-s ST4_PR3_UQ_MPI`) | `DIST MPI PR3 UQ FLX0 LN1 ST4 NL1 BT0 DB0` (no `BT1`/`BT4`, `DB1`, `MLIM`); 2 `RECT` grids (`outer`, `inner`), `SMPL`; `ww3_multi` | `-m grdset_a -p $mpi -n $np` | `SRCE` refused without `BT1`/`BT4`, `DB1`, `MLIM`; passes all 7 `resident` parts with `WW3GPU_LAB_SWITCH=ON` (v). |
| 005 to 006 | `mww3_test_08` (`i_lowres_multi`, `i_lowres_multi_jonswap`, default `switch`) | `DIST MPI PR3 UQ FLX0 SEED ST4 NL1 BT1 DB0` (no `DB1`, `MLIM`); 1 `RECT` grid (`lowres`), `SMPL`; `ww3_multi` | `-m grdset_a -p $mpi -n $np` | `SRCE` refused without `DB1`, `MLIM`; passes all 7 `resident` parts with `WW3GPU_LAB_SWITCH=ON` (v). |
| 007 to 009 | `ww3_tp2.17` (`input`, `-s NO_PDLIB`) | `DIST MPI MLIM PR3 UQ FLX0 LN1 ST4 NL1 BT4 DB1`; grid `a` / `inla` is `UNST`; `LEV` forcing | `-g a` or `-m grdset_a`/`a1`, `-p $mpi -n $np` | `SRCE` passes (`BT4` admitted at `WW3@30cd0999`), `KTP3/OUTG/IOPE/UPDV/CPRT/ULEV` pass, but `XYP3` refuses `UNST` under `MPI` (`w3kokkos_prop3md.F90:202-205`) (v). Needs `WW3GPU_DATA`. |
| 010 to 011 | `ww3_tp2.21` (`input`, `-s NO_PDLIB`) | Same base plus `UOST`; grid `a` is `UNST` | `-g a` or `-m grdset_a`, `-p $mpi -n $np` | `SRCE` refuses `UOST` (`w3kokkosmd.F90:2056`) and `XYP3` refuses `UNST` under `MPI` (v). Needs `WW3GPU_DATA`. |
| 012 to 018 | `ww3_tp2.14` (`input_oas*`, `-s OAS*`) | `DIST MPI PR3 UQ ST4 NL1 BT4 DB1 MLIM IC2 REF1` (`OASICM` adds `IS2`); 6 of 7 pass `-C OASIS` | `-p $mpi -n $np` (entry 014 `OASACM3` uses `-n $halfnp`) | `SRCE` refuses `IC2` and `IS2` (`w3kokkosmd.F90:2054`); 6 of 7 also require OASIS3-MCT. Note: `ww3gpu_expand` (`ww3gpu_common.cmake:31-44`) does not expand `$halfnp` (v). |
| 019 to 028 | `ww3_ufs1.1` (`input`, `-s MPI`, `-s MPI_OMPH`) | `DIST MPI [OMPG OMPH] WRST PR3 UQ FLX0 SEED ST4 NL1 BT1 DB1 MLIM FLD2 O14 O15`; `RECT` (`SMPL`); `ww3_multi` | `-p $mpi -n $np` (019, 022); `-n $halfnp` (020); `-n $nr -t $nth` (021); `-n $npl/-n $npl1 -t $nth1/-t $nth` (023 to 026); `-C ESMF` (027 to 028) | Entries 019 (`grdset_c`) and 022 (`grdset_d`) pass all 7 `resident` parts natively without `WW3GPU_LAB_SWITCH` (v). Entries 021, 023 to 026 have `OMPG OMPH` (`WW3GPU_OMP_NESTED=ON`); 027 to 028 need ESMF; 020 uses unexpanded `$halfnp`. Needs `WW3GPU_DATA`. |
| 029 to 034 | `ww3_ufs1.2` (`input`, `-s MPI_OMPH`) | Same `switch_MPI_OMPH` as `ww3_ufs1.1`; 3 grids (`gnh_10m`, `gsh_15m` `RECT`/`SMPL`, `aoc_9km` `CURV`/`NONE`, plus `hafsl` `RECT`/`NONE`) | `-p $mpi -n $npl -t $nth1` (031 to 032 add `-C ESMF`) | Non-ESMF entries (029, 030, 033, 034) pass `resident` setup natively if `FLD2` tail parameters agree across grids (`w3kokkosmd.F90:2034-2040`) and `WW3GPU_OMP_NESTED=ON` (v). Needs `WW3GPU_DATA`. |
| 035 | `ww3_ufs1.3` (`input`, `-s MPI_OMPH`) | Same `switch_MPI_OMPH`; `RECT` grids; `ww3_multi` | `-m grdset_a -p $mpi -n $npl -t $nth1` | Same native `resident` status as `ww3_ufs1.2` with `WW3GPU_OMP_NESTED=ON` (v). Needs `WW3GPU_DATA`. |

### 2. Part activation tiers: `all` vs. `resident` vs. opt-in (`kOptInOnly`)

`part_flags.cpp:90-108` defines three distinct activation paths (v):

- **`WW_KOKKOS_ALL=1` (`all`)**: turns on non-opt-in parts only (`SNL1`, `SRCE`, `SPR0..6`,
  `SIN1..6`, `SDS1..6`, `SWL6`, `FLX1..5`, `FLX_TABLES`, and wave support `GATH`, `SCAT`, `UWND`,
  `UTRN`, `DZXY`, `MAP3`, `MAPT`, `DISTAB`). Unsupported switches fall back to Fortran (counted at
  exit unless `WW_KOKKOS_STRICT=1`). `WW_KOKKOS_ALL=1` never enables any `kOptInOnly` part.
- **`WW_KOKKOS_PRESET=resident` (`presets.txt:9`)**: enables the 7-part resident set
  `SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT` as explicit `=1` requests, so any unsupported switch stops
  in `KOKKOS_PART` (`w3kokkosmd.F90:1394-1399`) and `ww3gpu_kokkos_env` sets `WW_KOKKOS_STRICT=1`.
- **Opt-in parts outside `resident` (`kOptInOnly` in `part_flags.cpp:90-94`)**: `ULEV`, `PDLIB`,
  `IC4` (per-point `W3SIC4`), `ST4_TABLES`, and the non-PR3 propagation parts (`XYP1`, `KTP1`,
  `XYP2`, `KTP2`, `XYPUG`). None of these is turned on by `resident` or `all`; each requires its
  own `WW_KOKKOS_<PART>=1` or inclusion in a comma-separated `--kokkos` / `WW3GPU_KOKKOS` list.

### 3. MPI case-to-Kokkos coverage table

Every runtime parity verdict below is pending the owner's validation phase per ADR-0016 and
ADR-0020 (⚠).

| Category / physics | Positive candidate and exact Kokkos parts | Required / forbidden switch words | Known fallback and how to detect it | Output or counter showing path exercised | CTest selection or source-run command (configure/list or deferred run ⚠) | Status |
|---|---|---|---|---|---|---|
| Structured single-grid (`ww3_shel`) | `ww3_tp2.15` (`-i input -s MPI`, entries 001 to 003, `CURV`, `NONE` closure) with `WW3GPU_LAB_SWITCH=ON`: `resident` (`SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT`). Source-run without `WW3GPU_DATA`: repo `full` (`bench_small`) on `switches/switch_lab_mpi`. | Req: `DIST MPI PR3 UQ ST4 NL1 DB1 MLIM` and (`BT1` or `BT4`) and (`LN1` or `LN0` or `SEED`). Forb: `PDLIB MGP MGG FLX1..5 IC2 IC3 IC5 IS2 IG1 UOST O8 O9 T`. | Without `MLIM`, `W3KOKKOS_SRCE_SETUP` stops under `SRCE=1` or falls back under `ALL=1`. Runtime fallbacks in `OUTG` (`U3` Stokes, skewness, `WBT`, unallocated 3-D/P2SMS) or `CPRT` (NaN depth, `PTMEAN` bounds) stop under `WW_KOKKOS_STRICT=1` or print `ww_kokkos: calls left on the Fortran: ...` at exit. | `W3INIT` parts line (`SRCE=K XYP3=K KTP3=K OUTG=K IOPE=K UPDV=K CPRT=K`); `WW_KOKKOS_SRCE_COUNT=1`, `WW_KOKKOS_PROP3_COUNT=1`, `WW_KOKKOS_OUTG_COUNT=1`, `WW_KOKKOS_CPRT_COUNT=1`, `WW_KOKKOS_VA_COUNT=1` (includes `VA MPI exchange buffers filled`/`read`). | CTest: `cmake -S regtests -B build/mpi-readiness-explicit -DWW3GPU_SELECTION=mpi -DWW3GPU_KOKKOS=resident -DWW3GPU_LAB_SWITCH=ON '-DWW3GPU_SWITCH_WORDS=ST4;NL1;PR3;UQ;MPI;!PDLIB;!MGP;!MGG'` then `ctest --test-dir build/mpi-readiness-explicit -R '^00[1-3]:ww3_tp2\.15:MPI$'`. Source-run: `WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=4 bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --kokkos resident` ⚠. | Ready for validation ⚠ |
| Coastal water level (`W3ULEV`) and ice updates (`W3UICE`) | Repo `coast` (`kokkos/tests/fixtures/coast`, `RECT`, `LEV` + `ICE` + `CUR` + `WND`) on `switches/switch_lab_mpi`: `SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT,ULEV` (`resident` + opt-in `ULEV`). In `matrix.base`, no structured MPI entry combines `LEV` and `ICE` with `ST4 NL1 PR3 UQ !PDLIB`: `ww3_ufs1.1 -m grdset_c` covers `UPDV` (ice) on `RECT`, while `ww3_tp2.17 -s NO_PDLIB -g a` covers `ULEV` (`LEV`) on `UNST` without `XYP3`. | Same as `resident`, plus `ULEV` requires `DIST MPI` (or `SHRD`) and forbids `PDLIB REF1 TIDE SETUP S T T2 T3` (`w3kokkos_ulevmd.F90:55-60`). `UPDV` writes `VA` only under `IC0` (`w3kokkos_updvmd.F90:73`). | `ULEV` is opt-in (`kOptInOnly`): without `WW_KOKKOS_ULEV=1`, `W3WAVE` falls back to `W3KOKKOS_VA_HOST_WRITE` + Fortran `W3ULEV` (visible as whole-`VA` host syncs in `WW_KOKKOS_VA_COUNT=1` and `ULEV=F` on the parts line). If `ULEV=1` on a forbidden switch (`REF1`, `TIDE`, `SETUP`), `KOKKOS_PART` stops with `EXTCDE(1)`. | `W3INIT` parts line (`ULEV=K UPDV=K`); `WW_KOKKOS_ULEV_COUNT=1` (calls, sea points, field transfer bytes); `WW_KOKKOS_VA_COUNT=1` (zero whole-`VA` copies on `W3ULEV`/`W3UICE` steps). | Source-run: `WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=4 bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu --kokkos SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT,ULEV` ⚠. Follow-up: add a `matrix.base` or `scripts/ww3-gpu.sh` validation gate for `coast` under MPI (owner decision if a structured `LEV`+`ICE` regtest entry is needed). | Source-run ready; no combined `matrix.base` MPI entry ⚠ |
| Restart (`W3IORS`) and point output (`IOPE`) | `ww3_ufs1.1` (`-i input -s MPI -w work_c -m grdset_c`, entry 019, single `RECT` grid `glo_5deg` in `ww3_multi`, `WRST` + buoys + `PHS/PTP/PDIR` + `ICE`): native `resident` (`SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT`). Single-grid `ww3_shel`: repo `coast` on `switch_lab_mpi` (off-hour restarts at 05:30 and 11:30 + `points.list`). | Same as `resident`; `WRST` and `O14 O15` are admitted; `IOPE` requires `MPI` or `SHRD` and is bypassed under `LPDLIB` (`w3wavemd.F90`, `wmwavemd.F90:1363-1370`, `PATCH.md` §38, §45). | Under `MPI`, `W3IORS` (`J=4` and second restart stream `J=8`) always calls `W3KOKKOS_VA_HOST_READ` by design (`PATCH.md` §36, §45). If `IOPE=F` or `LPDLIB` is set, point output falls back to a whole-`VA` read (`WW_KOKKOS_VA_COUNT=1` increases). Second restart stream (`J=8`, M5) has no `matrix.base` MPI `ST4` entry. | `W3INIT` parts line (`IOPE=K`); `WW_KOKKOS_VA_COUNT=1` (column syncs for `IOPE` vs. whole-`VA` reads only at restart steps); `out_pnt.ww3` and `restart*.ww3` byte comparison (`test.comp`). | CTest: `ctest --test-dir build/mpi-readiness-explicit -R '^019:ww3_ufs1\.1:MPI$'` (needs `WW3GPU_DATA`). Source-run: `WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=4 bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu --kokkos resident,ULEV` ⚠. Follow-up for `J=8`: add a second-stream restart schedule to a `coast` hook or `ww3_shel.nml` test variant in validation. | Ready for `J=4` + `IOPE`; `J=8` has no `matrix.base` entry ⚠ |
| `PDLIB` unstructured MPI | Implicit block solver (M6): `ww3_tp2.17` (`-i input -s PDLIB -g c`, `IMPTOTAL=T`, `JGS_USE_JACOBI=T`, `JGS_LIMITER=F`) or `ww3_tp2.6` (`-i input -s PDLIB -g pdlib`). Explicit per-component (M6b): `ww3_tp2.17` (`-i input -s PDLIB -g b`, `EXPFSN=T`). Exact part: opt-in `PDLIB` only (`WW_KOKKOS_PDLIB=1`). | Req: `DIST MPI PDLIB` (`SCOTCH` or `METIS`). Forb: `WEIGHTS NOCGTABLE MGP` (`w3kokkos_pdlibmd.F90:204`), and `resident` parts (`SRCE`, `XYP3`, `KTP3`, `OUTG`, `UPDV`, `CPRT`, `ULEV` all refuse `PDLIB`). Runtime namelist guards: `IMPTOTAL` requires `JGS_USE_JACOBI=T`, rejects `JGS_LIMITER=T` with `FLSOU`, and rejects `JGS_TERMINATE_NORM` with `FSFREQSHIFT` and `FreqShiftMethod/=1`; explicit rejects `FSFCT` and `FSNIMP` (`w3kokkos_pdlibmd.F90:207-227`). | Opt-in (`kOptInOnly`): `WW_KOKKOS_ALL=1` leaves `PDLIB` on Fortran. Explicit `WW_KOKKOS_PDLIB=1` on an unsupported branch (e.g., `FSFCT` or `JGS_LIMITER=T`) stops in `KOKKOS_PART` with `EXTCDE(1)`. On a CUDA device build, `ww_pdlib_jgs_setup` refuses device execution space (host-only solver, `PATCH.md` §39). | `W3INIT` parts line (`PDLIB=K`). Note: `parts.d/pdlib.txt` declares `WW_KOKKOS_PDLIB_COUNT`, but `pdlib_shim.cpp` does not print an exit counter yet (v); `PDLIB=K` and `WW_KOKKOS_STRICT=1` are the current checks. | CTest: `cmake -S regtests -B build/mpi-pdlib -DWW3GPU_SELECTION=mpi -DWW3GPU_KOKKOS=PDLIB '-DWW3GPU_SWITCH_WORDS=MPI;PDLIB;!MGP'` then `ctest --test-dir build/mpi-pdlib -R 'ww3_tp2\.(6|17):PDLIB'`. Source-run build check: `WW3GPU_SWITCH=switch_lab_pdlib`. | Ready for CPU validation; device solver and `FSFCT` pending ⚠ |
| `mww3_test_08` (`ww3_multi` MPI) | `mww3_test_08` (`-i input -s ST4_PR3_UQ_MPI -m grdset_a`, entry 004, 2 nested `RECT` grids with `ICE` + point output; also entries 005 to 006 `i_lowres_multi*`): `resident` (`SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT`) with `WW3GPU_LAB_SWITCH=ON`, or `XYP3,KTP3,OUTG,IOPE,UPDV,CPRT` (no `SRCE`) on native switches. | Native switches lack `MLIM` and `DB1` (entry 004 also has `BT0`). With `WW3GPU_LAB_SWITCH=ON`, source terms become `switch_lab_shrd`'s (`LN1 ST4 NL1 BT1 DB1 MLIM`), keeping `DIST MPI PR3 UQ` and `mww3_test_08`'s grids and exchanges. | Native `switch_ST4_PR3_UQ_MPI` stops in `W3KOKKOS_SRCE_SETUP` if `SRCE=1`. Column-sync cache (`kMaxColSets=16`, `PATCH.md` §38) handles multi-grid exchanges without whole-`VA` reads; detect regressions via `WW_KOKKOS_VA_COUNT=1` and `WW_KOKKOS_STRICT=1`. | `W3INIT` parts line per grid (`SRCE=K ... CPRT=K`), `WW_KOKKOS_VA_COUNT=1` (column syncs in `wminiomd.F90` and `W3KOKKOS_IOPE_READ` in `wmwavemd.F90`), and `test.comp` on all 6+ output files (including re-check of the 2026-10-17 six-file difference noted in `PATCH.md` §38). | CTest: `cmake -S regtests -B build/mpi-mww3-08 -DWW3GPU_SELECTION=mpi -DWW3GPU_KOKKOS=resident -DWW3GPU_LAB_SWITCH=ON '-DWW3GPU_SWITCH_WORDS=ST4;NL1;PR3;UQ;MPI;!PDLIB;!MGP;!MGG'` then `ctest --test-dir build/mpi-mww3-08 -R 'mww3_test_08'`. | Ready for validation (needs `WW3GPU_LAB_SWITCH=ON` for `SRCE`) ⚠ |
| `REF1` (shoreline and iceberg reflection) | No `matrix.base` MPI entry passes `SRCE` natively with `REF1` (`ww3_tp2.14` has `IC2` and `-C OASIS`; `ww3_tp2.17 -i input_deep` has `PDLIB`; `ww3_tp1.9`, `ww3_tp2.5 -i input_REF`, `ww3_ts4` have `ST0 NL0 BT0 DB0`; `ww3_tp2.18` has `TIDE`; and `WW3GPU_LAB_SWITCH=ON` overwrites `REF1` with `REF0` at `ww3gpu_common.cmake:250`). Source-run candidate: repo `full` or `coast` (without `ULEV`) on `switches/switch_lab_mpi_ref1`: `resident` (`SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT`). | Req: `DIST MPI PR3 UQ ST4 NL1 DB1 MLIM REF1` and (`BT1` or `BT4`) and (`LN1`/`LN0`/`SEED`). Forb: `PDLIB IG1 IC2 IS2 UOST MGP MGG`, and `ULEV` (`w3kokkos_ulevmd.F90:58` refuses `W3_REF1`). | `W3KOKKOS_ULEV_SETUP` stops if `ULEV=1` with `REF1`. `W3KOKKOS_SRCE_SETUP` stops if `REF1` is paired with `PDLIB` or `IC2`. Unstructured `XYP3` also refuses `REF1` (`w3kokkos_prop3md.F90:198-200`). | `W3INIT` parts line (`SRCE=K XYP3=K ...`); `WW_KOKKOS_SRCE_COUNT=1` (resident batch `ww_srce_batch_ref1_va`, `PATCH.md` §40). | Source-run: `WW3GPU_SWITCH=switch_lab_mpi_ref1 WW3GPU_MPI_RANKS=4 bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --kokkos resident` ⚠. Follow-up / owner decision: either add a `REF1`-preserving mode to `WW3GPU_LAB_SWITCH` for `ww3_tp2.5 -i input_REF -s PR3_UQ_MPI`, or validate `REF1` via `switch_lab_mpi_ref1` on a reflection-enabled case. | Source-run ready; no native `matrix.base` MPI `SRCE` entry ⚠ |
| `TR1` (shallow-water triads) | No `matrix.base` MPI entry passes `SRCE` natively with `TR1`: `ww3_tp1.9 -s MPI` (`RECT`) uses `ST0 NL0 BT0 DB0 REF1`, and the other 6 MPI `TR1` entries (`ww3_tp2.17 -i input_deep*`, `ww3_tp2.19`) use `PDLIB`. Source-run candidate: repo `coast` or `full` on `switches/switch_lab_mpi_tr1`: `resident` (plus `ULEV` on `coast`). | Req: `DIST MPI PR3 UQ ST4 NL1 DB1 MLIM TR1` and (`BT1` or `BT4`) and (`LN1`/`LN0`/`SEED`). Forb: `PDLIB` (`w3kokkosmd.F90:2056,2100`), `IC2 IC3 IC5 IS2 IG1 UOST`. | `PDLIB` keeps `TR1` on Fortran (`w3srcemd.F90:1834,1853`). `WW3GPU_LAB_SWITCH=ON` on `ww3_tp1.9` would strip `TR1` to `TR0` (`ww3gpu_common.cmake:250`). Missing `ST4 NL1 BT1 DB1 MLIM` stops `SRCE=1` at setup. | `W3INIT` parts line (`SRCE=K`); `WW_KOKKOS_SRCE_COUNT=1` (resident batch calls `W3STR1` after `W3SNL1`, `PATCH.md` §47). | Source-run: `WW3GPU_SWITCH=switch_lab_mpi_tr1 WW3GPU_MPI_RANKS=4 bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu --kokkos resident,ULEV` ⚠. Follow-up: validate `TR1` on `coast` with `switch_lab_mpi_tr1` (shallow depths) or add a `TR1`-preserving switch override for `ww3_tp1.9 -s MPI`. | Source-run ready; no native `matrix.base` MPI `SRCE` entry ⚠ |
| `BT4` (SHOWEX bottom friction) | `matrix.base` MPI match: `ww3_tp2.17` (`-i input -s NO_PDLIB`, entries 007 to 009, `BT4 DB1 MLIM ST4 NL1`): `SRCE,KTP3,OUTG,IOPE,UPDV,CPRT,ULEV` (omits `XYP3` because grid `a`/`inla` is `UNST`). Structured `XYP3` + `BT4` source-run: repo `coast` or `full` on `switches/switch_lab_mpi_bt4` with `resident` (+ `ULEV` on `coast`). | Req: `DIST MPI PR3 UQ ST4 NL1 BT4 DB1 MLIM` and (`LN1`/`LN0`/`SEED`). Forb: `PDLIB MGP MGG IC2 IC3 IC5 IS2 IG1 UOST`. | `XYP3` stops on `ww3_tp2.17 -s NO_PDLIB` because `UNST` under `MPI` is unsupported (`w3kokkos_prop3md.F90:202-205`). Detect with `WW_KOKKOS_STRICT=1` or `XYP3=F`. | `W3INIT` parts line (`SRCE=K`); `WW_KOKKOS_SRCE_COUNT=1` (`ww_srce_batch_ext_va` with `BT4`, `PATCH.md` §49). | CTest (without `XYP3`): `cmake -S regtests -B build/mpi-bt4 -DWW3GPU_SELECTION=mpi -DWW3GPU_KOKKOS=SRCE,KTP3,OUTG,IOPE,UPDV,CPRT,ULEV '-DWW3GPU_SWITCH_WORDS=ST4;NL1;BT4;MPI;!PDLIB;!IC2'` then `ctest --test-dir build/mpi-bt4 -R 'ww3_tp2\.17:NO_PDLIB'`. Source-run: `WW3GPU_SWITCH=switch_lab_mpi_bt4 WW3GPU_MPI_RANKS=4 bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu --kokkos resident,ULEV` ⚠. | Ready (`ww3_tp2.17` without `XYP3`; `switch_lab_mpi_bt4` for structured `XYP3`) ⚠ |
| `IC1` and `IS1` (uniform ice attenuation and scattering) | No `matrix.base` MPI entry: `IC1` has 10 serial `SHRD ST0 NL0` entries (`ww3_tic1.1`, `ww3_tic2.1`, `ww3_tic2.2`, `ww3_tic1.4`) and `IS1` has 0 `matrix.base` entries (`WW3/regtests/ww3_ts1/input_icesct_IC1/switch` is `SHRD ST0 NL0 PR0` and not in `matrix.base`). Repo provides `switches/switch_lab_mpi_ic1_is1`, but `coast` and `full` lack `ICEP1` (`INFLAGS2(-7)`). | Req: `DIST MPI PR3 UQ ST4 NL1 DB1 MLIM` (`BT1`/`BT4`, `LN1`/`LN0`/`SEED`) plus `IC1` and/or `IS1`. Forb: `PDLIB IC2 IC3 IC5 IS2 IG1 UOST`. Note: `UPDV` only zeroes `VA` under `IC0`. | Under `W3_IC1`, `W3KOKKOS_SRCE_BATCH` stops with `EXTCDE(2)` if `INFLAGS2(-7)` (`ICEP1`) is false (`w3kokkosmd.F90:2531-2534`, matching `w3sic1md.F90:299-302`). | `W3INIT` parts line (`SRCE=K`); `WW_KOKKOS_SRCE_COUNT=1` (`ww_srce_batch_ext_va` with `IC1`/`IS1`, `PATCH.md` §49). | Follow-up / owner decision: supply an `ICEP1` forcing file (e.g. a `ww3_prnc_icep1.nml` input added to `coast` or a dedicated MPI `IC1`+`IS1` case hook) before running `WW3GPU_SWITCH=switch_lab_mpi_ic1_is1 WW3GPU_MPI_RANKS=4 bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu --kokkos resident,ULEV` ⚠. | Pending missing `ICEP1` input for MPI case ⚠ |
| `IC4` (empirical ice attenuation) | Per-point opt-in `IC4` on `matrix.base` MPI: `ww3_tp2.17` (`-i input_deep` and `input_deep_restart`, `-s PDLIB`, 3 entries): `WW_KOKKOS_IC4=1` (opt-in `IC4`, optionally alongside `PDLIB`). Resident batch `SRCE` with `IC4` (ABI 0.23, `PATCH.md` §46): no non-PDLIB `matrix.base` MPI entry; source-run uses `switches/switch_lab_mpi_ic4` with `resident` (needs `IC4` method/namelist parameters and `ICE` forcing, e.g. `coast` with `&SIC4`). | Per-point `IC4` (`w3kokkos_ic4md.F90:27`): req `IC4`, forb `BT8 BT9 S T T0 T1` (admits `PDLIB` and `MPI`). Resident `SRCE` with `IC4`: req `DIST MPI PR3 UQ ST4 NL1 DB1 MLIM IC4` (`BT1`/`BT4`, `LN1`/`LN0`/`SEED`), forb `PDLIB BT8 BT9 IC2 IC3 IC5 IS2 IG1 UOST`. | Per-point `IC4` is opt-in (`kOptInOnly`): `WW_KOKKOS_ALL=1` leaves `W3SIC4` on Fortran; status 201 delegates missing-parameter error to Fortran `W3SIC4` (`w3kokkos_ic4md.F90:65-67`). Resident `SRCE` refuses `PDLIB` (`w3kokkosmd.F90:2056`), and `IC4` methods 5 and 6 require `ICEP1..5` (`PATCH.md` §44, §46). | `W3INIT` parts line (`IC4=K` for per-point, `SRCE=K` for resident batch); `WW_KOKKOS_IC4_COUNT=1` (per-point calls) or `WW_KOKKOS_SRCE_COUNT=1` (resident batch IC4 point count). | CTest (per-point opt-in `IC4` under `PDLIB`): `cmake -S regtests -B build/mpi-ic4 -DWW3GPU_SELECTION=mpi -DWW3GPU_KOKKOS=IC4 '-DWW3GPU_SWITCH_WORDS=MPI;IC4'` then `ctest --test-dir build/mpi-ic4 -R 'ww3_tp2\.17:PDLIB'`. Source-run (resident `SRCE` with `IC4`): `WW3GPU_SWITCH=switch_lab_mpi_ic4 WW3GPU_MPI_RANKS=4 bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu --kokkos resident,ULEV` (with `&SIC4` method configured) ⚠. | Per-point ready on `ww3_tp2.17`; resident `IC4` needs `&SIC4` case input ⚠ |
| Unstructured non-PDLIB MPI propagation (`W3XYPUG` under `MPI`) | None (Kokkos part absent under `MPI`: `w3kokkos_prop3md.F90:202-205` restricts `XYP3` under `MPI` to `RLGTYPE`/`CLGTYPE` without `ICLOSE_TRPL`, leaving `W3XYPUG` on Fortran). | Affects `ww3_tp2.17 -s NO_PDLIB` (entries 007 to 009) and `ww3_tp2.21 -s NO_PDLIB` (entries 010 to 011). | `WW_KOKKOS_XYP3=1` stops in `KOKKOS_PART` with `EXTCDE(1)`; omitting `XYP3` leaves propagation on Fortran. | `XYP3=F` on `W3INIT` parts line when omitted; `EXTCDE(1)` if requested. | Pending port of unstructured non-PDLIB `MPI` exchange (or use `PDLIB` for unstructured MPI). | Pending (part absent) |

## What it changes

Nothing in `regtests/` or `kokkos/` changes here; `WW3GPU_KOKKOS=resident` keeps its `SHRD`
default in `regtests/CMakeLists.txt` until a separate change explicitly updates it. This table
gives the owner's validation phase an exact, switch-verified map of which MPI regtest entries and
source-run cases exercise each Kokkos part, which parts are opt-in (`ULEV`, `PDLIB`, `IC4`) versus
`resident` or `all`, and which four gaps need a small follow-up or owner decision before full MPI
coverage:

1. Expand `$halfnp` in `ww3gpu_expand` (`regtests/cmake/ww3gpu_common.cmake:31-44`) if entries 014
   (`ww3_tp2.14:OASACM3`) or 020 (`ww3_ufs1.1:MPI` `work_c_npl`) are to run through CTest.
2. Decide whether `REF1` and `TR1` MPI validation runs through `switches/switch_lab_mpi_ref1` and
   `switches/switch_lab_mpi_tr1` on repo cases or through a `REF1`/`TR1`-preserving override in
   `WW3GPU_LAB_SWITCH`.
3. Add an `ICEP1` (`INFLAGS2(-7)`) forcing input (and `&SIC4` namelist for `IC4` if desired) to a
   validation case before running `switch_lab_mpi_ic1_is1` or resident `switch_lab_mpi_ic4`.
4. Add a second-restart-stream (`J=8`) schedule to a validation run to exercise M5 under `MPI`.
