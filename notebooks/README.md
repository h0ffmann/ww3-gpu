# WAVEWATCH III benchmark notebooks

[24-hour quarter-degree benchmark](24h-quarter-degree-benchmark.ipynb)
walks through a single runtime or a CPU and CUDA comparison. Its default
analysis uses the repository's archived timings and produces figures
without compiling WAVEWATCH III. Review [safety and personal verification](SAFETY.md)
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

Headless replay of the archived data:

```sh
jupyter execute notebooks/24h-quarter-degree-benchmark.ipynb --timeout=120
```

The notebook writes vector PDFs, PNG previews, a timing table, captions,
and provenance under `build/notebooks/24h-quarter-degree/`.
