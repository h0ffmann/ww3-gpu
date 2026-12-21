# Workstation forecast measurements

(v) Intel Core i9-14900, 32 logical CPUs, one RTX 4090. Compare elapsed
`ww3_shel` time within the same grid and horizon. The [chart code](forecast_matrix.py)
requires three repeats at 24 h, ten at 7 d and one complete pass over
100 historical windows at 30 d. It reports partial counts until then.
The 24 h and 7 d grid is 241 × 41 at 0.25° with steady 10 m/s wind.

| Runtime | What the row measures |
|---|---|
| Kokkos OpenMP | 32 host threads on the WW3 fork at `cd057c92` |
| Kokkos Hybrid | Fortran host driver, 32 host vCPUs and resident spectrum on one RTX 4090 |
| 100% GPU | [12 h full case](../../docs/WW3_FULL_MODEL_TIMING_202612.md) measured at 1.94 s. The separate [GFS runs](gfs-timing.tsv) cover 12, 24 and 168 hours on a 120 × 80 grid. The [native launch experiment](../../CUDA.md#native-forecast-replay) still calls Fortran and moves other arrays. |
| MetOcean 7.14 | [OpenMP fix and timings](metocean-openmp.md) at `7b9081da` |
| NOAA | 32 OpenMP threads at `c0eacbc48ec9076bd5353be0520eacc580712446`, the default `develop` head checked 2026-12-17 |

## Inputs and timing

The [24 h archive](../executed/local-24h-32vcpu/summary.tsv) and
[7 d archive](../executed/local-seven-day/summary.tsv) supply earlier
measurements. The current reports select the separate [MetOcean OpenMP series](metocean-openmp.tsv).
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
