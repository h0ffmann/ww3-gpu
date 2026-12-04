# Resident `W3ULEV` and asymmetric CPU-MPI vs GPU-CUDA comparison

Date, author, issue #42, 2026-12-04. Session: `goal/42-resident-ulev-compare`.

## Question

What remained to keep `VA` resident on water-level update steps (`FFLEV`, e.g. `coast`) and to
compare an N-rank CPU MPI run against an M-rank GPU CUDA run with one `just` command?

## What was done

1. **Wired `W3ULEV` onto the resident `VA` (`PATCH.md` section 48, ABI `0.25.0`).** Added
   `kokkos/src/fortran_iface/ulev_c.hpp`, `ulev_shim.cpp`, `parts.d/ulev.txt`, and fork module
   `WW3/model/src/w3kokkos_ulevmd.F90` with the `W3WAVE` hunk (`w3wavemd.F90:1485`, fork branch
   `ww3-gpu/resident-ulev`). Behind opt-in `WW_KOKKOS_ULEV=1` (in `kOptInOnly`, so `WW_KOKKOS_ALL`
   keeps Fortran by default), `ww_ulev_va` runs the reviewed `kokkos/src/ww_kokkos/updt_w3ulev.hpp`
   translation directly on `ww::resident::device_va` and marks `device_written`, eliminating the
   whole-`VA` host↔device round-trip on every water-level update step under `W3_SHRD` and
   `W3_MPI` (`W3_DIST`).
2. **Upgraded `scripts/ww3-gpu-compare.sh` (`just compare-ww3-gpu`).** Added
   `WW3GPU_CPU_MPI_RANKS` / `WW3GPU_GPU_MPI_RANKS` and `WW3GPU_CPU_SWITCH` / `WW3GPU_GPU_SWITCH`
   overrides (defaulting to `WW3GPU_MPI_RANKS` and `WW3GPU_SWITCH`), `CPU/CUDA` speedup output,
   `WW_KOKKOS_VA_COUNT=1` GPU transfer reporting, and `--self-test`.

## Result

- (v) `bash -n scripts/ww3-gpu-compare.sh`, `shellcheck scripts/ww3-gpu-compare.sh`, and
  `bash scripts/ww3-gpu-compare.sh --self-test` passed.
- (v) `just kokkos-test serial-debug`: 11/11.
- (v) `just kokkos-test openmp-release`: 11/11.
- (v) `cmake -S kokkos --preset cuda-release` and build under `picasso/labs/pratico#cuda`:
  compiled `ulev_shim.cpp` and linked all Kokkos targets.
- (v) `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only` on `switch_lab_shrd`,
  `WW3GPU_SWITCH=switch_lab_mpi`, and `WW3GPU_SWITCH=switch_lab_mpi_ref1`: all built `ww3_shel`
  against `ww_kokkos 0.25.0`.
- (v) `python3 scripts/port_score.py --write` / `--check`, `git diff --check`, and `vale` clean
  (0 errors).

## Not run

⚠ No `coast` or `DIST MPI` water-level parity replay, no `just compare-ww3-gpu` GPU execution,
and no WW3 regtest matrix run (postponed to the owner's validation phase per ADR-0016 and
ADR-0020).
