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
hybrid. Regtest pending ⚠.

## Kokkos Hybrid and MetOcean OpenMP

(v) On the i9-14900 and RTX 4090 the hybrid median was 17.470 s per
member and the sum of model times was 1,737.190 s. MetOcean OpenMP took
170.297 s per member at the median and 16,999.705 s in total. Its median
cooling pause total was 48.768 s. These are serial single passes over
different weather windows. Do not interpret their ratio as a controlled
GPU speedup.

The [audit](comparison.tsv) compares both wind input bytes and native grid
bytes. All 100 forcing pairs matched. No native grid pair matched. The audit
also compares coordinate arrays, masks and valid decoded values in nine
common NetCDF fields. All nine agreed bit for bit for 96 members. Members
4, 22, 69 and 73 differed in significant wave height, both mean periods,
peak frequency, direction and spread. The largest absolute difference in
significant wave height was 0.00081634521484375 m. The wind components and
depth agreed for all members. These checks do not identify the cause.

```bash
"$py" notebooks/hindcast/compare.py build/month > build/field-comparison.tsv
cmp build/field-comparison.tsv notebooks/hindcast/comparison.tsv
```

## Standalone CUDA

(v) The [standalone solver](../../kokkos/cuda/ww3_cuda.cu) at
`b29c13d603cda5d8f20d2f52c9b700357262547b` (untagged) runs the
11 × 11 grid with 81 sea points, 36 directions and 32 frequencies.
Each 30-day window starts from calm water. The GPU advances three
20-minute steps per hour and writes nine fields at 721 hourly times,
including the initial state. The CPU reads inputs and writes the native
records. Only the standalone forecast process is timed.

Use the WW3 preprocessors at `cd057c92bee0775f176203b4edec5b35be400f58`
and the [MetOcean OpenMP tools](../profiling/metocean-openmp.md) at
`7b9081da834dd8804a24d8f671b16b24be475c71`. The runner enables
`WW_KOKKOS_METOCEAN_714=1` and `--metocean-output`. It checks each
wind file and complete native grid against the [archived SHA-256
values](results.tsv) before recording a timing. MetOcean's exporter
also reads the CUDA output and the runner checks the time axis and all
nine fields. Reuse the output directory to resume with the same binary.

```bash
nix develop ./picasso/labs/pratico#cuda --command bash -c '
  unset LD_LIBRARY_PATH
  cmake -S kokkos/cuda -B build/hcuda -DWW3_ATLANTIC=ON &&
  cmake --build build/hcuda --target ww3_cuda -j 4'
sha256sum build/hcuda/ww3_cuda
"$py" notebooks/hindcast/run.py build/month-cuda \
  --cuda build/hcuda/ww3_cuda --prepare build/ww3-gpu-cuda/ww3/bin \
  --export build/mos-omp/build/bin --members 100
```

(v) For window 1, a fresh MetOcean 7.14 run also passed a direct byte
comparison. Run the following from the repository root after preparing
the case above. Use a fresh reference directory.

```bash
mkdir build/month-reference
cp build/month-cuda/cuda-001-1/{ww3_shel.nml,wind.ww3} build/month-reference/
cp build/month-cuda/cuda-001-1/metocean/{mod_def.ww3,ST4TABUHF2.bin} build/month-reference/
(cd build/month-reference && OMP_NUM_THREADS=4 ../mos-omp/build/bin/ww3_shel)
cmp build/month-reference/out_grd.ww3 build/month-cuda/cuda-001-1/out_grd.ww3
```

(v) The [100 standalone runs](cuda-results.tsv) took **15.455 s** at the
median on one RTX 4090. All 100 pairs of wind and native output hashes
matched MetOcean 7.14. The executable SHA-256 was
`d8de439829295c6c6fa74cea0caa4c2266c08511ab7ed627ec82ae392aea7e48`. Regtest pending ⚠.

```bash
cmp build/month-cuda/results.tsv notebooks/hindcast/cuda-results.tsv
uv run --locked --project notebooks --python 3.12 python notebooks/profiling/forecast_matrix.py
```
