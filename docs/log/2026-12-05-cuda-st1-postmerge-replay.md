# Strict CUDA replay of the remaining ST1 failures

2026-12-05. Issues [#350](https://github.com/h0ffmann/ww3-gpu/issues/350) and
[#400](https://github.com/h0ffmann/ww3-gpu/issues/400). Follow-up to
[PR #410](https://github.com/h0ffmann/ww3-gpu/pull/410).

## Question

Does the merged wind-direction fix also restore strict CUDA parity in
`mww3_test_05:ST1_PR1_OMP` and `ww3_ts3:ST1_PR2_UQ_OMP`?

## What was done

(v) The checkout was merged main `2e3e8be`, with WW3 at `cd057c92` and picasso
at `5da5237`, on an Intel Core i9-14900 and NVIDIA RTX 4090. The WW3 checkout was
clean. The summary marks the parent checkout dirty because this log was being
drafted during the replay. The code, switches, harness, and pins matched the
merge commit. The two entries use their original matrix switches. The pair for each
entry selects Fortran or `WW_KOKKOS_ALL=1` at run time in the same executable,
with four OpenMP host threads and nesting disabled.

Run from a clean checkout with the pinned submodules. Accept the CUDA prompt.

```bash
OMP_PROC_BIND=false WW3GPU_PROFILE=generic WW3GPU_KOKKOS=all \
  WW3GPU_OMP_THREADS=4 WW3GPU_OMP_NESTED=OFF WW3GPU_LAB_SWITCH=OFF \
  just ww3-gpu-matrix-cuda 1 omp \
  -R '^(002:mww3_test_05:ST1_PR1_OMP|003:ww3_ts3:ST1_PR2_UQ_OMP)$'
```

The replay used the equivalent CMake configuration with `WW3GPU_STRICT=ON`
explicitly. The standard recipe defaults to strict comparison in a fresh
build directory. For a reused build, confirm the summary header shows
`WW3GPU_STRICT=ON`. The count of differing files and the execution counters
come from each row of `summary.tsv`.

## Result

- (v) `002:mww3_test_05:ST1_PR1_OMP` reported `test.comp=0/27` and
  `nccmp-tol=PASS`. Significant wave height had zero absolute difference on
  all three grids. The `SIN1` counter recorded 1,163,934 spectra. CTest recorded
  654.11 s for the entry.

- (v) `003:ww3_ts3:ST1_PR2_UQ_OMP` reported `test.comp=0/20` and
  `nccmp-tol=PASS`. Significant wave height had zero absolute difference.
  The `SIN1` counter recorded 225,219 spectra. CTest recorded 316.02 s for
  the entry.
- (v) Both Fortran and Kokkos model logs reported four host threads.
  CTest passed all five checks, including `record:summary`, in 1,064.20 s
  of wall time, including setup.

The [wind-direction isolation log](2026-12-05-cuda-w3sin1-parity.md) records
the preceding fix and the separate strict test of `ww3_ts3:ST1_PR1_OMP`.

## What it changes

The merged fix passes both named cases with strict byte comparison.
The remaining ST1 matrix is outside this replay's scope ⚠.
