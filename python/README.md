# WW3-GPU for Python

## Heavy global comparison for 1.0.1

Native global 0.25°, 562,519 sea points, full 50 × 36 spectrum, one simulated
hour and three trials per runtime. MetOcean 7.14 used 32 OpenMP threads.
Optimized Hybrid used one RTX 4090, 8,192 / 1,024 MiB caps and XYP3 row partitioning.
**All six native wave-height outputs matched byte for byte.**

| Runtime | Total wall median | Compute median, cooling excluded |
|---|---:|---:|
| MetOcean 7.14 · 32 threads | 1850.325 s | 1845.114 s |
| Kokkos Hybrid · RTX 4090 | 98.772 s | 98.772 s |

**Compute-only speedup is 18.68×**. Compute time is process wall time minus
recorded cooling pauses. CPU peak samples were 95, 94 and 94 °C. The controller
paused at 90 °C, resumed after cooling to 75 °C and stopped at 98 °C.
Startup and output remain included. This result covers significant wave height
on one forcing cycle. Full WW3 regression validation remains pending.

![Heavy compute comparison](../docs/media/global-heavy.png)
![Total wall time](../docs/media/global-heavy-times.png)
![Compute time excluding cooling](../docs/media/global-heavy-compute.png)

[Raw measurements](../notebooks/profiling/global-heavy.tsv) · [Release backlog](../docs/RELEASE_1_0_1_BACKLOG.md)


Run WAVEWATCH III cases from CPython through the repository's Bash runner.
The Rust extension uses PyO3 and Maturin. It starts the same prebuilt
programs and comparisons as the command-line runner.

## Choose a runtime

(v) Pass `Kokkos.OpenMP` for CPU threads or `Kokkos.Hybrid` for a Fortran
driver with GPU kernels. The `Kokkos.GPU` selector launches the standalone
CUDA program for the prepared 12-hour `full` case or the 12, 24 and 168-hour
South Atlantic GFS cases. Put the prepared `wind.ww3` beside `mod_def.ww3`
and `ww3_shel.nml` for GFS. Use a separate output directory. Build `ww3_cuda` first or provide
`prebuilt/bin/ww3_cuda`. The program writes the raw grid. NetCDF export
is a separate step.

```python
from pathlib import Path
from ww3_gpu import CustomCase, Kokkos, WaveRunner

WaveRunner(Path.cwd(), source=True).run_ocean_wave_forecast(
    Kokkos.GPU,
    case=CustomCase(directory=Path("prepared/full").resolve()),
    output_dir=Path("results/cuda"),
)
```

## Install the Python binding

Install the published package from [PyPI](https://pypi.org/project/ww3-gpu/) with the following command.

```sh
python -m pip install ww3-gpu
```

To install from a checkout, use `python -m pip install ./python` from
the repository root. See the [benchmark notebook](https://github.com/h0ffmann/ww3-gpu/blob/main/notebooks/24h-quarter-degree-benchmark.ipynb).

Use CPython 3.10 or later. The package requires a separately provisioned
native runtime for prebuilt mode.

## Run an ocean wave forecast

`WaveRunner.from_release()` fetches the GitHub tag matching the installed
package version and checks out its pinned model and toolchain sources.
`WaveRunner.from_main()` fetches the current main commit. Both create a new
checkout inside the directory you pass. Keep the returned runner to reuse
the same checkout and build. Save `runner.source_commit` when you need to
identify the source used in a result.

```python
from pathlib import Path
from ww3_gpu import BuiltInCase, KokkosPreset, WaveRunner

runner = WaveRunner.from_release(Path("wave-work"))
print(runner.source_commit)
runner.run_ocean_wave_forecast(
    runner.detect_model_runtime(),
    case=BuiltInCase.SMOKE,
    kokkos=KokkosPreset.RESIDENT,
)
```

For a prebuilt runtime, construct `WaveRunner(Path("/opt/ww3-gpu"))` and
select the `ModelRuntime` that its binaries support. Use
`CustomCase(directory=Path("my-case"))` to run your own namelists. Its
optional `wind` and `temperature` fields take paths to forcing files.
Use `output_dir` to give concurrent forecasts separate output roots.
The forecast methods return `subprocess.CompletedProcess`.

### Choose a runtime

| Forecast runtime | Benchmark runtime | What runs |
|---|---|---|
| `ModelRuntime.NOAA_FORTRAN` | `BenchmarkRuntime.NOAA_FORTRAN` | The forecast uses the NOAA fork-base commit recorded in the checkout. The benchmark builds the NOAA upstream development branch and records the resolved revision. With the Python benchmark defaults, it uses Fortran with OpenMP. |
| `ModelRuntime.METOCEAN_FORTRAN` | `BenchmarkRuntime.METOCEAN_FORTRAN` | The forecast uses the pinned MetOcean WW3 Fortran submodule and its shared-memory switch by default. The benchmark uses the same source pin with the MPI switch and assigns one rank per requested worker. |
| `ModelRuntime.KOKKOS_OPENMP` | `BenchmarkRuntime.KOKKOS_OPENMP_RESIDENT` | The WW3 fork runs its Kokkos port on CPU threads. The benchmark selects the resident preset and checks against the fork-base NOAA build. |
| `ModelRuntime.KOKKOS_CUDA` | `BenchmarkRuntime.KOKKOS_CUDA_RESIDENT` | The WW3 fork runs its Kokkos port on an NVIDIA GPU. Select `KokkosPreset.RESIDENT` to keep the spectrum on the device between supported operations. The benchmark uses this preset and checks against the fork-base NOAA build. |

The source checkout needs Git, Bash, GNU userland and Nix for the pinned
toolchain. CUDA requires a compatible local NVIDIA driver, GPU and source
toolchain. Build and run on a supported Linux host. The 1.0.1 wheel targets Linux x86-64.

### Start with the hardware you have

`detect_model_runtime()` selects CUDA when `nvidia-smi -L` reports an
NVIDIA device on Linux and CUDA devices are enabled. It selects OpenMP
otherwise. This checks device visibility. It does not verify the compiled
GPU architecture or measure which backend runs a given case faster. A
prebuilt runtime caller should select the backend supplied by its bundle.

Start with the resident preset on a compatible GPU and measure on your own
grid. For a CPU benchmark, the default worker count comes from the
process's Linux CPU affinity. Set `threads=` to tune OpenMP threads and
MetOcean MPI ranks. If ranks or threads compete for resources, compare
worker counts with the same case and report the measured medians. The
first invocation may build executables. Later calls reuse that checkout's
build.

### Size GPU batches

For `ModelRuntime.KOKKOS_CUDA` with `KokkosPreset.RESIDENT`, set the batch
limits before starting the solver. The Python runner passes the process
environment to the WW3 shell script. Each launch reads the settings once.
The standalone CUDA executable uses its own launch configuration.

| Environment variable | CUDA default | Controls |
|---|---:|---|
| `WW_KOKKOS_PROP3_BATCH_MIB` | 1024 | Propagation work buffers |
| `WW_KOKKOS_SRCE_BATCH_MIB` | 512 | Source-term work buffers |

Use positive integers in MiB. Each cap limits a group of work buffers.
The total allocation also includes the resident spectrum, maps, and other
model data. Adding the two limits underestimates the required VRAM.

1. Check `nvidia-smi --query-gpu=name,memory.free,temperature.gpu --format=csv`.
   Reserve headroom for other processes and changing allocations.
2. Use the defaults for a short run with your intended grid and spectrum.
   For a small device, try 512 and 256 MiB respectively. These are starting
   points. If the resident state alone exceeds available memory, smaller
   batches cannot make the case fit.
3. In another terminal, sample the solver with
   `nvidia-smi --query-compute-apps=pid,process_name,used_memory --format=csv -lms 250`.
   Record the largest reading for the solver PID. Check CPU and GPU temperatures
   between runs. Allow the device to cool before the next trial.
4. Increase one cap at a time while you have headroom. Compare wall time and
   `sha256sum` of each raw `out_grd.ww3` against the same case and binary.
   Repeat at the full horizon before adopting settings for production.

For example, reuse the source runner created above and scope the settings to
one call. The built-in case checks the launch path. Use your own
`CustomCase` to measure the memory required for production.

```python
import os
from unittest.mock import patch
from ww3_gpu import BuiltInCase, KokkosPreset, ModelRuntime

limits = {"WW_KOKKOS_PROP3_BATCH_MIB": "4096", "WW_KOKKOS_SRCE_BATCH_MIB": "1024"}
with patch.dict(os.environ, limits):
    runner.run_ocean_wave_forecast(
        ModelRuntime.KOKKOS_CUDA,
        case=BuiltInCase.FULL,
        kokkos=KokkosPreset.RESIDENT,
    )
```

The equivalent shell invocation from a source checkout is

```bash
WW_KOKKOS_PROP3_BATCH_MIB=4096 WW_KOKKOS_SRCE_BATCH_MIB=1024 \
  scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident
```

On a 24 GiB RTX 4090, [a paired one-hour test](../notebooks/profiling/marola-full-spectrum.tsv)
used a 1440 × 721 grid and 50 × 36 spectrum. The defaults peaked at 6,786 MiB
and took 759.775 s. The example caps peaked at 11,670 MiB and took 257.586 s.
Both files had the same SHA-256. The batch settings changed together, so the
comparison measures their combined effect.

### CPU and GPU measurements after resizing

For CPU runs use `runtime=Kokkos.OpenMP` with `kokkos=KokkosPreset.RESIDENT`.
On the 32-thread i9-14900 the [12-hour GFS replay](../notebooks/profiling/cpu-batches.tsv)
took 8.189 s with 8,192 / 1,024 MiB caps, 8.167 s with the CPU defaults
and 19.280 s with MetOcean 7.14 OpenMP. The 2.35× ratio compares solvers.
Both CPU settings fit each operation in a single batch. Leave CUDA team sizing unset on CPU.

For a **native global** case on a 24 GB RTX 4090, set these before starting
the Python process with a runtime built from the optimized source.

```sh
export WW_KOKKOS_PROP3_BATCH_MIB=8192 WW_KOKKOS_SRCE_BATCH_MIB=1024
export WW_KOKKOS_XYP3_TEAM=256
```

The [one-hour replay](../notebooks/profiling/marola-rtx4090.tsv) used 16,312 MiB
of solver memory and took 97.745 s with the new XYP3 scheduling. These limits
apply to separate workspaces. Budget additional memory for model state, the
CUDA context, display and other users. Regtest pending ⚠.

| Propagation cap | Source-term cap | XYP3 team | Wall time | Peak solver VRAM |
|---:|---:|:---|---:|---:|
| 1,024 MiB | 512 MiB | default | 759.775 s | 6,786 MiB |
| 4,096 MiB | 1,024 MiB | default | 257.586 s | 11,670 MiB |
| 8,192 MiB | 1,024 MiB | 512 | 173.549 s | 16,424 MiB |
| 12,288 MiB | 1,024 MiB | 256 | 155.381 s | 21,574 MiB |
| 8,192 MiB | 1,024 MiB | 256 + row partition | 97.745 s | 16,312 MiB |

One trial per row. All five output hashes matched. [Release notes](CHANGELOG.md).

### Run on an H100, A100, or RTX 4090

Install the binding and extract a matching Linux CUDA runtime bundle.
Use the [runtime build instructions](#build-a-linux-wheel-and-a-runtime-bundle)
if you need a different GPU architecture. Check the Kokkos architecture recorded
in the bundle's `BUILD_INFO` against the selected device. Use a fresh output
directory for every run. In a managed job, select a GPU allocated to the job.

| Device | Compute capability | Kokkos target | Build command from the repository root |
|---|---|---|---|
| H100 | 9.0 | HOPPER90 | `WW3GPU_CUDA_ARCH=HOPPER90 just dbuild-cuda hopper90` |
| A100 | 8.0 | AMPERE80 | `WW3GPU_CUDA_ARCH=AMPERE80 just dbuild-cuda ampere80` |
| RTX 4090 | 8.9 | ADA89 | `WW3GPU_CUDA_ARCH=ADA89 just dbuild-cuda ada89` |

Run [the example](examples/cuda_forecast.py) from the repository root.
It prints the build metadata and device information, runs a smoke case,
and optionally follows it with the built-in full case. Select the UUID from
`nvidia-smi -L` and use the command for your installed bundle.

```bash
nvidia-smi -L
export WW3_DEVICE=GPU-replace-with-your-allocated-uuid

# H100, starting with the CUDA defaults
python python/examples/cuda_forecast.py /opt/runtime-hopper90/ww3-gpu \
  --gpu "$WW3_DEVICE" --output runs/h100 --full

# A100, starting with the CUDA defaults
python python/examples/cuda_forecast.py /opt/runtime-ampere80/ww3-gpu \
  --gpu "$WW3_DEVICE" --output runs/a100 --full

# RTX 4090, using the larger caps from the paired benchmark
python python/examples/cuda_forecast.py /opt/runtime-ada89/ww3-gpu \
  --gpu "$WW3_DEVICE" --output runs/ada --full --propagation-mib 4096 --source-mib 1024
```

For another NVIDIA GPU, choose a matching Kokkos target supported by your
toolkit and pass its runtime directory to the same example. The H100 and A100
commands are starting configurations. The measurements above were made on a
4090. Check memory and temperature on the actual production grid before
increasing either cap.

### Fetch wind for a custom forecast

Use a case configured for file wind forcing. Its shell namelist must set
`INPUT%FORCING%WINDS = 'T'`. The runner uses the case extent and duration to
fetch the latest available ECMWF Integrated Forecasting System (IFS) cycle
for its configured UTC hour. It shifts the case's dates to the downloaded
cycle.

```python
from pathlib import Path
from ww3_gpu import CustomCase, KokkosPreset, WaveRunner, WindForecastSource

runner = WaveRunner.from_release(Path("wave-work"))
runner.run_ocean_wave_forecast(
    runner.detect_model_runtime(),
    case=CustomCase(directory=Path("my-case"), wind=WindForecastSource.ECMWF_IFS),
    kokkos=KokkosPreset.RESIDENT,
)
```

To reuse one wind file across cases, fetch it once. The helper returns its
NetCDF path. Pass that path as `CustomCase.wind`.

```python
from pathlib import Path
from ww3_gpu import ForecastDuration, WaveRunner, WindForecastBounds

runner = WaveRunner.from_release(Path("wave-work"))
wind = runner.fetch_latest_wind_forecast(
    ForecastDuration.SEVEN_DAYS,
    bounds=WindForecastBounds(west=-50, east=-40, south=-27, north=-20),
)
print(wind)
```

The default cycle is 00 UTC. To choose another hour, pass a
`WindForecastCycle`. Seven-day IFS wind requires the 00 or 12 UTC cycle.
Automatic retrieval uses ECMWF Open Data, with no API key, and needs
ecCodes, NCO and NetCDF tools. The standalone helper enters the pinned
Nix shell when the host tools are missing. Existing converted files can be
reused when the service is unavailable. Check the logged cycle before
using the wind in time-sensitive work.

## Benchmark a quarter-degree case

Use a source checkout. The benchmark driver creates a synthetic
quarter-degree case for each wind member, runs the selected configurations
and writes `summary.tsv` and `members.tsv` under the output directory
printed at startup. Wall times are for `ww3_shel`. The report records the
median across repeats and the source revisions.

### 24 hours with one selected runtime

```python
from pathlib import Path
from ww3_gpu import BenchmarkRuntime, ForecastDuration, ModelRuntime, WaveRunner

runner = WaveRunner.from_release(Path("wave-work"))
runtime = (
    BenchmarkRuntime.KOKKOS_CUDA_RESIDENT
    if runner.detect_model_runtime() is ModelRuntime.KOKKOS_CUDA
    else BenchmarkRuntime.KOKKOS_OPENMP_RESIDENT
)
runner.run_quarter_degree_benchmark(ForecastDuration.TWENTY_FOUR_HOURS, runtime)
```

Pass `BenchmarkRuntime.NOAA_FORTRAN` or `BenchmarkRuntime.METOCEAN_FORTRAN`
to report only that CPU baseline. A resident Kokkos selection still runs
the runner's NOAA parity check and its paired MetOcean timing. The table
includes the resident result you selected.

### Seven days with a composite runner

```python
from pathlib import Path
from ww3_gpu import BenchmarkRuntime, ForecastDuration, WaveRunner

runner = WaveRunner.from_main(Path("wave-work"))
runner.run_quarter_degree_benchmark(
    ForecastDuration.SEVEN_DAYS,
    BenchmarkRuntime.NOAA_FORTRAN,
    BenchmarkRuntime.METOCEAN_FORTRAN,
    BenchmarkRuntime.KOKKOS_OPENMP_RESIDENT,
    BenchmarkRuntime.KOKKOS_CUDA_RESIDENT,
    members=5,
)
```

Omit the CUDA member for a CPU-only comparison. Omit the runtime arguments
to request all four. Each arm uses the same generated inputs. The report
uses the MetOcean baseline from the OpenMP timing pair when both are
selected. This is a synthetic performance case. Its results are separate
from the strict WW3 regression matrix.

### Python version

The typed API uses `enum.Enum` and frozen, slotted dataclasses. CPython
3.10 supports both and remains the minimum version. Later Python versions
provide `StrEnum` and, in 3.14, deferred annotations and subinterpreters.
This API converts choices to subprocess arguments at launch and runs the
models in separate processes, so it does not require those features.
See [Python 3.14 release notes](https://docs.python.org/3.14/whatsnew/3.14.html).

## Compatibility functions

Existing callers can still use `run()` for the original prebuilt interface.
`run_cli()` forwards shell arguments for options outside the typed API,
including WW4, chaceon and diagnostics. Its `source=True` mode expects a
source checkout. Source-only modes require their corresponding pins and
toolchains. For the original keyword arguments, see the [0.3.0 API documentation](https://github.com/h0ffmann/ww3-gpu/blob/v0.3.0/python/README.md).

With `capture_output=True`, results expose `stdout` and `stderr` as bytes.
The default `check=True` raises `subprocess.CalledProcessError` on failure.
Relative paths for forecasts resolve from the caller's working directory.

## What each build and run needs

| Task | Requirements |
|---|---|
| Build the Python binding | Rust 1.85 or later, Maturin, CPython 3.10 or later and the host toolchain for the target wheel. CUDA, an NVIDIA driver, a GPU and the WW3 source tree are unnecessary. |
| Build the CUDA model | Pinned WW3 and Kokkos sources, a supported host C++ and Fortran toolchain, CMake, NetCDF and the NVIDIA CUDA Toolkit, including `nvcc`. Compile for the intended GPU architecture. A GPU and driver are needed for a device test. Compilation can take place on a compatible build host without a GPU. |
| Run a prebuilt CUDA model | A compatible Linux host, Bash and the runner's standard Linux utilities, model executables and their shared libraries, writable case output, and an NVIDIA GPU with a compatible host driver. The runner uses `nvidia-smi` to check the device. The runtime bundle carries discovered non-system libraries. The host supplies the driver libraries and glibc. No model compilation is needed. |

## Build a Linux wheel and a runtime bundle

From `python/` on a Linux build host with a suitable manylinux toolchain:

```sh
maturin build --release --locked --compatibility manylinux_2_28 --auditwheel check
maturin sdist
```

The wheel uses the CPython 3.10 stable application binary interface
(`abi3`). Build one wheel for each intended processor architecture and
verify its tag and import on that platform. The manylinux tag applies to
the binding. The native programs have their own library and driver
requirements. Build the source distribution with the same version and test
building a wheel from it.

To produce native programs, use the repository's `docker/Dockerfile.cuda`
with the pinned `WW3/` submodule and the NOAA source exported by
`scripts/ww3_base.sh`. With those inputs in place, `just dbuild-cuda` builds
the default runtime image. Its build arguments default to Ubuntu 26.04,
CUDA 13.4.2 and Kokkos target `ADA89` (v, `docker/Dockerfile.cuda`).
For a managed notebook, select base images with a Linux library baseline
compatible with the notebook, a toolkit supported by its driver, and
`KOKKOS_ARCH` for its GPU. Record the image digest, build arguments and
source revisions. A change to the base or GPU target requires verification
on that target (⚠).

Build distinct runtime images under distinct tags. For example, from a
prepared source tree:

```sh
WW3GPU_CUDA_ARCH=ADA89 just dbuild-cuda ada89
WW3GPU_CUDA_ARCH=HOPPER90 just dbuild-cuda hopper90
```

Set both `WW3GPU_CUDA_DEVEL` and `WW3GPU_CUDA_RUNTIME` to image references
from the same CUDA release and Linux distribution to target another
toolkit. Export each variant under a distinct archive name, check it on
the target host, and extract each under a different directory. Use the
same compatible Python wheel with any verified runtime by passing its root:

```python
from pathlib import Path
from ww3_gpu import KokkosPreset, ModelRuntime, WaveRunner

runtime = WaveRunner(Path("/opt/runtime-hopper90/ww3-gpu"))
runtime.run_ocean_wave_forecast(
    ModelRuntime.KOKKOS_CUDA, kokkos=KokkosPreset.RESIDENT,
)
```

The choice is explicit. Selecting a directory changes the binaries and
libraries for that call. The Python binding does not infer GPU architecture
or change the compiled GPU target.

Use the same runtime image as a custom notebook image, with CPython and the
matching wheel added by the deployer. For a notebook that cannot run that
image, export a candidate standalone bundle from the **runtime** image.
From the repository root, create a local output directory and run:

```sh
mkdir -p python/dist
docker run --rm --pull=never --user "$(id -u):$(id -g)" --entrypoint bash \
  -v "$PWD/python/tools:/tools:ro" -v "$PWD/python/dist:/out" ww3-gpu-cuda:local \
  /tools/bundle-runtime.sh pack /opt/ww3-gpu /out/ww3-gpu-runtime.tar.gz
```

The exporter copies the runner, switches, presets, both model program
sets, the comparison tool, tolerances and case inputs. It copies the
non-host libraries resolved by `ldd` under their loader names and records
the build metadata, architecture and build glibc. The loader, core glibc
libraries and NVIDIA driver libraries remain host dependencies. The
binding prepends the bundled library directory only in the Linux child
process. Libraries loaded at model runtime can still require separate
validation.

Before distributing the native archive, verify its dependency inventory
and redistribution terms, including CUDA library terms and the
corresponding-source and notice requirements described in the repository
`NOTICE` and the dependency licences. Distribute the wheel and native
archive as separately versioned artifacts, with checksums and a
compatibility record. The Python binding is MIT-licensed.

## Use a matched pair in a hosted notebook

Make the wheel and native archive available as local files in the notebook.
Install the provided wheel with the notebook's Python package installer and
extract the trusted archive. For example, from a shell in a pre-provisioned
notebook environment:

```sh
tar -xzf /content/ww3-gpu-runtime.tar.gz -C /content
bash /content/ww3-gpu/bundle-runtime.sh check /content/ww3-gpu
```

The check resolves executable dependencies and asks the NVIDIA driver to
list devices. It does not execute a model case. Then use the Python example
above. A Colab release still requires a compatible Linux wheel and bundle,
a successful import and preflight there, and a device run with the runner's
comparison verdict reviewed (⚠). A report from `nvidia-smi` alone cannot
confirm that the binary contains code for the assigned GPU.

## Experimental Intel SYCL runtime

Use `Kokkos.SYCL` with a source runner in the
[SYCL build environment](../kokkos/README.md#experimental-intel-sycl-build).
The Python runner passes the explicit backend selection to the shell runner.
The forecast path's device and bit parity validation remains pending ⚠.

## Release versions

Install the published Linux runner with `python -m pip install ww3-gpu==1.0.1`.
`WaveRunner.from_release` checks out `v1.0.1` for source builds. The XYP3
scheduling change runs in the native solver. If you use prebuilt programs,
rebuild them from that tag or install matching binaries separately.
Upgrading the wheel alone leaves existing solver binaries unchanged.

Python package versions match repository tags. For example, `v0.3.1`
builds `ww3-gpu==0.3.1` from the tagged source. The Python distribution
workflow tests the Linux x86-64 wheel before publishing it and the source
archive.

Use the Python distribution workflow on `main` with `release_tag=v0.3.1`
to retry publishing the existing tag. The workflow verifies that the tag
is reachable from `origin/main` and derives the distribution version in
a temporary copy. The Git tag stays at its original commit.

PyPI publishing requires a Trusted Publisher for project `ww3-gpu`,
owner `h0ffmann`, repository `ww3-gpu`, workflow filename
`python-distribution.yml`, and environment `pypi`.

## Local verification

On the build platform, extract the wheel to a temporary directory, put that
directory on `PYTHONPATH`, then run:

```sh
python -m unittest discover -s tests -v
```

Set `WW3_GPU_TEST_ROOT` to a repository root to include the runner's help
and missing CUDA binary diagnostics. The help check needs GNU `sed` on
`PATH`. From the repository root, the archive
fixture can also run in a cached Linux image:

```sh
docker run --rm --pull=never -v "$PWD/python:/project:ro" ubuntu:24.04 \
  bash /project/tests/test_bundle_runtime.sh
```

The fixture uses ordinary Linux executables to check copying and resolving
libraries. It does not require a GPU and does not exercise model physics.
