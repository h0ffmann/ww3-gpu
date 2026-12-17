# Full-case CUDA run and limits {#sec:limits}

On 5 December 2026, ww3-gpu at `be2ead5` ran the `full` case on an Intel Core
i9-14900 and an NVIDIA GeForce RTX 4090 (v). The Fortran driver ran on the host.
Kokkos CUDA ran batched source integration and propagation with the spectrum resident
on the device. It also computed significant wave height on the device. We measured
the wall time of `ww3_shel` and took the median of three runs per build [@fullmodeltiming].

Resident CUDA took 2.29 s and Kokkos OpenMP took 13.89 s on the shared workstation.
MetOcean WW3 7.14.mos Fortran with 24 MPI ranks took 58.32 s in the CUDA comparison,
giving a runtime ratio of 25.47 (v). The ratio applies to the tested builds, hardware
and workload. The pinned NOAA WW3 7.14 Fortran OpenMP build took 27.75 s, giving a
separate CUDA runtime ratio of 12.12 (v).
The result leaves the operational forecast speed-up and the contribution of each
optimization open ⚠ [@fullmodeltiming].

The following forecast experiment uses a different grid and parallel configuration.
