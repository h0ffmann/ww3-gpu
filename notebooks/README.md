# WAVEWATCH III benchmark notebooks

Start with the [runtime comparison](runtime-comparison.ipynb) for timing figures
and rental projections. It uses saved measurements and does not start a model run.

| Notebook | Use it for |
|---|---|
| [24-hour forecast](24h-quarter-degree-benchmark.ipynb) | Quarter-degree forecast timing and output checks |
| [Seven-day forecast](7d-quarter-degree-benchmark.ipynb) | Repeated forecasts, resource use, and pricing |
| [30-day hindcast](30d-hindcast.ipynb) | South Atlantic historical wind cases |
| [Custom-grid forecast](custom-grid-forecast.ipynb) | Run your own grid or Gmsh mesh |

Shared code lives in [the notebook package](src/ww3_benchmark_notebooks/) and
[plot and report helpers](profiling/). Past runs are under [executed](executed/)
and [hindcast](hindcast/). The former speedups notebook links to the runtime
comparison so older references still work.

To compare saved files byte for byte, set `WW3_PARITY_RUNS` to the directory
with paired `fortran/` and `kokkos/` runs and run the verification cell.
Read the [hardware safety instructions](SAFETY.md) before enabling a live run.

From the repository root, build the notebook helper package and start Jupyter
in its locked uv environment.

~~~sh
just notebook-build
uv run --locked --project notebooks --python 3.12 jupyter lab
~~~

Open the 24-hour notebook and edit its first cell. The subsequent cells
call functions from the typed [notebook helper package](src/ww3_benchmark_notebooks/).
The environment installs the released WW3-GPU binding on Linux x86-64.

The helper wheel and source archive go to `build/notebooks/dist/`.
The build checks the lockfile, then builds and installs the package in the
notebook environment. To work directly with uv, run these commands from
the repository root.

~~~sh
uv lock --check --project notebooks --python 3.12
uv build notebooks --out-dir build/notebooks/dist
uv run --locked --project notebooks --python 3.12 python -c 'from ww3_gpu import BenchmarkRuntime; print(list(BenchmarkRuntime))'
~~~

The notebook environment uses the released Linux x86-64 binding. To build
the local Rust extension with Cargo and inspect that wheel in an isolated
environment, run the following commands on Linux x86-64.

~~~sh
uv build --wheel python --out-dir build/python/dist
uv run --isolated --no-project --python 3.12 --with ./build/python/dist/ww3_gpu-0.3.1-*.whl python -c 'from ww3_gpu import WaveRunner; print(WaveRunner)'
~~~

See the [forecast examples](../python/README.md#run-an-ocean-wave-forecast)
for model and toolchain requirements. The [runtime comparison notebook](runtime-comparison.ipynb)
replays the saved timings without launching the model.

Run the archived analysis with Papermill through uv.

~~~sh
just notebook-24h
~~~

The runner saves the executed notebook at
`build/notebooks/24h-quarter-degree/executed-archive.ipynb`. To save it
elsewhere, pass a path as the first argument. The original notebook stays
available for editing.

The live commands require the Python binding and a prepared Linux host.
Read the [safety review](SAFETY.md) and complete the smoke check before
starting either benchmark. The first argument controls the CPU worker count.

~~~sh
just notebook-24h-cpu 2
just notebook-24h-cuda 2
~~~

Each live command selects one resident runtime and writes a separate
executed notebook under `build/notebooks/24h-quarter-degree/`. CUDA
requires a visible NVIDIA device. Pass a second argument to choose a
different output path for a live run.

Papermill preserves the notebook's output cells. The archived analysis
also writes vector PDFs, PNG previews, a timing table, captions, and
provenance under `build/notebooks/24h-quarter-degree/archived-spot/`.

[View the executed archive notebook](executed/24h-quarter-degree-archive.ipynb)
with its timing table and plots. The saved cells use the archived data.

## Seven-day forecast benchmark

[Open the seven-day notebook](7d-quarter-degree-benchmark.ipynb) for the
faster Fortran build from the completed 24-hour comparison and Kokkos CUDA.
It times those two runtimes for ten repeats each on the matched seven-day
simulated horizon. The notebook shows every repeat and the arithmetic mean.

After the [hardware safety review](SAFETY.md) and a smoke check, run from the
repository root in the activated notebook environment. Choose the CPU IDs
for the allocated cores and the physical ID for the visible GPU. The bundled
sampler was written for CPU package 0 and GPU 0 on the benchmark workstation.

~~~sh
export CUDA_VISIBLE_DEVICES=0
out=build/notebooks/seven-day-quarter-degree/supervised
selection='build/quarter-degree-replace-with-completed-24h-run'
uv run --locked --project notebooks --python 3.12 python \
  notebooks/executed/local-24h-20261216/sample-host.py "$out" \
  taskset -c 16-19 uv run --locked --project notebooks --python 3.12 \
  papermill notebooks/7d-quarter-degree-benchmark.ipynb \
  "$out/executed-seven-day.ipynb" -k python3 --log-output \
  -p RUN_BENCHMARK True -p THREADS 4 -p REPEATS 10 \
  -p SELECTION_RUN "$selection" -p TELEMETRY_CSV "$out/telemetry.csv"
~~~

Keep the completed sampler CSV with the executed notebook. To refresh plots
from the complete trace, rerun with `RUN_BENCHMARK=False` and set
`EXISTING_RUN` to the driver's printed output directory. Set the calendar month to project four
forecast cycles per day over that month and its calendar year. The notebook includes three RTX 4090 rental
quotes and accepts a Fortran host rate or local electricity inputs.

## Nix and uv on Ubuntu

Nix supplies the native WAVEWATCH III toolchain from the pinned
`picasso` submodule. uv supplies the locked Python environment and
builds the notebook helper package. From a checkout with initialized
submodules and uv on the path:

~~~sh
nix develop ./picasso/labs/pratico#ww3 --command \
  uv run --locked --project notebooks --python 3.12 jupyter lab
nix develop ./picasso/labs/pratico#ww3 --command \
  uv run --locked --project notebooks --python 3.12 papermill \
  notebooks/24h-quarter-degree-benchmark.ipynb build/24h-analysis.ipynb --kernel python3
~~~

The CUDA launcher enters the pinned CUDA shell when needed. The NVIDIA
kernel driver and the Intel frequency driver come from Ubuntu. Record
them along with the CPU governor, selected NVIDIA device, configured
clock limits and the driver recommended for the installed Ubuntu release.

~~~sh
uname -r
ubuntu-drivers devices
nvidia-smi --query-gpu=name,driver_version,power.limit,clocks.max.graphics,clocks.max.memory --format=csv
cat /sys/devices/system/cpu/cpu0/cpufreq/{scaling_driver,scaling_governor,energy_performance_preference}
~~~

Compare a driver update or clock change as a separate experiment on the
same grid, forcing, worker count and revisions. The forecast timing
compares the model executable, and a change in driver or clock settings
can change the measurement environment. [Ubuntu NVIDIA driver guide](https://documentation.ubuntu.com/server/how-to/graphics/install-nvidia-drivers/).

The short CUDA trace uses one persistent NVML connection and samples
active `ww3_shel` CUDA processes at 200 ms. It stores per-process VRAM
and host RSS, whole-device VRAM and temperature, and observed GPU clocks
and power. The host trace still supplies the longer CPU and build
history. Cite observed peaks with their sample counts. [NVIDIA NVML device queries](https://docs.nvidia.com/deploy/nvml-api/latest/api/group__nvmlDeviceQueries.html).

## Cite the benchmark method

The [repository citation guide](../README.md#how-to-cite) has the software BibTeX and the [benchmark preprint](https://aixiv.online/abs/2611.01104) by Matheus Hoffmann, Pedro Veras Guimarães and Pedro Cruz.

## Check notebook code

Run strict mypy on the source cells without launching a forecast.

~~~sh
uv run --locked --project notebooks --python 3.12 python -m mypy --strict notebooks/src
uv run --locked --project notebooks --python 3.12 python -m nbqa mypy --strict notebooks/*.ipynb
~~~

GitHub runs this check when a source notebook changes. The check reads
the code cells and leaves the executed archives as records.
