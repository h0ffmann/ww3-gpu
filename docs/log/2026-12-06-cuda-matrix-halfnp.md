# Resident CUDA matrix case 070 uses one MPI rank

6 December 2026, RTX 4090, WW3 `cd057c92`.

(v) WW3's matrix sets `halfnp=np/2` for the half-rank UFS replay
(`regtests/bin/matrix.base:2162-2163`). The CTest driver now expands the
token and builds the CUDA launcher for the expanded rank count.

(v) Case 070 ran on one rank and matched all 30 files with the stock
strict comparison. The tolerance check also passed. The GPU peaked at
42 °C. The replay includes the partition-direction change from #440.

```bash
PRTE_MCA_hwloc_default_binding_policy=none \
  WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=2 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 1 mpi \
  -R '^(selection:count$|070:)'
```
