# WW3-GPU for Python

Run WAVEWATCH III cases from CPython through the repository's Bash runner.
The Rust extension uses PyO3 and Maturin. It starts the same prebuilt
programs and comparisons as the command-line runner.

## Install the Python binding

```sh
python -m pip install ww3-gpu==0.3.0
```

Use CPython 3.10 or later. The package requires a separately provisioned
native runtime for prebuilt mode.

## Run a wave case

```python
from pathlib import Path
from ww3_gpu import run

runtime = Path("/content/ww3-gpu")
result = run(
    runtime,
    case="smoke",
    gpu=True,
    kokkos="resident",
    output_dir="/content/ww3-runs",
    capture_output=True,
)
print(result.stdout.decode(errors="replace"))
```

The runtime root contains `scripts/ww3-gpu.sh`. Its binary prefix defaults to
`prebuilt/` under that root. Pass `prebuilt=Path(...)` to use another prefix.
Pass `output_dir` to set the output root for that call, or set `WW3GPU_RUNS`. Give simultaneous runs
separate output roots when their case names match.

| Python option | Meaning |
|---|---|
| `case` | Named case. Defaults to `"smoke"`. The CUDA bundle also includes `"full"`. The runner declines `"coast"` with a prebuilt prefix. |
| `case_dir` | Custom case directory with `ww3_grid.nml` and `ww3_shel.nml`. Use this instead of `case`. |
| `wind`, `temp` | Forcing for a custom case. Use local NetCDF files with the bundle. The runner's `"ifs"` and `"cmems"` options require the corresponding retrieval scripts and their dependencies. |
| `gpu` | Select CUDA when true. The default selects the OpenMP programs, which require a CPU prebuilt prefix. |
| `kokkos` | Kokkos preset or part list. The runner accepts `"all"`, `"none"`, `"gpu"`, `"resident"`, and part names. Enabled parts still depend on the model build. The runner's `resident` preset supports noninteractive CUDA runs. Other CUDA presets normally require a terminal and supervision. |
| `repeat` | Repeat count from 1 to 99. Values above 1 require a compatible MetOcean WW3 comparison runtime, which the CUDA bundle lacks. |
| `timers` | Request the runner's timing breakdown. Use with `repeat=1`. |
| `build_only` | Pass `--build-only`. With the prebuilt prefix, the runner checks the required programs and exits before model execution. |

Relative case and forcing paths use the caller's working directory. The
result is a `subprocess.CompletedProcess`. With `capture_output=True`,
`stdout` and `stderr` are bytes. Otherwise the child inherits the streams.
The default `check=True` raises `subprocess.CalledProcessError` on failure.
The package ships type information for both public functions.

### Full runner interface

`run_cli(runtime, args, ...)` accepts a sequence of argument tokens in the
same order as `scripts/ww3-gpu.sh`. It forwards both spellings of
`--kokkos`, all model selectors and aliases, `--self-test`, and `--help`.
Environment options such as `OMP_NUM_THREADS` and `WW3GPU_RUNS` are inherited.

```python
from ww3_gpu import run_cli

help_result = run_cli(
    "/path/to/checkout", ["--help"], source=True, check=False, capture_output=True
)
print(help_result.stdout.decode())
```

The runner returns status 64 for help. `run_cli` defaults to prebuilt mode.
Use `source=True` for a full checkout when you intend to use a source-only
mode or option. That gives the runner its normal source behavior, which can
invoke the project's build toolchain. The CUDA bundle contains CUDA WW3-GPU
and its NOAA WW3 reference. WW4, chaceon, MetOcean WW3 and MPI launch from
source require their own supported runner configurations.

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
from ww3_gpu import run

cuda_runtimes = {
    "ada89": Path("/opt/runtime-ada89/ww3-gpu"),
    "hopper90": Path("/opt/runtime-hopper90/ww3-gpu"),
}
run(cuda_runtimes["hopper90"], case="smoke", gpu=True, kokkos="resident")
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

## First Python release

Python package versions match repository tags. For example, `v0.3.0`
builds `ww3-gpu==0.3.0` from the tagged source. The Python distribution
workflow tests the Linux x86-64 and Apple Silicon macOS wheels before
publishing them and the source archive.

Use the Python distribution workflow on `main` with `release_tag=v0.3.0`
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
