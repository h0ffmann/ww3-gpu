# Workstation seven-day benchmark at 32 vCPUs

The case simulates 168 hours. The timed arms are MetOcean Fortran with
32 MPI ranks and Kokkos CUDA on one NVIDIA RTX 4090. MetOcean was
selected from the earlier 24-hour Fortran measurements. The launcher
also runs Fortran validation references outside the published timing
samples. The worker configuration and exact source revisions are in
the run records.

- [Live execution](7d-workstation-live-run.ipynb)
- [Analysis with completed cells](7d-workstation-executed.ipynb)
- [CPU allocation](runtime-allocation.csv)
- [GPU memory, clock, power, and temperature peaks](cuda-telemetry-peaks.csv)
- [BRL rental projection](gpu-rental-projection-brl.csv)

The higher-frequency trace records CUDA process samples with a 200 ms
target interval. Device readings can include other GPU activity.
