# Static verification of `ww3gpu_lab_switch` overlays on parallel and grid keys

2026-12-04, agent, #302 (MPI-28, preparation queue #286). Baseline: `f783275`, `WW3@30cd0999`.

## Question

When `WW3GPU_LAB_SWITCH=ON` overlays `switches/switch_lab_shrd` onto a `matrix.base` switch via `ww3gpu_lab_switch` (`regtests/cmake/ww3gpu_common.cmake:249-266`), which WW3 switch groups are replaced, which parallel (`DIST`, `MPI`, `OMPG`, `OMPH`), unstructured (`PDLIB`, `SCOTCH`, `METIS`), and moving-grid (`MGW`, `MGWIND`, `MGP`, `MGG`) keys are preserved, and which matrix selectors become misleading after the overlay?

## What was done

Static inspection of `ww3gpu_lab_switch`, `ww3gpu_select_entries` (`regtests/cmake/ww3gpu_common.cmake`), `regtests/CMakeLists.txt`, `regtests/cmake/stage.cmake`, `regtests/cmake/run_entry.cmake`, `switches/switch_lab_shrd`, and `WW3/model/src/cmake/switches.json` at `WW3@30cd0999`, plus two narrow fixture assertions added to `regtests/cmake/selftest.cmake:239-246`. No overlay behavior was changed, and no WW3 build or regtest was run (postponed to the validation phase per ADR-0016 ⚠).

Machine: Linux workstation, toolchain from `picasso/labs/pratico#ww3` (GNU Fortran 16.2.0, Open MPI 5.0.11, netcdf-c 4.10.1 / netcdf-fortran 4.4.6-development).

Commands run (in worktree `/home/hoffmann/code/ww3-gpu-wt-302` at `f783275`, `WW3@30cd0999`):

```bash
just --set pratico /home/hoffmann/code/ww3-gpu/picasso/labs/pratico ww3-gpu-matrix-selftest
just --set pratico /home/hoffmann/code/ww3-gpu/picasso/labs/pratico ww3-gpu-matrix-list mpi
WW3GPU_LAB_SWITCH=ON just --set pratico /home/hoffmann/code/ww3-gpu/picasso/labs/pratico ww3-gpu-matrix-list mpi
bash scripts/vale.sh docs/log/2026-12-04-verify-lab-switch-overlays.md docs/log/README.md
```

## Result

### Replaced and preserved switch groups

`ww3gpu_lab_switch` (`regtests/cmake/ww3gpu_common.cmake:249-266`) strips every token from the entry switch that matches:

```text
^((FLX|FLD|LN|ST|STAB|NL|BT|DB|TR|BS|IC|IS|REF)[0-9]+|MLIM|SEED)$
```

and appends every token from the lab switch (`switches/switch_lab_shrd` in `regtests/cmake/stage.cmake:24,48`) that matches the same regex (v, `ww3gpu_common.cmake:250-265`).

Against `WW3/model/src/cmake/switches.json` at `WW3@30cd0999` (v):

- **Replaced groups (14 categories)**: `stress` (`FLX0..5` -> `FLX0`), `dstress` (`FLD0..2` -> stripped, absent from `switch_lab_shrd`), `s_ln` (`LN0`, `LN1`, `SEED` -> `LN1`), `sterm` (`ST0..4`, `ST6` -> `ST4`), `stab` (`STAB0`, `STAB2`, `STAB3` -> `STAB0`), `s_nl` (`NL0..5` -> `NL1`), `s_bot` (`BT0`, `BT1`, `BT4`, `BT8`, `BT9` -> `BT1`), `s_db` (`DB0`, `DB1` -> `DB1`), `miche` (`MLIM` -> `MLIM`), `s_tr` (`TR0`, `TR1` -> `TR0`), `s_bs` (`BS0`, `BS1` -> `BS0`), `s_ice` (`IC0..5` -> `IC0`), `s_is` (`IS0..2` -> `IS0`), and `reflection` (`REF0`, `REF1` -> `REF0`).
- **Preserved parallel keys**: `shared` (`SHRD`, `DIST`), `mpp` (`SHRD`, `MPI`), `mpiexp` (`MPIBDI`), `thread` (`OMPG`, `OMPH`), `scripmpi` (`SCRIPMPI`), `cou` (`COU`), and `oasis` (`OASIS`).
- **Preserved unstructured and decomposition keys**: `pdlib` (`PDLIB`) and `ddlib` (`METIS`, `SCOTCH`).
- **Preserved grid, propagation, and moving-grid keys**: `GSE` (`PR0..3`), `prop` (`PR0`, `PR1`, `UQ`, `UNO`), `smcg` (`SMC`), `rotag` (`RTD`), `mgwind` (`MGWIND`, and `MGW` as used in `matrix.base` switches such as `WW3/regtests/mww3_test_05/input/switch`), `mgprop` (`MGP`), `mggse` (`MGG`), `pdif` (`XW0`, `XW1`), `tdyn` (`TDYN`), `dss0` (`DSS0`), `refrx` (`REFRX`), and `subsec` (`SEC1`).
- **Preserved source-term-adjacent keys outside the regex**: `snls` (`NLS`, `switches.json:314-323`), `uost` (`UOST`, `switches.json:812-821`), `ig` (`IG1`, `switches.json:652-661`), and `XX0` (present in `switch_lab_shrd` but not matched). An entry with `NLS`, `UOST`, or `IG1` keeps that key beside the overlaid `switch_lab_shrd` source terms.
- **Preserved forcing, output, and build keys**: `grib` (`NOGRB`, `NCEP2`), `SCRIP`, `SCRIPNC`, `WNT0..2`, `WNX0..2`, `WCOR`, `RWND`, `WRST`, `CRT0..2`, `CRX0..2`, `TIDE`, `O0..O14`, `TRKNC`, `B4B`, `BIN2NC`, `ASCII`, `MEMCHECK`, `SETUP`, `MPRF`, `NNT`, `NCO`, `F90`, `NOPA`, `LRB4`, `NC4`.

### Fake switch strings and fixture verification

Lab switch input (`switches/switch_lab_shrd`, v):

```text
F90 NOGRB NOPA LRB4 NC4 SHRD PR3 UQ FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0 XX0 WNT1 WNX1 RWND CRT1 CRX1 O0 O1 O2 O3 O4 O5 O6 O7 O14
```

1. **Structured input** (hybrid `DIST MPI OMPG OMPH`, `PR3 UQ`, moving-grid `MGW MGP MGG MGWIND`, `ST2`/`FLX2`/`STAB2` physics):
   - Input:
     `NOGRB DIST MPI OMPG OMPH PR3 UQ FLX2 LN1 ST2 STAB2 NL1 BT0 DB0 TR0 BS0 IC0 IS0 REF0 WNT1 WNX1 RWND CRT1 CRX1 MGW MGP MGG MGWIND O0 O1`
   - Expected output:
     `NOGRB DIST MPI OMPG OMPH PR3 UQ WNT1 WNX1 RWND CRT1 CRX1 MGW MGP MGG MGWIND O0 O1 FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0`
2. **Unstructured input** (`DIST MPI PDLIB SCOTCH`, `SCRIP`, `PR3 UQ`, `BT4`/`TR1`/`IC4`/`REF1` physics, plus `UOST`):
   - Input:
     `NOGRB TRKNC DIST MPI SCRIP PR3 UQ PDLIB SCOTCH FLX0 LN1 ST4 STAB0 NL1 BT4 DB1 MLIM TR1 BS0 IC4 IS0 REF1 UOST WNT2 WNX1 RWND CRT1 CRX1 O0 O1`
   - Expected output:
     `NOGRB TRKNC DIST MPI SCRIP PR3 UQ PDLIB SCOTCH UOST WNT2 WNX1 RWND CRT1 CRX1 O0 O1 FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0`

The existing fixtures in `regtests/cmake/selftest.cmake:231-238` only tested `SHRD OMPG ... MGW` and `DIST MPI ... SEED FLD2`, leaving hybrid `DIST MPI OMPG OMPH` + `MGP MGG MGWIND` and unstructured `DIST MPI PDLIB SCOTCH` + `UOST` uncovered. Both cases were added to `regtests/cmake/selftest.cmake:239-246`.

### Selectors that become misleading after overlay

1. **`WW3GPU_PHYSICS` and `WW3GPU_ROUTINES` (`regtests/CMakeLists.txt:106,191`)**: `ww3gpu_select_entries` inspects the un-overlaid switch files in `WW3/regtests/` (`ww3gpu_common.cmake:371-396`). Under `WW3GPU_LAB_SWITCH=ON`, selecting a non-lab routine such as `SIN6` (`ST6`) or `FLX2` picks entries whose pre-overlay switch has `ST6` or `FLX2`, then `stage.cmake:47-49` overwrites those words with `FLX0 ... ST4 ... NL1`. Meanwhile, `run_entry.cmake:46-66` also reads the un-overlaid `WW3/regtests/` switch to build its `active` routine list, so it would look for log lines of routines no longer compiled into the overlaid executable (v, code inspection; runtime failure not executed ⚠).
2. **`WW3GPU_SWITCH_WORDS` on source-term keys (`regtests/CMakeLists.txt:109,131-135,191`)**: Any source-term token in `WW3GPU_SWITCH_WORDS` (for example `ST4`, `NL1`, `BT4`, `IC1`, `REF1`, `!ST6`) filters the pre-overlay switch, not the post-overlay switch. Entries excluded for lacking `ST4` or `NL1` before overlay would satisfy both after overlay; entries selected for `BT4`, `IC1`, or `REF1` lose those switches after overlay (v).
3. **Pre-overlay `ST4` + `FLX5` exclusion (`ww3gpu_common.cmake:381-385`)**: `ww3gpu_select_entries` drops any switch containing both `ST4` and `FLX5` before overlay, even though `ww3gpu_lab_switch` replaces `FLX5` with `FLX0` (v).
4. **CTest entry names and staged switch filenames (`regtests/CMakeLists.txt:248`, `stage.cmake:41-42`)**: The `-s <sw>` label is preserved in `NNN:<test>:<sw>` and `switch_<sw>_KOKKOS` even after the source terms change. In `ww3-gpu-matrix-list mpi` at `WW3@30cd0999` (161 entries total, identical count with `WW3GPU_LAB_SWITCH=ON`), 83 entries carry `ST1_`, `ST2_`, `ST3_`, or `ST6_` in `<sw>` and 4 carry `FLD` (v, command output above). After overlay, all 161 run `switch_lab_shrd` source terms.
5. **Grid topology is not a switch word**: `PDLIB` (25 of the 161 `mpi` entries have `PDLIB` in `<sw>`, v) identifies MPI-decomposed unstructured grids, but non-PDLIB unstructured or tripole grids carry no grid-type switch token (as noted in `regtests/CMakeLists.txt:34-35`). `WW3GPU_SWITCH_WORDS` cannot separate those grids before or after overlay.
6. **Selectors that stay accurate**: `WW3GPU_SELECTION` (`serial`, `omp`, `mpi`, `all`) and non-source-term `WW3GPU_SWITCH_WORDS` (`DIST`, `MPI`, `SHRD`, `OMPG`, `OMPH`, `PDLIB`, `SCOTCH`, `METIS`, `PR3`, `UQ`, `MGP`, `MGG`) match the overlaid switch because `ww3gpu_lab_switch` preserves all of those tokens (v).

### Gate results

- `just --set pratico /home/hoffmann/code/ww3-gpu/picasso/labs/pratico ww3-gpu-matrix-selftest`: passed (`WW3@30cd0999`: 99 serial, 50 omp, 161 mpi, 310 all; resident preset: 7 serial, 0 omp, 0 mpi, 7 all; `ww3gpu_matrix self-test: ok`) (v).
- `just --set pratico /home/hoffmann/code/ww3-gpu/picasso/labs/pratico ww3-gpu-matrix-list mpi`: passed (`Total Tests: 161`, identical with `WW3GPU_LAB_SWITCH=ON`) (v).
- `bash scripts/vale.sh docs/log/2026-12-04-verify-lab-switch-overlays.md docs/log/README.md`: 0 errors (v).

## What it changes

`regtests/cmake/selftest.cmake` now guards both structured hybrid MPI + OpenMP + moving-grid overlays and unstructured `DIST MPI PDLIB SCOTCH` + `UOST` overlays. `ww3gpu_lab_switch` itself is unchanged; any future MPI matrix run using `WW3GPU_LAB_SWITCH=ON` should avoid source-term selectors in `WW3GPU_ROUTINES` or `WW3GPU_SWITCH_WORDS` and account for `UOST`, `NLS`, and `IG1` surviving the overlay. Actual compilation and execution of overlaid MPI switches remain postponed to the validation phase (ADR-0016) ⚠.
