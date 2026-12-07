# Six-hour quarter-degree runtime comparison

2026-12-06. The measured checkout was ww3-gpu `4ba0344`.
The benchmark ran on an Intel Core i9-14900 and an NVIDIA GeForce RTX 4090
(v, the CPU and CUDA `perf.tsv` files). The case uses a 61 × 5 grid at
0.25°, synthetic 250 m bathymetry and uniform wind. The input generator
sets a six-hour forecast with hourly field output.

```bash
just benchmark-quarter-degree --noaa-ref dea641c427588e5abae00c2fc16de283bf0cf67d --jobs 6
```

The command stores inputs, source revisions, runs and `summary.tsv` under
`build/quarter-degree-*`. The NOAA and MetOcean builds use the serial
`switch_lab_shrd` switch. The Kokkos builds use the same WW3 switch with
KOKKOS and the resident preset, with four OpenMP host threads. The timing
interval is the `ww3_shel` process, including model initialization. The
driver prepares the grid and converts outputs to NetCDF outside that interval.

## Results

(v) The medians below come from three runs per build in `summary.tsv`. The
MetOcean row uses the repetitions paired with OpenMP. The CUDA run also
repeats MetOcean as its reference. Each ratio divides the median in its
row by the CUDA median.

| Build | WW3 revision | Runs (s) | Median (s) | Time relative to CUDA |
|---|---|---|---:|---:|
| NOAA Fortran `develop` | `dea641c` | 15.625, 7.706, 9.665 | 9.665 | 18.95× |
| MetOcean Fortran `7.14.mos-92e2cf6` | `92e2cf6` | 8.810, 10.570, 19.340 | 10.570 | 20.73× |
| Kokkos OpenMP resident | `cd057c92` | 4.950, 2.500, 4.110 | 4.110 | 8.06× |
| Kokkos CUDA resident | `cd057c92` | 0.580, 0.470, 0.510 | 0.510 | 1.00× |

(v) For each Kokkos build, `cmp` verified that `out_grd.ww3` and
`ww3.field.nc` matched the same-executable Fortran and matched across all
three Kokkos runs. The one-minute load average went from 16.49 to 11.87
across the benchmark (v, `summary.tsv`). These times describe the small
case on a shared workstation. Strict matrix regtest pending ⚠ at the
timing revision.

Generate the README bar charts from the [captured summary](../data/ww3_quarter_degree_6h_20261206.tsv):

```bash
python3 scripts/full_model_timing_plot.py --quarter-degree
```

## Cross-build output comparison

(v) All six build pairs had zero differences and zero dropped values in
their common numeric fields for the first repeat. The Kokkos OpenMP and
CUDA NetCDF files were byte-identical. The native `out_grd.ww3` files
also matched between NOAA and each Kokkos backend. The three comparisons
involving MetOcean had different file bytes and identical common numeric
fields.

Compare the four outputs from the command above with the comparator
built by the benchmark:

```bash
python3 scripts/quarter_degree_compare.py "$run_dir" \
  kokkos/build/openmp-release/tools/nccmp-tol/nccmp-tol
```

Set `run_dir` to the benchmark output directory.
