# First 24-hour member on OpenMP and resident CUDA

December 6, 2026. The benchmark used ww3-gpu `bac8359` on a shared
Intel Core i9-14900 workstation with an NVIDIA GeForce RTX 4090. The
241 × 41 grid uses 0.25° spacing and has 9,321 sea points (v, `ww3_grid`).
This member uses 8 m/s uniform wind and 25 hourly output times through
the end of its 24-hour forecast.

```bash
just benchmark-quarter-degree-heavy \
  --noaa-ref dea641c427588e5abae00c2fc16de283bf0cf67d --jobs 12
```

The NOAA measurement is the first member in `members.tsv`. NOAA uses
32 OpenMP threads and `switch_lab_ompg`. The CUDA spot run used the same
member inputs and the resident executable built with
`switch_lab_shrd`, the same 32 host threads and one RTX 4090. In the
pinned CUDA shell, each of its three repeats timed this invocation in
a fresh member directory after `ww3_grid`:

```bash
env OMP_NUM_THREADS=32 OMP_DYNAMIC=FALSE OMP_PROC_BIND=false \
  WW_KOKKOS_ALL=0 WW_KOKKOS_PRESET=resident WW_KOKKOS_VA_POISON=1 \
  /usr/bin/time -f '%e' /path/to/ww3_shel
```

The engine timed only `ww3_shel`. Other GPU jobs shared the workstation.
(v) Resident CUDA took **6.020 s** at the median of three runs. NOAA
Fortran took **75.020 s** at the median, **12.46×** as long.
[Raw times and revisions](../data/ww3_quarter_degree_24h_spot_20261206.tsv).

(v) All three CUDA repeats produced byte-identical `out_grd.ww3` and
`ww3.field.nc`. Both CUDA files also matched Kokkos OpenMP byte for byte.
The NOAA native gridded file matched both Kokkos runs byte for byte.
The NOAA and Kokkos NetCDF files had identical common numeric fields,
with zero missing values in either direction according to `nccmp-tol`.
Their headers recorded different build switches. The OpenMP result
matched the Fortran path of its own executable in both files.

(v) The first MetOcean run, using 32 MPI ranks, also matched every
common numeric field of the NOAA file. The comparison used the first
MetOcean NetCDF snapshot saved as `ww3-ref.nc` and checked in both
directions. Each of the four builds agrees exactly on the common
numeric fields of this first 24-hour member.

The OpenMP leg of the benchmark command above also completed three
timed runs of MetOcean and Kokkos OpenMP for this member (v,
`members.tsv` and the OpenMP run's `perf.tsv`).

| Build | Runs (s) | Median (s) |
|---|---|---:|
| NOAA Fortran, 32 OpenMP threads | 74.789, 76.356, 75.020 | 75.020 |
| MetOcean Fortran 7.14, 32 MPI ranks | 132.210, 141.070, 136.990 | 136.990 |
| Kokkos OpenMP resident, 32 host threads | 42.630, 41.990, 43.280 | 42.630 |
| Kokkos CUDA resident, one RTX 4090 | 6.020, 6.240, 5.980 | 6.020 |

The full five-member timing comparison and same-executable CUDA
parity are pending ⚠. Strict matrix regtest pending ⚠.

Build the README images from the captured timings:

```bash
python3 scripts/full_model_timing_plot.py --heavy-quarter-degree-spot
```
