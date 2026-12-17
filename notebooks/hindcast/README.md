# South Atlantic hindcast workload

(v) [Notebook](../30d-hindcast.ipynb) · [Completed runs](results.tsv) · [Forcing archive](atlantic.npz)

This benchmark measures 100 different 30-day historical windows. The start dates
are 1 January plus 0, 36, …, 324 days in each year from 2015 through 2024.
These windows sample different weather. They do not estimate uncertainty for a
single forecast date or validate the model against wave observations.

## Inputs

- NOAA Physical Sciences Laboratory supplies the [NCEP/NCAR Reanalysis 1](https://psl.noaa.gov/data/gridded/data.ncep.reanalysis.html)
  10 m eastward and northward winds. The input is gridded meteorological
  reanalysis. Each window contains both endpoints and 121 six-hourly records.
  The 8 × 8 atmospheric subset has its original Gaussian latitudes and 1.875°
  longitude spacing. WW3 interpolates it to the wave grid. No random wind,
  offsets, duplicated scenarios or missing-value replacement are used.
- NOAA NCEI supplies the [ETOPO 2022](https://www.ncei.noaa.gov/products/etopo-global-relief-model)
  15 arc-second surface relief tile S30W045. The writer samples the containing
  pixel and rounds elevation to metres. The 11 × 11 grid spans 44° W to
  41.5° W and 34° S to 31.5° S at 0.25°. WW3 reports 81 active sea points.
  It starts without incoming swell and uses closed edges. The small domain
  makes this a forcing and runtime exercise, unsuitable for operational skill
  claims. The 24 h and 7 d cases have a different grid and forcing.

The [writer](forcing.py) records the exact subset queries and rejects changed
coordinates, gaps, fill values and repeated windows. Rebuild to another path
and compare arrays, as NetCDF metadata and compression can change.

```bash
uv venv --python 3.12 build/hindcast-env
uv pip install --python build/hindcast-env/bin/python numpy==2.5.5 netCDF4==1.7.5.1.post1 pillow==13.0.0
py=build/hindcast-env/bin/python
$py notebooks/hindcast/forcing.py build/noaa-cache build/rebuilt.npz
$py -c 'import numpy as np; a=np.load("notebooks/hindcast/atlantic.npz"); b=np.load("build/rebuilt.npz"); assert all(np.array_equal(a[k], b[k]) for k in a.files)'
sha256sum notebooks/hindcast/atlantic.npz
```

## Run the workload

Use the [MetOcean fork](../profiling/metocean-openmp.md) and the standard
[resident build](../../CUDA.md#native-forecast-replay) with
`WW_NATIVE_CUDA_LAUNCHES=OFF`. Each binary directory must contain
`ww3_grid`, `ww3_prnc`, `ww3_shel` and `ww3_ounf`. Build the latter tools if
your existing target set omitted them. The Linux runner expects an Intel
package sensor, 32 logical CPUs, GNU time and NVIDIA device zero for CUDA.

```bash
cmake --build build/mos-omp/build --target ww3_prnc ww3_ounf
uclampset -M 550 "$py" notebooks/hindcast/run.py build/month \
  --hybrid build/ww3-gpu-cuda/ww3/bin --metocean build/mos-omp/build/bin \
  --members 100 --repeats 1
```

Omit either backend to run just the other. For a preflight use `--members 1`.
Reusing the output directory resumes completed rows with the same configuration.
Use a fresh directory after changing binaries or hardware. The script writes
one line per completed run and retains its input, native grid, logs and NetCDF.
The timer covers `ww3_shel` including output. It excludes grid preparation,
wind conversion, NetCDF export and validation. The OpenMP total includes
[thermal pauses](../profiling/FORECASTS.md). GPU memory is device-wide.

(v) The first pair used the same wind file. Both produced 721 hourly records
with varying wind and significant wave height. Their native grids had different
digests. No bitwise equivalence is claimed between MetOcean and the NOAA-based
hybrid. The full GPU row requires an independent solver. Regtest pending ⚠.
