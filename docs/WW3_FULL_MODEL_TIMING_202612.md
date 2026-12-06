# WAVEWATCH III 7.14 full-model timing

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
