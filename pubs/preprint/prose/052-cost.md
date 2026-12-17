# The cost of adding an RTX 4090

We compared Kokkos OpenMP and hybrid Kokkos CUDA on the same i9-14900
with 32 logical CPUs. Both runs keep the Fortran driver on the CPU.
The RTX 4090 executes the selected CUDA kernels. The forecast uses a
241 × 41 grid and 10 m/s wind. Strict regression tests remain pending ⚠.

The [24-hour run](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/notebooks/executed/local-24h-32vcpu/summary.tsv)
used driver revision `159f6949`. The [seven-day run](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/notebooks/executed/local-seven-day/summary.tsv)
used `9c28e92f`. NOAA used 32 OpenMP threads (`c0eacbc4`), MetOcean used
32 MPI ranks (`92e2cf66`) and Kokkos used 32 host threads (`cd057c92`).
Only MetOcean and CUDA ran for seven days. NOAA was faster than MetOcean
at 24 hours. The seven-day ratio therefore cannot quantify a change in
speedup relative to NOAA. MetOcean grid bytes differed at both horizons.

| Horizon and wind | NOAA | MetOcean | Kokkos CPU | Kokkos CUDA |
|---|---:|---:|---:|---:|
| 24 h, 10 m/s | 65.151 | 108.730 | 31.180 | 5.560 |
| 168 h, 10 m/s | n/a | 219.885 | n/a | 25.085 |

Table: Median wall time in seconds for three 24-hour runs and ten seven-day runs per runtime (v). {#tbl:forecast}

In the [24-hour notebook](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/notebooks/executed/local-24h-32vcpu/24h-32vcpu-analysis.ipynb), hybrid CUDA ran 5.61× as fast as
Kokkos OpenMP (31.180/5.560) and 11.72× as fast as NOAA Fortran
(65.151/5.560). Their native grids matched CUDA. The seven-day ratio of 8.77× uses
MetOcean, whose native grid differed. It cannot establish equivalent-output
savings. The same executable's Fortran and CUDA grids agreed (v).

![Wall time for a 24-hour forecast. Circles show three repeats per runtime. Diamonds mark medians.](figures/24h-wall-time.pdf){#fig:daywall width=73%}

![Seven-day forecasts. Thin strokes show ten repeats per runtime. The thick line shows the arithmetic mean. The timing table reports medians.](figures/seven-day-timing.pdf){#fig:weektiming width=100%}

## Capital and memory

The [price snapshot](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/pubs/preprint/methodology-sample/brazil-kabum-price-snapshot.tsv)
combines December 2026 CPU and 16 GB RAM offers (R$2,999.99 and R$2,508.75)
with a May 2025 GPU offer (R$12,399.90). The modeled subtotal rises from
R$5,508.74 to R$17,908.64. These prices were observed on different dates.

For equal utilization and repeated serial forecasts, capital per unit
throughput is proportional to component price times median runtime.
The estimated reduction is $1-(17908.64/5508.74)(t_{GPU}/t_{CPU})$.
For the 24-hour notebook at 10 m/s, the estimate is 42.0% against Kokkos
OpenMP, the fastest CPU runtime, and 72.3% against NOAA Fortran (v).
A fixed four-cycle schedule may leave capacity idle. No reduction in bills
or payback period follows. Other parts, power, cooling and operations are excluded.

Sampled peak summed job resident memory in the 24-hour runs was
335.6 MiB for NOAA, 4,725.9 for MetOcean (one timed repeat sampled),
1,470.3 for Kokkos CPU and 566.2 for CUDA on the host. Seven-day peaks
were 4,727.9 and 563.3 MiB for MetOcean and CUDA. Model GPU memory peaked
at 1,576 MiB in both forecasts. Sums can count shared pages twice and
sampling can miss peaks.
The common 16 GB allowance is a pricing assumption. Smaller memory
configurations were not benchmarked. Recompute with
`python3 pubs/preprint/component_cost.py` and see the
[measurement records](https://github.com/h0ffmann/ww3-gpu/tree/caefbd3/notebooks/executed).

## How much of the forecast ran on the GPU?

In three separate Nsight Systems replays per horizon, the median fraction
of elapsed time with GPU activity was 78.06% for 24 hours and 78.69% for
seven days (v). The [profiling procedure](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/docs/log/2026-12-17-forecast-runtime-study.md)
counts overlapping kernels, transfers and memory sets once. Thermal stops
led us to restrict these diagnostics to logical CPUs 16 through 31.
They cannot partition the 32-thread headline times. The remaining intervals
include waits and I/O. CPU work can overlap GPU activity.

The seven-day [kernel traces](https://github.com/h0ffmann/ww3-gpu/blob/caefbd3/docs/log/2026-12-17-kernel-times.tsv)
recorded 2,191 launches per replay. The median sum of kernel durations
was 22.460 s (v). Spatial propagation accounted for 58.3% to 58.6% of that
sum. Overlap prevents interpreting the sum as elapsed forecast time.

## Pure CUDA kernel measurements

(v) We timed the generated `SET_IOBPA_PDLIB` boundary loop on the RTX 4090.
Nsight Systems measured **1.070 µs** per launch for the Fortran-derived
source and **1.152 µs** for the Kokkos-derived source. Separate synchronized
host calls took 4.675 and 4.484 µs, respectively. Each value is the median
of three process means, each over 20 calls after three warmups. The
[driver and measurements](https://github.com/h0ffmann/ww3-gpu/blob/f07af2c/CUDA.md#rtx-4090-boundary-timings)
exclude allocation and copies. Nsight Compute counters were unavailable.

Both archives use the same mask. The two generated kernels returned
identical bytes for all 9,881 flags. Every flag was zero, so this input
leaves the active branch untested. None of the six forecast profiles
recorded this kernel. A separate byte comparison matched all 13 archived
Kokkos CUDA grids and six profiled grids to the corresponding Fortran
output from the same executable. These are hybrid forecast results.
Neither generated source produced a standalone forecast.
