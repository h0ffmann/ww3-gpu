# WAVEWATCH III benchmark notebooks

[24-hour quarter-degree benchmark](24h-quarter-degree-benchmark.ipynb)
walks through a single runtime or a CPU and CUDA comparison. Its default
analysis uses the repository's archived timings and produces figures
without compiling WAVEWATCH III. For a user-supplied grid or a Gmsh mesh,
see the [custom-grid forecast notebook](custom-grid-forecast.ipynb). Review [safety and personal verification](SAFETY.md)
before enabling either live mode.

From the repository root, build the notebook helper package and start Jupyter
in its locked uv environment.

~~~sh
uv build notebooks
uv run --locked --project notebooks --python 3.12 jupyter lab
~~~

Open the 24-hour notebook and edit its first cell. The subsequent cells
call functions from the typed [notebook helper package](src/ww3_benchmark_notebooks/).
The environment installs the released WW3-GPU binding on Linux x86-64.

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

## Check notebook code

Run strict mypy on the source cells without launching a forecast.

~~~sh
uv run --locked --project notebooks --python 3.12 python -m mypy --strict notebooks/src
uv run --locked --project notebooks --python 3.12 python -m nbqa mypy --strict notebooks/*.ipynb
~~~

GitHub runs this check when a source notebook changes. The check reads
the code cells and leaves the executed archives as records.
