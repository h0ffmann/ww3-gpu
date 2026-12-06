# Remaining CUDA ST1 OpenMP matrix entries after the W3SIN1 fix

2026-12-05. Issues [#350](https://github.com/h0ffmann/ww3-gpu/issues/350) and
[#400](https://github.com/h0ffmann/ww3-gpu/issues/400). Follow-up to
[PR #410](https://github.com/h0ffmann/ww3-gpu/pull/410) and the
[post-merge replay of entries 002 and 003](https://github.com/h0ffmann/ww3-gpu/pull/411).

## Question

Do the seven remaining non-MPI ST1 OpenMP entries pass strict byte comparison on CUDA
after the W3SIN1 fix, and do their replay batches fit the two-hour budget?

## What was done

(v) The replay used merged ww3-gpu `2e3e8be`, WW3 `cd057c92`, and picasso `5da5237`
on an Intel Core i9-14900 and NVIDIA RTX 4090. The generated CTest list for the
non-MPI `omp` selection contained ten ST1 entries, 001 through 010. Entries 001
through 003 had already passed on the merged fix. The seven remaining entries ran
with their original switches and all Kokkos parts enabled. Fortran and Kokkos used
the same executable and four OpenMP host threads, with nesting disabled.

The first batch covered entries 004 through 007. The second covered 008 through
010. Each batch had its own build directory and a 110-minute timeout with up to
60 seconds for termination. The completed runs include staging, Kokkos setup,
model execution, comparison, and summary.

From the pinned checkout, the equivalent commands are below. Accept the GPU
prompt. Strict mode is the default for fresh build directories. Check
`WW3GPU_STRICT=ON` in the summary header if reusing a build.

```bash
export OMP_PROC_BIND=false WW3GPU_PROFILE=generic WW3GPU_KOKKOS=all
export WW3GPU_OMP_THREADS=4 WW3GPU_OMP_NESTED=OFF WW3GPU_LAB_SWITCH=OFF
just --set ww3gpu_build "$PWD/build/st1-a-" ww3-gpu-matrix-cuda 1 omp \
  -R '^(004:mww3_test_05:ST1_PR2_UQ_OMP|005:ww3_ts3:ST1_PR2_UNO_OMP|006:mww3_test_05:ST1_PR2_UNO_OMP|007:ww3_ts3:ST1_PR3_UQ_OMP)$'
just --set ww3gpu_build "$PWD/build/st1-b-" ww3-gpu-matrix-cuda 1 omp \
  -R '^(008:mww3_test_05:ST1_PR3_UQ_OMP|009:ww3_ts3:ST1_PR3_UNO_OMP|010:mww3_test_05:ST1_PR3_UNO_OMP)$'
```

## Result

- (v) Batch A passed its 4 entries and the summary check in 34 min 11 s. `test.comp` found zero differences in 94 file comparisons.
  - `004:mww3_test_05:ST1_PR2_UQ_OMP` had `0/27` differing files and 1,193,752 SIN1 spectra.
  - `005:ww3_ts3:ST1_PR2_UNO_OMP` had `0/20` differing files and 226,647 SIN1 spectra.
  - `006:mww3_test_05:ST1_PR2_UNO_OMP` had `0/27` differing files and 1,186,243 SIN1 spectra.
  - `007:ww3_ts3:ST1_PR3_UQ_OMP` had `0/20` differing files and 219,599 SIN1 spectra.
- (v) Batch B passed its 3 entries and the summary check in 28 min 55 s. `test.comp` found zero differences in 74 file comparisons.
  - `008:mww3_test_05:ST1_PR3_UQ_OMP` had `0/27` differing files and 1,194,185 SIN1 spectra.
  - `009:ww3_ts3:ST1_PR3_UNO_OMP` had `0/20` differing files and 221,002 SIN1 spectra.
  - `010:mww3_test_05:ST1_PR3_UNO_OMP` had `0/27` differing files and 1,185,550 SIN1 spectra.

- (v) The final summaries reported strict comparisons, four host threads in both
  model lanes, and positive SIN1 counters in each case. Every significant
  wave-height comparison had zero absolute difference.

## What it changes

All ten non-MPI ST1 OpenMP entries at the pin now have a passing strict CUDA
replay with four host threads when combined with the earlier results for
001 through 003. This evidence applies to the tested switches and backend.
The MPI and serial selections remain outside this replay's scope ⚠.
