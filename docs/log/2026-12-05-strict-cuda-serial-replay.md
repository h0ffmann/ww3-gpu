# Strict CUDA serial replay for ST4 and NL1

Date, author, issue: 2026-12-05, Codex, #350.

## Question

Does the CUDA source-term path reproduce the same-executable Fortran output across the serial ST4 and NL1 lab matrix after the W3SDS4 scratch and air-entrainment diagnostic fixes?

## What was done

(v) The owner supervised the run on an NVIDIA GeForce RTX 4090 with an Intel Core i9-14900. The saved summary records ww3-gpu `5083a44`, WW3 `cd057c92`, the CUDA backend, and `WW3GPU_STRICT=ON`. The lab switch overrides the selected entries' source-term switches. [Entry-by-entry results in #350](https://github.com/h0ffmann/ww3-gpu/issues/350#issuecomment-7444988908)

```bash
WW3GPU_PROFILE=generic WW3GPU_ROUTINES=SNL1 WW3GPU_KOKKOS=all \
  WW3GPU_SWITCH_WORDS='ST4;NL1' WW3GPU_LAB_SWITCH=ON \
  WW3GPU_OMP_THREADS=32 WW3GPU_OMP_NESTED=OFF \
  just ww3-gpu-matrix-cuda 1 serial
```

The runner writes `build/ww3-gpu-matrix-cuda-serial-kokkos-all-lab/summary.tsv` and per-entry logs under `logs/` in the same build directory. To reproduce the aggregate from that summary:

```bash
awk -F '\t' '$1 ~ /^[0-9]+$/ {
  entries++; split($7, files, "/"); different += files[1]; compared += files[2]
  if ($11 ~ /(^|,)SRCE:[1-9]/) exercised++
}
END {print "entries", entries, "SRCE exercised", exercised,
           "comparisons", compared, "differences", different}' \
  build/ww3-gpu-matrix-cuda-serial-kokkos-all-lab/summary.tsv
```

## Result

- (v) All 41 entries passed strict `test.comp`, with zero differences across 946 file comparisons. The CUDA W3SRCE counter was positive in 37 entries. Entries 001, 002, 013 and 014 recorded zero W3SRCE executions.
- (v) Entry 004 reported 0/23 differing files, and entry 008 reported 0/22. In entry 008, `cmp` confirmed that the raw grid and grid NetCDF files matched, including the `wcm` records. [Targeted replay and byte check in #350](https://github.com/h0ffmann/ww3-gpu/issues/350#issuecomment-7443898806)
- (v) CTest returned exit code 8 because `selection:count` lacked a pinned count for the explicit filter. The console log records all model entries and the summary step as passed. The count fix merged separately and its count check passed in isolation. [Count fix #398](https://github.com/h0ffmann/ww3-gpu/pull/398)

## What it changes

(v) This establishes same-executable Fortran parity for the tested serial lab matrix at `5083a44`, with W3SRCE execution evidence in the 37 entries identified above. Other switch configurations, OpenMP and MPI selections, and the current main tip's end-to-end CUDA replay remain pending ⚠.
