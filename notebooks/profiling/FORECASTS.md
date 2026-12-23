# Workstation forecast measurements

The [32-thread CPU comparison](cpu-batches.tsv) measures 2.35× against
MetOcean 7.14 OpenMP on the 12-hour GFS case. The original and enlarged workspace
caps both give one launch per operation. [Setup and method](../../docs/WW3_FULL_MODEL_TIMING_202612.md#cpu-batch-comparison).
The [RTX 4090 batch sweep](marola-rtx4090.tsv) uses a different global grid.

(v) The [24-hour](metocean714-24h.tsv) and [seven-day](metocean714.tsv)
charts compare Kokkos OpenMP, Kokkos Hybrid and 100% GPU. Each uses the
120 × 80 grid, 9,204 sea points, identical GFS inputs within each horizon
and MetOcean 7.14 physics. The i9-14900 host has 32 logical CPUs. The GPU
runs used one RTX 4090. Each bar shows a median of three runs. The marks
show all three samples. WW3 regtest pending ⚠.

For [24 hours](../../docs/data/metocean714-24h.tar.xz), follow the
[GFS replay](../../docs/WW3_FULL_MODEL_TIMING_202612.md#metocean-714-physics-on-the-three-accelerated-runtimes)
with the first nine three-hourly records of the seven-day wind file.
Set the stop and last field time to 16 January 2025 at 00 UTC and request
25 hourly frames. Run MetOcean OpenMP first, then run the following commands.

```bash
python3 notebooks/profiling/metocean_forecast.py build/paired24
uv run --locked --project notebooks --python 3.12 python notebooks/profiling/forecast_matrix.py
```

The [archive](../../docs/data/metocean714-24h.tar.xz) contains the reference,
wind, mask, depth, solver logs and all nine outputs. Compare the raw grids
and NetCDF files after extraction from the repository root.

```bash
tar -xJf docs/data/metocean714-24h.tar.xz -C build
for run in build/24/{cuda,hybrid,omp}/{1,2,3}; do
  for file in out_grd.ww3 ww3.field.nc wind.ww3 depth.inp mask.inp; do
    cmp "build/24/mos/$file" "$run/$file" || exit 1
  done
done
```

## Earlier 241 × 41 synthetic runs

The [24 h archive](../executed/local-24h-32vcpu/summary.tsv) and
[7 d archive](../executed/local-seven-day/summary.tsv) supply earlier
measurements. The archived reports select the separate [MetOcean OpenMP series](metocean-openmp.tsv).
The [new seven-day CPU rows](week-cpu.tsv) use the same synthetic case
and compare every complete native grid byte for byte against the archived
NOAA grid. MetOcean has its own reference. No cross-fork parity is inferred.
WW3 regtest pending ⚠.

Two incomplete CPU attempts hit the 90 °C guard and were excluded. For the
new seven-day CPU rows and 30-day MetOcean runs, the process-local Linux
utilization clamp is 550 on a scale of 1024. The supervisor pauses the
model for 40 ms every approximately 100 ms of execution and waits longer
above 75 °C. The stop remains 90 °C CPU and 78 °C GPU. The elapsed time
includes these pauses. Do not divide the paced CPU results by older GPU
times to claim hardware speedup. Other archived rows used different controls.

Set NOAA and KOKKOS to the 32-thread binary directories with the revisions
above. Set WEEK to the seven-day benchmark root with its original case and
reference grid. Use a fresh output path. For the separate [30-day case](../hindcast/README.md)
use its own runner.

```bash
uclampset -M 550 python3 notebooks/profiling/week_cpu.py "$NOAA" "$KOKKOS" \
  "$WEEK/quarter-degree-168h" "$WEEK/gpu/ww3-noaa-quarter-degree-168h/out_grd.ww3" \
  build/week-cpu > build/week-cpu.tsv
uv run --locked --project notebooks --python 3.12 python notebooks/profiling/forecast_matrix.py
```

## Monthly GPU rental

Four seven-day forecasts per day mean 124 launches in a 31-day month.
Use the median of three standalone RTX 4090 solver runs and round each
launch up to the provider billing increment. Exclude host charges, input
processing, export, storage and transfer. Withhold the estimate while
[output parity](gfs-parity.tsv) differs from MetOcean 7.14. The archived
host-inclusive reservation is a different scenario.
