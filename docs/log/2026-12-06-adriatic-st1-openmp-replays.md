# Strict OpenMP replays of the Adriatic and ST1 cases

2026-12-06. The replays used ww3-gpu `bd3d879`, WW3 `cd057c92` and the
OpenMP backend on the Intel Core i9-14900. The checkout used the picasso
toolchain at `5da5237` from an existing local tree. Nix reported that tree
as dirty. The toolchain banner identified GNU Fortran 16.2.0.
Each pair used the Fortran and Kokkos paths of one executable.

## Commands

Run from the pinned checkout with its submodules available.

```bash
WW3GPU_ROUTINES=SNL1,SDS4,SIN4,SPR4 WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix 1 serial -R '^(selection:count$|007:ww3_tp2\.15:default$)'

WW3GPU_KOKKOS=FLX1,SPR1,SIN1,SDS1 WW3GPU_SWITCH_WORDS=ST1 \
  WW3GPU_OMP_THREADS=4 just ww3-gpu-matrix 1 omp \
  -R 'mww3_test_05:ST1_PR3_UNO_OMP$'
```

The first command selects the 5 km Adriatic configuration.
The second selects the non-MPI ST1 mosaic and keeps its original switches.
Each build directory's `summary.tsv` gives the verdict and execution counts.

## Results

| Entry | Host threads | Differing files | NetCDF comparison | Positive execution counters |
|---|---|---|---|---|
| `007:ww3_tp2.15:default` (5 km) | 1 | (v) 0/23 | PASS, `dir,dp,fp,hs` | `SNL1:2171782,SDS4:2171782,SIN4:4475084,SPR4:2440302` |
| `010:mww3_test_05:ST1_PR3_UNO_OMP` | 4 | (v) 0/27 | PASS, `hs` | `FLX1:300876,SPR1:1486426,SIN1:1185550,SDS1:1185550` |
