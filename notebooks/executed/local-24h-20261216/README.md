# Local 24-hour WW3 comparison

This folder records a benchmark on the local Intel Core i9-14900 and NVIDIA
GeForce RTX 4090 workstation. The driver generates one 24-hour
quarter-degree case and selects NOAA Fortran, MetOcean Fortran, resident
Kokkos OpenMP and resident Kokkos CUDA.

[Open the executed progress notebook](24h-workstation-progress.ipynb) for
the measured timings, byte comparisons and telemetry available so far.

## Completed notebooks

- [Live Papermill execution](24h-workstation-live-run.ipynb) preserves the run's model logs and figures.
- [Polars analysis and byte comparisons](24h-workstation-executed.ipynb) uses the same measured output files.
- [Memory and temperature](24h-workstation-telemetry.ipynb) shows the full sampled trace and per-runtime peaks.

See the [four timing arms](members.tsv), [byte verdicts](grid-validation.tsv)
and [run metadata](notebook-host.json).

## Why the CUDA ratio differs from the historical result

The 80.64× ratio uses the four-efficiency-core NOAA baseline measured in
this supervised run. The RTX 4090 median changed from 6.020 s in the
historical run to 5.840 s here. The NOAA median rose from 75.020 s with
32 OpenMP threads to 470.921 s with four threads pinned to CPU IDs 16–19
(v, saved timing tables and host record). Each NOAA run printed
`OMP threading enabled. Number of threads:   4` in its model log (v). The newer run also uses a
different NOAA revision and 10 m/s uniform wind. The historical member
used 8 m/s. These observations cannot isolate how much of the CPU time
change comes from affinity, forcing or revision.

Reproduce the ratios directly from the two recorded timing tables.

~~~sh
for input in docs/data/ww3_quarter_degree_24h_spot_20261206.tsv \
  notebooks/executed/local-24h-20261216/summary.tsv; do
  awk -F '\t' '$1=="NOAA Fortran"{cpu=$3} $1=="Kokkos CUDA resident"{gpu=$3}
    END {printf "%s: %.3f / %.3f = %.2fx\n", FILENAME, cpu, gpu, cpu/gpu}' "$input"
done
~~~

## Reproduce the launcher

Install the notebook dependencies and the 1.0.0rc1 Python binding in an isolated
environment. Use the source revision and submodule pins captured in the run
records. On this host, the first build exceeded the CPU package stop limit.
Its abandoned trace is in [stopped-build-telemetry.csv](stopped-build-telemetry.csv).
The retry used CPU IDs 16 to 19, which were efficiency cores on this host.
Select the CPUs and GPU allocated for your own run.

~~~sh
export CUDA_VISIBLE_DEVICES=0
out=build/notebooks/24h-quarter-degree/local-supervised
python notebooks/executed/local-24h-20261216/sample-host.py "$out" \
  taskset -c 16-19 papermill notebooks/24h-quarter-degree-benchmark.ipynb \
  "$out/executed-local-24h.ipynb" -k python3 \
  -p RUN_BENCHMARK True -p USE_CUDA True -p COMPARE_BASELINES True \
  -p THREADS 4 -p MEMBERS 1 -p REPEATS 3 --log-output
~~~

The host-specific sampler reads the CPU package sensor, Linux memory
accounting, the launched process tree and NVIDIA GPU telemetry. It samples
outside the model timing code and stops the job if the CPU package reaches
90 °C or the GPU reaches 78 °C. These are run settings, not hardware
specifications. See the [notebook safety review](../../SAFETY.md).
