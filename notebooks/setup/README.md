# Run the notebooks locally

## Choose what to run

You can [read the saved plots](../runtime-comparison.ipynb) on GitHub from any computer.
The RTX 4090 labels identify the machine that produced those measurements.
Opening a plot on your computer does not measure your hardware.

| Your computer | First exercise | Live forecast |
|---|---|---|
| Windows, macOS or Linux on Arm | Read saved plots. Try the archive if the Python dependencies install. | Use a prepared Linux x86-64 host for the packaged model. |
| Linux x86-64 with a CPU only, AMD graphics or Intel graphics | Replay the archive. | Use the CPU. Keep `USE_CUDA = False`. |
| Linux x86-64 with an NVIDIA GPU | Replay the archive. Test the CPU first. | Check the GPU target and available memory before a CUDA test. |
| Shared cluster | Read the archive on a node that allows notebook work. | Request a compute node. Use only the CPUs and GPU the scheduler assigns. |

The [locked project](../pyproject.toml) installs the released model binding only on Linux x86-64 (v).
The [24-hour launcher](../src/ww3_benchmark_notebooks/forecast24.py) uses OpenMP for CPU runs and CUDA for NVIDIA runs.
It has no AMD or Intel GPU option. Other hardware configurations need local verification ⚠.

## Replay saved data

Install Git, `just` and `uv`. Open a terminal at the repository root.
Run the first command to prepare Python. The second starts JupyterLab.

~~~sh
just notebook-build
uv run --locked --project notebooks --python 3.12 jupyter lab
~~~

Open the [24-hour notebook](../24h-quarter-degree-benchmark.ipynb). Leave the first cell unchanged.
Run the cells in order. The [helper package](../src/ww3_benchmark_notebooks/) reads saved results.
The archive can replace earlier analysis exports. Save any figures you need before another replay.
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
uv run --isolated --no-project --python 3.12 --with ./build/python/dist/ww3_gpu-1.0.0rc1-*.whl python -c 'from ww3_gpu import WaveRunner; print(WaveRunner)'
~~~

See the [forecast examples](../../python/README.md#run-an-ocean-wave-forecast)
for model and toolchain requirements. The [runtime comparison notebook](../runtime-comparison.ipynb)
replays the saved timings without launching the model.

Run the archived analysis with Papermill through uv.

~~~sh
just notebook-24h
~~~

The runner saves the executed notebook at
`build/notebooks/24h-quarter-degree/executed-archive.ipynb`. To save it
elsewhere, pass a path as the first argument. The original notebook stays
available for editing.

Papermill saves the [archive replay](../executed/24h-quarter-degree-archive.ipynb) with its outputs.
The analysis writes PDFs, PNGs, times, captions and provenance to `build/notebooks/24h-quarter-degree/archived-spot/`.

## Try a small CPU run

A **smoke test** runs a small example to check the installation. It can download dependencies and compile code.
Use a separate checkout on a Linux x86-64 host with Git, Bash, Nix and the pinned toolchain.
Read the [operator checklist](SAFETY.md#v1-personal-verification-by-the-operator) before you start.
The notebook has no automatic thermal stop.

1. Run `nproc` and `taskset -pc $$` in the terminal that starts Jupyter.
   Check the job allocation too. A shared machine can show more CPUs than your job may use.
2. In the first cell of the 24-hour notebook, change the existing settings as shown below.
   This example uses one worker. Leave the other settings unchanged.

   ~~~python
   THREADS = 1
   BUILD_JOBS = 1
   RUN_SMOKE = True
   RUN_BENCHMARK = False
   USE_CUDA = False
   COMPARE_BASELINES = False
   ~~~

3. Restart the kernel and run the cells in order. Check the smoke log for success.
   The figures still show archived times. The small test does not time a full day.
4. After a successful test, set `RUN_SMOKE = False` and `RUN_BENCHMARK = True`.
   Keep `MEMBERS = 1`. Run the notebook again to time a day on your CPU.
5. Return both run flags to `False` before you share or reopen the notebook.

`THREADS` limits model workers. `BUILD_JOBS` limits simultaneous compilation jobs for the benchmark.
Keep both positive and keep `BUILD_JOBS` at or below `THREADS`.
For the smoke test, the worker count also controls compilation.
See [worker selection](../src/ww3_benchmark_notebooks/common.py) and [the launcher](../src/ww3_benchmark_notebooks/forecast24.py).

## Check an NVIDIA GPU

1. Run `nvidia-smi -L` on the compute node. Check the GPU model and your assignment.
   Run `nvidia-smi` to check memory use and other jobs. If the device is absent, stay on CPU.
2. Check the **build target**, the GPU architecture for which the program was compiled.
   Ask the system administrator which target your GPU needs if you are unsure.
   The [default CUDA preset](../../kokkos/CMakePresets.json) and pinned Kokkos package target Ada (`ADA89`, `sm_89`) (v).
   The device list alone cannot confirm compatibility.
3. For an H100, the repository provides `cuda-h100-release`. It requires Kokkos built for `HOPPER90` (`sm_90`).
   The notebook does not select this preset automatically. Changing `USE_CUDA` cannot rebuild Kokkos for another architecture.
   For a different target, use the CPU path until your administrator verifies the matching toolchain and launcher.
4. Keep the scheduler's `CUDA_VISIBLE_DEVICES` setting. On a private workstation, select your assigned device before you start Jupyter.
   For example, use `export CUDA_VISIBLE_DEVICES=0` only if device 0 is yours.
5. Repeat the small CPU test above with `USE_CUDA = True`. Monitor the device in a separate terminal.
   [Follow the stop conditions](SAFETY.md#v1-personal-verification-by-the-operator).
   Stop if memory runs out, the build rejects the target or the driver reports an error.
   Return to the CPU settings before you retry. A small test cannot establish that the full grid fits.
6. After a successful GPU test, switch from smoke to benchmark as above. Keep `USE_CUDA = True`.
   Record the GPU, driver, CPU allocation, grid and model version with the times.
   Compare repeated runs on the same problem. The RTX 4090 times do not predict your result.

## Run from a terminal instead

After the corresponding smoke test, choose **one** command. These commands launch live benchmarks.
The example assumes two available CPU workers. Change the first argument to fit your allocation.

~~~sh
just notebook-24h-cpu 2
~~~

For a compatible NVIDIA GPU, use the following command instead.

~~~sh
just notebook-24h-cuda 2
~~~

Each command writes a separate notebook under `build/notebooks/24h-quarter-degree/`.
Use a second argument to select another output path.

## Seven-day forecast benchmark

**CPU only?** Leave `RUN_BENCHMARK = False` and read the archive.
The [live seven-day comparison](../src/ww3_benchmark_notebooks/forecast7.py) requires CUDA and at least ten repeats (v).
A single CPU or GPU run cannot supply its input.

For a fresh comparison, first complete the 24-hour benchmark with `MEMBERS = 1`,
`COMPARE_BASELINES = True` and `USE_CUDA = True`. Check that all four results are present.
Set `SELECTION_RUN` to that output folder in the seven-day notebook.

[Open the seven-day notebook](../7d-quarter-degree-benchmark.ipynb) for the
faster Fortran build from the completed 24-hour comparison and Kokkos CUDA.
It times those two runtimes for ten repeats each on the matched seven-day
simulated horizon. The notebook shows every repeat and the arithmetic mean.

After the [hardware safety review](SAFETY.md) and a smoke check, run from the
repository root in the activated notebook environment. Choose the CPU IDs
for the allocated cores and the physical ID for the visible GPU. The bundled
sampler assumes CPU package 0 and GPU 0 on the benchmark workstation.
The commands below are specific to that machine. Do not copy its CPU IDs or override a scheduler assignment.
If the sampler cannot monitor your assigned hardware, use the archive until you have a suitable monitor.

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

The [repository citation guide](../../README.md#how-to-cite) has the software BibTeX and the [benchmark preprint](https://aixiv.online/abs/2611.01104) by Matheus Hoffmann, Pedro Veras Guimarães and Pedro Cruz.

## Check notebook code

Run strict mypy on the source cells without launching a forecast.

~~~sh
uv run --locked --project notebooks --python 3.12 python -m mypy --strict notebooks/src
uv run --locked --project notebooks --python 3.12 python -m nbqa mypy --strict notebooks/*.ipynb
~~~

GitHub runs this check when a source notebook changes. The check reads
the code cells and leaves the executed archives as records.
