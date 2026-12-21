# How long does a wave forecast take?

Open the [forecast comparison](runtime-comparison.ipynb) to see the saved plots.
You can read them on GitHub without installing anything.

**How to read a plot.** Choose a forecast length. Each dot or tick shows how
long one run took. The bar shows the middle time after sorting the runs.
A shorter bar means the computer finished sooner. For example, a seven-day
forecast describes a week of ocean conditions, even if the calculation takes
only seconds.

| Your question | Open |
|---|---|
| How fast can I forecast tomorrow’s waves? | [One day](24h-quarter-degree-benchmark.ipynb) |
| What does a week of forecasts cost? | [Seven days](7d-quarter-degree-benchmark.ipynb) |
| How does the model behave with past winds? | [Historical 30-day periods](30d-hindcast.ipynb) |
| Can I use my own study area? | [Custom grid](custom-grid-forecast.ipynb) |

## Did the forecasts agree?

Look for **Verify Kokkos and Fortran output bytes**. The cell compares files
from two ways of running the same model. “Identical” means every byte matched.
“Different” means at least one byte changed. A file can differ because of its
metadata, so check the wave fields before interpreting a difference.
“Unavailable” means a file was missing or empty.

## Run or reproduce a study

[Setup and commands](setup/README.md) · [Hardware safety](setup/SAFETY.md) ·
[Saved runs](executed/) · [Historical winds and results](hindcast/) ·
[Measurement methods](profiling/FORECASTS.md) · [Shared code](src/ww3_benchmark_notebooks/)

Set `WW3_PARITY_RUNS` to a folder containing paired `fortran/` and `kokkos/`
runs before opening Jupyter to check your own files.
