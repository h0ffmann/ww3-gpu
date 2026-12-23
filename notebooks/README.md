# How long does a wave forecast take?

[![PyPI 1.0.0rc1](https://img.shields.io/badge/PyPI-1.0.0rc1-3775A9)](https://pypi.org/project/ww3-gpu/1.0.0rc1/)
[![Merged by h0ffmann](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fh0ffmann%2Fww3-gpu%2Fbadges%2Fmerged.json)](https://github.com/h0ffmann/ww3-gpu/pulls?q=is%3Apr+is%3Amerged)

**Start with the [saved comparison](runtime-comparison.ipynb).** You can read the plots on GitHub.
You do not need Python, a graphics card or a model installation.

## Read your first result

Imagine a buoy that records wave conditions every hour. A model estimates those conditions at many places on a map.
The **forecast length** tells you how far ahead the model looks. **Wall time** tells you how long you wait for the answer.

1. Find the one-day plot. Choose a bar and read its time in seconds.
2. Each mark shows a run. Sort the [recorded times](profiling/metocean714-24h.tsv) for the first GPU row.
   The times are 2.81, 2.86 and 2.91 seconds (v). The middle time, **2.86 seconds**, is the median.
3. Look at `HS_mismatches`. A zero means the programs agreed on the significant wave heights they compared.
   A buoy comparison would answer a different question. Did the forecast match the sea?

The one-day and seven-day studies use the same 120 × 80 grid and Global Forecast System (GFS) winds.
The 30-day study uses past winds on a smaller 11 × 11 grid.
Do not use that study to estimate how much extra time a longer forecast takes.

## Choose a study

| Your question | Open |
|---|---|
| How do batch limits affect CPU and GPU runtime? | [Matched CPU runs and global GPU replay](batch-performance.ipynb) |
| How long did one simulated day take? | [One day](24h-quarter-degree-benchmark.ipynb) |
| How long did one seven-day forecast take? | [Seven days](7d-quarter-degree-benchmark.ipynb) |
| How does the model behave with past winds? | [Historical 30-day periods](30d-hindcast.ipynb) |
| Can I use my own study area? | [Custom grid](custom-grid-forecast.ipynb) |

## Did the forecasts agree?

Look for **Verify Kokkos and Fortran output bytes**. The cell compares files
from two ways of running the same model. “Identical” means every byte matched.
“Different” means at least one byte changed. A file can differ because of its
metadata, so check the wave fields before interpreting a difference.
“Unavailable” means a file was missing or empty.

## Choose your hardware

For a first exercise, run the [batch comparison](batch-performance.ipynb) with saved data.
Its code reads tables. It does not start a forecast.

- **Laptop, Mac, Windows or no NVIDIA GPU.** Read the plots or replay archived data with the [setup guide](setup/README.md).
- **Linux CPU.** Use the [24-hour CPU check](setup/README.md#try-a-small-cpu-run) before a live benchmark.
- **Another NVIDIA GPU.** Check [the CUDA build target](setup/README.md#check-an-nvidia-gpu) before you enable CUDA.

## Run or reproduce a study

[Setup and commands](setup/README.md) · [Hardware safety](setup/SAFETY.md) ·
[Saved runs](executed/) · [Historical winds and results](hindcast/) ·
[Measurement methods](profiling/FORECASTS.md) · [Shared code](src/ww3_benchmark_notebooks/)

Set `WW3_PARITY_RUNS` to a folder containing paired `fortran/` and `kokkos/`
runs before opening Jupyter to check your own files.
