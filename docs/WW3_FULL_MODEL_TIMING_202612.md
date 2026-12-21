# WAVEWATCH III 7.14 full-model timing

## Standalone CUDA on one RTX 4090

(v) On 2026-12-21, `ww3_cuda` at `ebdc4ca` completed the 12-hour `full` forecast
in **2.00, 1.94 and 1.90 s**. The median was **1.94 s**. GNU time measured each
process from startup through the final raw grid write. The host read the inputs,
launched kernels and serialized the fields. The GPU computed the wind, dispersion,
propagation, source integration and significant wave height. The label **100% GPU**
refers to model computation. GPU utilization varies during the run. **Kokkos Hybrid**
uses the Fortran driver. The older timings below came from separate runs.
Regtest pending ⚠.

![12-hour solver times](media/full-model-timing.png)

(v) WW3 `test.comp` and `cmp` matched both files for all three runs against the
saved OpenMP Fortran reference (archive `7a993e3`, dirty, WW3 `5123f40d`).
The standalone translation follows WW3 `cd057c92`. The raw grid contains
13 hourly frames, including time zero. The separate `ww3_ounf` exports took
0.09, 0.08 and 0.08 s. The [file hashes](../notebooks/profiling/full-parity.tsv)
record each complete file and the packed significant wave height field separately.

![Output bit parity by runtime](media/full-output-parity.png)

(v) The saved NOAA grid matched, but the NetCDF file first differed at byte 29.
The 24-rank MetOcean MPI replay at `92e2cf66` first differed at byte 82
in the grid and byte 29 in NetCDF. Both NOAA and MetOcean matched the
stored wave height bits across all frames. The Kokkos Hybrid diagnostic
grid first differed at byte 269374 and its stored wave heights also differed. Its Fortran
counterpart matched. The separate archived Kokkos Hybrid run and its Fortran control both
matched the reference byte for byte. Its log confirms a resident CUDA spectrum.
The Hybrid and MetOcean comparisons use separate runs because the original
timing files were unavailable. The checks do not replace any timing samples.
The [timing table](../site/data/full-model-timing.tsv) preserves their original medians.

### Reproduce the standalone measurement

Use the pinned CUDA shell, the archived prepared case and the matching OpenMP
exporter. Set `WW3GPU_RUNS` to the archive root and `OUNF` to the absolute path
of the OpenMP `ww3_ounf`. Use a fresh results directory.

```bash
set -eu
export CUDA_VISIBLE_DEVICES=0
ref="$WW3GPU_RUNS/ww3-gpu-full-openmp/fortran"
results=build/wfip-0009-results
cmake -S kokkos/cuda -B build/wfip-0009-pinned -DCMAKE_CUDA_ARCHITECTURES=89
cmake --build build/wfip-0009-pinned --target ww3_cuda
exe="$PWD/build/wfip-0009-pinned/ww3_cuda"
nvidia-smi --query-gpu=name,driver_version,uuid --format=csv
sha256sum "$exe" "$ref/mod_def.ww3" "$ref/ww3_shel.nml"
mkdir "$results"
ln -s "$ref" "$results/fortran"
for i in 1 2 3; do
  mkdir "$results/$i"
  (
    cd "$results/$i"
    /usr/bin/time -f %e -o wall_s "$exe" --forecast "$ref"
    cp "$ref/mod_def.ww3" "$ref/ww3_ounf.nml" .
    OMP_NUM_THREADS=1 /usr/bin/time -f %e -o export_s "$OUNF" >export.log 2>&1
    cmp out_grd.ww3 "$ref/out_grd.ww3"
    cmp ww3.field.nc "$ref/ww3.field.nc"
    sha256sum out_grd.ww3 ww3.field.nc
  )
  bash WW3/regtests/bin/test.comp "$results" fortran "$i"
done
sort -n "$results"/[123]/wall_s | sed -n '2p'
mkdir "$results/profile"
(cd "$results/profile" && nsys profile --trace=cuda,osrt --sample=process-tree \
  -o forecast "$exe" --forecast "$ref" && nsys stats --report cuda_gpu_kern_sum forecast.nsys-rep)
uv run --locked --project notebooks python scripts/full_model_timing_plot.py
uv run --locked --project notebooks python notebooks/profiling/forecast_matrix.py
```

(v) CUDA 12.9.86, `sm_89`, `--fmad=false`, driver 595.112.07, GPU
`GPU-be942a3f-7925-7c81-0f3b-534b6591f770`. The separate [Nsight kernel summary](data/standalone-rtx4090-kernels.csv)
shows the device setup, 48 spectral launches, 48 spatial batches, 48 scatters,
25 source launches and 13 wave-height fields. Nsight captured CUDA and OS
runtime events. CPU stack sampling and context-switch tracing were unavailable ⚠.

| SHA-256 input or executable | Digest |
|---|---|
| ww3_cuda | `932b6ea12efff926dd520ee63c3000d0f9f0786a4ea219e78360be33d1fb08b1` |
| mod_def.ww3 | `f7c9c1ecf7c35fa8694207b2d8645f53fe3a86ebee0ef50971257033c50a649b` |
| ww3_shel.nml | `eb5f875fdd06154c7b0d20c24be6e200971b5e2689ca663a66c6e144087bbc10` |

### GPU rental per 12-hour forecast

(v) Use the [archived pricing inputs](../notebooks/executed/local-seven-day/gpu-rental-projection-brl.csv)
as scenarios ⚠. Round 1.94 s up to the billing increment, then multiply billed
seconds by the hourly rate and divide by 3600. At R$ 5.7691 per USD, the
Runpod scenario (US$ 0.89/h, whole seconds) bills 2 s, or **R$ 0.002852**.
TensorDock (US$ 0.495/h, microseconds) gives R$ 0.001539. Lium (US$ 0.33 to
0.55/h, whole seconds) gives R$ 0.001058 to R$ 0.001763. These estimates assume
an available GPU and exclude provisioning, CPU rental, storage, transfers and
NetCDF export. The last command above prints the estimates.

## Earlier Fortran and Kokkos runs

(v) The `full` case measures `ww3_shel` wall time on an Intel Core i9-14900 and an NVIDIA
GeForce RTX 4090. The saved `ww3_grid.out` reports 9,204 wet points in the 120 × 80 grid.
Each reported time is the median of three runs. NOAA and MetOcean use
different Fortran source pins and parallel configurations. The ratios describe these builds
and this case on the shared workstation. A sweep of CPU configurations and a strict
regression-test matrix replay at the timing commit are pending ⚠.

Timing uses GNU Fortran 16.2.0, Kokkos 5.2.2, and CUDA 12.9 with the NVIDIA 595.112.07
driver (v, captured `perf.tsv`). NOAA and Kokkos OpenMP use the `switch_lab_ompg` build
on 32 OpenMP threads. The CUDA run uses the same switch and one GPU. The reported
MetOcean time comes from the series paired with CUDA.

The one-minute load averages at the start and end of the timed windows were 15.87 and
19.88 for the CUDA series, and 26.55 and 22.22 for the Kokkos OpenMP series (v, captured
`perf.tsv`). The standalone NOAA series ran afterward. These observations describe a
shared workstation.

## Output checks

(v) The report above compares all runtimes to the saved OpenMP Fortran files.
The script checks the grid and forecast namelists, depth and mask before
comparing output bytes. For `hs`, it reads every frame without scaling or
masking and compares the stored bits, shape, type and packing information.
A matching height field cannot override a file difference.

Set `HYBRID` to the saved `ww3-gpu-full-cuda` directory containing the
`fortran` and `kokkos` runs. Use the same inputs and results directory as
above. Run the MPI command inside the pinned WW3 shell. The comparison
prints all verdicts and exits with an error if any differ.

```bash
WW3GPU_RUNS="$results/replay" WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=24 \
  bash scripts/ww3-gpu.sh --ww3 full --cpu
uv run --with netCDF4==1.7.6 --with numpy==2.5.5 python notebooks/profiling/full_parity.py \
  "$WW3GPU_RUNS" "$results" "$HYBRID" > /tmp/full-parity.tsv
```

### Original timing series

(v) For both Kokkos backends, all three copies of `out_grd.ww3` and `ww3.field.nc`
matched the corresponding same-executable Fortran run with `cmp`. The first comparison
against standalone NOAA matched the raw grid output and reported zero difference in
significant wave height with `nccmp-tol`. The three standalone NOAA runs also matched
each other byte for byte for both files. The MetOcean timing series used its own NetCDF
repeatability check.

```bash
for backend in openmp cuda; do
  build="$WW3GPU_RUNS/ww3-gpu-full-$backend"
  for run in kokkos kokkos-2 kokkos-3; do
    for file in out_grd.ww3 ww3.field.nc; do
      cmp "$build/fortran/$file" "$build/$run/$file"
    done
  done
done
for run in 2 3; do
  for file in out_grd.ww3 ww3.field.nc; do
    cmp "$WW3GPU_RUNS/noaa-1/ww3-noaa-full/$file" \
      "$WW3GPU_RUNS/noaa-$run/ww3-noaa-full/$file"
  done
done
```

## What runs on each device

[![Host Fortran driver, CPU OpenMP kernels, and CUDA kernels with a resident device spectrum](archify/ww3-full-case-cpu-gpu.png)](https://h0ffmann.github.io/ww3-gpu/figures/ww3-full-case-cpu-gpu/)

**How to read this figure.** The branches are separate builds. The Fortran driver runs on
the CPU in both. In the CUDA build, the device advances the spectrum through batched
source integration and propagation. The host still handles forcing and file output.
The CUDA path computes significant wave height on the device and transfers that field
back for output.

**Evidence (v).** The CUDA run counters recorded launches for source integration
(`W3SRCE`), spatial propagation (`W3XYP3`), and spectral propagation (`W3KTP3`), plus
device evaluation of significant wave height (`W3OUTG`). The enabled flags also
cover point output, ice updates and partitioning. Those paths depend on the case's
inputs and requested outputs.
[Resident part selection and data movement](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/scripts/ww3-gpu.sh#L144-L156)
· [Pinned WW3 source integration call](https://github.com/h0ffmann/WW3/blob/cd057c92bee0775f176203b4edec5b35be400f58/model/src/w3wavemd.F90#L2466).

## Where the 25× comes from

[![58.32 seconds for MetOcean Fortran MPI divided by 2.29 seconds for resident Kokkos CUDA](archify/ww3-full-case-25x.png)](https://h0ffmann.github.io/ww3-gpu/figures/ww3-full-case-25x/)

**How to read this figure.** Both builds run the same test case. Divide the MetOcean MPI
median by the CUDA median to get the measured **25.47×**. The pinned NOAA OpenMP build
has its own timing and ratio.

**Evidence (v).** The run batches work across the grid and reuses the device spectrum
between kernels. The measured ratio covers the full model run and both build
configurations. The individual effects of batching, data residency and CPU process
placement would each need a controlled comparison ⚠.
[Timing loop at the measured revision](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/scripts/ww3-gpu.sh#L1489-L1526)
· [Raw times](../site/data/full-model-timing.tsv).

## References

- (v) [ww3-gpu at `be2ead5`](https://github.com/h0ffmann/ww3-gpu/tree/be2ead53bbc0553fa6ac8d408bf3c269c210d1be)
  and its [WW3 fork at `cd057c92`](https://github.com/h0ffmann/WW3/tree/cd057c92bee0775f176203b4edec5b35be400f58)
  build both Kokkos backends with [`switch_lab_ompg`](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/switches/switch_lab_ompg).
- (v) [NOAA-EMC WW3 at `03adda91`](https://github.com/NOAA-EMC/WW3/blob/03adda91a1421898ac1ac4433f909e8519e13800/model/src/w3initmd.F90#L130)
  identifies itself as version 7.14. The [fork base record](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/kokkos/src/fortran_iface/WW3_BASE)
  pins this source for `--ww3-noaa`.
- (v) [MetOcean WW3 `7.14.mos-92e2cf6`, the project reference](https://github.com/metocean/WW3/tree/92e2cf66af6e15ae80eb12562f2b05d4a2d75df5)
  is timed with [`switch_lab_mpi`](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/switches/switch_lab_mpi).
- (v) The [strict serial CUDA replay](https://github.com/h0ffmann/ww3-gpu/blob/642547e/docs/log/2026-12-05-strict-cuda-serial-replay.md)
  records byte comparisons at an earlier revision. The timing run has its own output checks below.

## Reproduce

From ww3-gpu at `be2ead5`, with the pinned submodules checked out:

```bash
export WW3GPU_RUNS=/tmp/ww3-public-speedup-be2ead5
export WW3GPU_SWITCH=switch_lab_ompg WW3GPU_GPU_CONFIRMED=1
export WW3GPU_PERF_REF_SWITCH=switch_lab_mpi WW3GPU_PERF_REF_MPI_RANKS=24
for backend in gpu cpu; do
  bash scripts/ww3-gpu.sh --ww3-gpu full --"$backend" \
    --kokkos SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT --repeat 3
done
for run in 1 2 3; do
  WW3GPU_RUNS="$WW3GPU_RUNS/noaa-$run" bash scripts/ww3-gpu.sh --ww3-noaa full --cpu
done
```

The Kokkos runs write `perf.tsv` in their backend's case directory. These capture the raw
times, MetOcean reference and process settings. The NOAA runs each write
`ww3-noaa-full/ww3_shel.wall` in their own run directory.

Regenerate the chart from the [timing data](../site/data/full-model-timing.tsv) with Python
and Matplotlib from the repository root.

```bash
python3 scripts/full_model_timing_plot.py
```
