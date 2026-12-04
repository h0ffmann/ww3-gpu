# Resident `BT4`, `IC1`, and `IS1` in `W3SRCE` plus OpenMP and MPI vs CUDA compare recipes

Date, author, issue #42, 2026-12-04. Session: `goal/42-resident-srce-bt4-ic1-is1-compare`.

## Question

How do we keep `BT4` (SHOWEX bottom friction), `IC1` (uniform ice attenuation), and `IS1` (ice
scattering) resident inside `W3SRCE` under OpenMP and MPI, and compare both OpenMP and MPI CPU
runs (pure NOAA Fortran or Kokkos) against GPU CUDA runs from `just`?

## What was done

1. **Wired `BT4`, `IC1`, and `IS1` into the resident `W3SRCE` batch (`PATCH.md` section 49, ABI
   `0.26.0`).** Extended `srce_params.hpp`, `srce_kernel.hpp`, `resident_c.hpp`, `srce_shim.cpp`,
   and `WW3/model/src/w3kokkosmd.F90` (fork branch `ww3-gpu/resident-bt4-ic1-is1`) with
   `ww_srce_bt4_init`, `ww_srce_ic1_init`, `ww_srce_is1_init`, and `ww_srce_batch_ext_va`.
   Added `switches/switch_lab_mpi_bt4` and `switches/switch_lab_mpi_ic1_is1` and updated
   `kokkos/ports.tsv` for all five routines (`tabu_erf`, `insbt4`, `w3sbt4`, `w3sic1`, `w3sis1`).
2. **Upgraded `scripts/ww3-gpu-compare.sh` and `justfile` for OpenMP and MPI vs CUDA.** Added
   `WW3GPU_CPU_MODE=ww3-gpu|ww3-noaa` (allowing pure NOAA Fortran CPU OpenMP or MPI baselines),
   `WW3GPU_CPU_OMP_THREADS` / `WW3GPU_GPU_OMP_THREADS`, and the `just compare-ww3-gpu-omp` and
   `just compare-ww3-gpu-mpi` recipes.

## Result

- (v) `bash -n scripts/ww3-gpu-compare.sh`, `shellcheck scripts/ww3-gpu-compare.sh`, and
  `bash scripts/ww3-gpu-compare.sh --self-test` passed.
- (v) `just kokkos-test serial-debug`: 11/11.
- (v) `just kokkos-test openmp-release`: 11/11.
- (v) `cmake -S kokkos --preset cuda-release` and build under `picasso/labs/pratico#cuda`:
  compiled `srce_shim.cpp` and linked all Kokkos targets.
- (v) `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only` on `switch_lab_ompg`,
  `switch_lab_mpi_bt4`, and `switch_lab_mpi_ic1_is1`: all built `ww3_shel` against
  `ww_kokkos 0.26.0`.
- (v) `python3 scripts/port_score.py --write` / `--check`, `git diff --check`, and `vale` clean
  (0 errors).

## What it changes

Five more ported source-term routines now execute inside the resident `W3SRCE` batch across
OpenMP, MPI, and CUDA builds without whole-spectrum host copies, and both OpenMP-vs-CUDA and
MPI-vs-CUDA comparisons run through `just`. ⚠ Runtime parity replays for `BT4`, `IC1`, and `IS1`,
GPU execution, and the WW3 regtest matrix remain postponed per ADR-0016 and ADR-0020.
