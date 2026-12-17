# The cost of adding an RTX 4090

The original forecast compared two changes together, from NOAA Fortran to
Kokkos and from CPU to hybrid execution. To assess the GPU purchase, we also
compare Kokkos OpenMP and Kokkos CUDA on the same i9-14900 host. The CPU
still runs the Fortran driver. All runs below use 32 logical CPUs and a
241 × 41 grid. Entries are median model seconds over three runs for 24 hours
and ten for seven days (v). Strict regression tests at these revisions remain
pending ⚠.

| Horizon and wind | NOAA | MetOcean | Kokkos CPU | Kokkos CUDA |
|---|---:|---:|---:|---:|
| 24 h, 8 m/s | 75.020 | 136.990 | 42.630 | 6.020 |
| 24 h, 10 m/s | 65.151 | 108.730 | 31.180 | 5.560 |
| 168 h, 10 m/s | n/a | 219.885 | n/a | 25.085 |

The [first case](https://github.com/h0ffmann/ww3-gpu/blob/main/docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md)
gave 12.46× against NOAA. In the [later runs](https://github.com/h0ffmann/ww3-gpu/blob/main/notebooks/speedups.ipynb)
the 24-hour ratios were 11.72× against NOAA and 5.61× against Kokkos CPU.
Their native grids matched CUDA. The seven-day ratio of 8.77× uses
MetOcean, whose native grid differed. It cannot establish equivalent-output
savings. The same executable's Fortran and CUDA grids agreed (v).

## Capital and memory

The [price snapshot](https://github.com/h0ffmann/ww3-gpu/blob/main/pubs/preprint/methodology-sample/brazil-kabum-price-snapshot.tsv)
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

Sampled peak summed job resident memory in the later 24-hour runs was
335.6 MiB for NOAA, 4,725.9 for MetOcean (one timed repeat sampled),
1,470.3 for Kokkos CPU and 566.2 for CUDA on the host. Seven-day peaks
were 4,727.9 and 563.3 MiB for MetOcean and CUDA. Model GPU memory peaked
at 1,576 MiB in both later cases. Sums can count shared pages twice and
sampling can miss peaks. The original run lacks these measurements.
The common 16 GB allowance is a pricing assumption. Smaller memory
configurations were not benchmarked. Recompute with
`python3 pubs/preprint/component_cost.py` and see the
[measurement records](https://github.com/h0ffmann/ww3-gpu/tree/main/notebooks/executed).
