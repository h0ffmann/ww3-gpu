# Local 24-hour benchmark with 32 vCPUs

This rerun uses the same 241 × 41 case, forecast horizon, uniform wind and
NOAA commit as the earlier four-efficiency-core run. NOAA reports 32
OpenMP threads in its model logs. The MetOcean timing uses 32 MPI ranks,
and the Kokkos host configuration requests 32 OpenMP threads. CUDA uses
one NVIDIA GeForce RTX 4090. The compilation job limit is independent
of those model allocations.

- [Complete live execution](24h-32vcpu-live.ipynb)
- [Timing, CPU allocation and exact output checks](24h-32vcpu-analysis.ipynb)
- [Temperature and memory analysis](24h-32vcpu-telemetry.ipynb)
- [Sample counts and peaks for short CUDA repeats](cuda-telemetry-peaks.csv)
