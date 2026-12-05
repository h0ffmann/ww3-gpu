# CUDA W3SRCE team-size tuning hook and device libm sweep

Date, author, issue: 2026-12-05, Codex with owner-provided device run, #347 and #350.

## Question

Can CUDA W3SRCE execution geometry be tuned without changing per-point arithmetic, and does the
standalone device math sweep explain the model discrepancy?

## What was done

- On branch `goal/347-cuda-srce-runtime`, added `WW_KOKKOS_SRCE_TEAM_SIZE` to the batched W3SRCE
  CUDA team-policy construction. `AUTO` remains the default; a positive integer from 1 through
  1024 requests a team size. Host backends ignore the setting.
- Read `srce_kernel.hpp` and `snl1_team.hpp`: team loops assign independent points or bins to
  threads, and the per-bin statement order is unchanged by team assignment (v, source at
  `origin/main` `6c55203`, read 2026-12-05). The CUDA preset configured and compiled successfully
  with `nix develop "$PWD/picasso/labs/pratico#cuda" --command cmake -S "$PWD/kokkos" --preset
  cuda-release` followed by `nix develop "$PWD/picasso/labs/pratico#cuda" --command cmake --build
  "$PWD/kokkos/build/cuda-release"`; no CUDA model run with this branch's team-size override was
  performed, and no regtests were performed (⚠).
- The owner ran `bash scripts/libm_bits.sh --device` on an NVIDIA GeForce RTX 4090 on 2026-12-05
  and supplied the output in chat (v). For the reported `ww` rows, the checked 2^32-input sweeps
  report zero differing results for `expf`, `logf`, `sincosf`, `powf`, `tanhf`, `log10f`,
  `atan2f`, `coshf`, `sinhf`, `asinf`, and `acosf`; the CUDA-native comparison rows report
  differences for those functions where a CUDA row is printed. This standalone sweep does not
  show that the production SRCE call reaches every tested implementation or explain the model
  output discrepancy.
- The owner also supplied a later supervised run of `WW3GPU_RUNS=/tmp/ww3-profile-cuda
  WW3GPU_SWITCH=switch_lab_ompg bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident
  --timers` on the RTX 4090 (v, terminal output, 2026-12-05). It reports 15.44 s for CUDA
  `ww3_shel`, 14.025 s for `srce.batch.call` and 13.967 s for `srce.batch.kernel`, across 100
  launches; the same executable's Fortran path took 26.32 s. Pure NOAA Fortran took 33.64 s with
  OpenMP, 32 threads. The source checkout was `main` at `6c55203` with WW3 pin `30cd0999` (v,
  `git -C /home/hoffmann/code/ww3-gpu rev-parse --short HEAD` and `git -C
  /home/hoffmann/code/ww3-gpu -C WW3 rev-parse --short HEAD`, checked 2026-12-05). This was one
  run with fenced CUDA timers, not an uninstrumented three-run median; the reported speed ratio is
  not a validated benchmark (⚠).
- The owner then ran the uninstrumented `WW3GPU_SWITCH=switch_lab_ompg
  WW3GPU_RUNS=/tmp/ww3-auto bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident
  --repeat 3` sweep on the Intel Core i9-14900 and RTX 4090 (v, terminal output, 2026-12-05).
  With no explicit team-size variable, CUDA `ww3_shel` completed in a median 16.15 s across three
  Kokkos runs; the pure NOAA OpenMP run median was 26.00 s. The 1-minute load average was 11.02
  before and 14.63 after timing, above the bench table's load limit. The terminal prompt showed
  `main` with uncommitted changes, and the output did not include the CUDA team-size banner added
  by this PR, so this is a reference baseline, not evidence that the PR build ran. The run reports
  a same-executable Fortran `hs` maximum absolute difference of 2.384e-7 (tolerance pass), and
  bytewise differences in `out_grd.ww3` and `ww3.field.nc`. This is not an idle-machine result or
  a parity verdict (⚠).

## Result

The override makes the device team size selectable for a later supervised profile while keeping
the default launch shape and host execution unchanged (v, source review). Runtime improvement
from an explicit team size is not measured (⚠). The inference that CUDA-native differences do not
by themselves explain the model discrepancy follows from the configured `WW_KOKKOS_LIBM=ON` cache
and the standalone sweep (v, issue #350 evidence, 2026-12-05). The later one-run profile and the
three-run baseline still report the same-executable Fortran mismatch and bytewise file
differences (v, owner-provided terminal output, 2026-12-05). The SRCE model discrepancy remains
unresolved (⚠).

## What it changes

The owner directed runtime work to proceed while the discrepancy remains open. Under owner
supervision, compare `AUTO`, 32, 64, and 128 threads per team using the same full resident case
and machine. For each setting, run three uninstrumented repetitions and report the median; do not
use an Nsight Systems trace as the benchmark. Run the WW3 regtests only in the owner's validation
phase. Keep `AUTO` as the default until those measurements identify a faster setting.
