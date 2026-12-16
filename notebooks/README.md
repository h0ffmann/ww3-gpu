# WAVEWATCH III benchmark notebooks

[24-hour quarter-degree benchmark](24h-quarter-degree-benchmark.ipynb)
walks through a single runtime or a CPU and CUDA comparison. Its default
analysis uses the repository's archived timings and produces figures
without compiling WAVEWATCH III. For a user-supplied grid or a Gmsh mesh,
see the [custom-grid forecast notebook](custom-grid-forecast.ipynb). Review [safety and personal verification](SAFETY.md)
before enabling either live mode.

From the repository root:

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r notebooks/requirements.txt
python -m jupyterlab
```

Open `notebooks/24h-quarter-degree-benchmark.ipynb` and run the cells in order.
For a fresh run, also install the local binding with `python -m pip install
./python`. This build uses Rust and Maturin. After 0.3.1 is published, use
`python -m pip install ww3-gpu==0.3.1` for the packaged binding.

From the activated environment, run the archived analysis with Papermill.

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
python notebooks/executed/local-24h-20261216/sample-host.py "$out" \
  taskset -c 16-19 papermill notebooks/7d-quarter-degree-benchmark.ipynb \
  "$out/executed-seven-day.ipynb" -k python3 --log-output \
  -p RUN_BENCHMARK True -p THREADS 4 -p REPEATS 10 \
  -p SELECTION_RUN "$selection" -p TELEMETRY_CSV "$out/telemetry.csv"
~~~

Keep the completed sampler CSV with the executed notebook. To refresh plots
from the complete trace, rerun with `RUN_BENCHMARK=False` and set
`EXISTING_RUN` to the driver's printed output directory. Set the calendar month to project four
forecast cycles per day over that month and its calendar year. The notebook includes three RTX 4090 rental
quotes and accepts a Fortran host rate or local electricity inputs.

## Check notebook code

Run strict mypy on the source cells without launching a forecast.

~~~sh
python -m pip install --only-binary=:all: -r notebooks/requirements-typecheck.txt
python -m nbqa mypy --strict notebooks/*.ipynb
~~~

GitHub runs this check when a source notebook changes. The check reads
the code cells and leaves the executed archives as records.
