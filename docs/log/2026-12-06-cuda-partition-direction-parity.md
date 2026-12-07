# Resident CUDA partition direction matches Fortran in case 069

6 December 2026, RTX 4090, WW3 `cd057c92`, ww3-gpu base `57f2088`.

(v) `PTMEAN` uses single-precision `ATAN2` for both partition directions
(`model/src/w3partmd.F90:1499,1506`). The resident CUDA implementation
now uses the existing host-compatible `atan2f` wrapper for both calls.

(v) The original case 069 run differed in two of 30 files. The Fortran
repeat matched all 30 files. With the sea-point map fix already in
`57f2088`, the NetCDF differences were confined to the partition directions
`pdir0`, `pdir1`, and `pdir2`. With the `atan2f` change, strict
`test.comp` reports 0/30 files different and `nccmp-tol` reports PASS.
The resident partition kernel ran eight times in the passing replay.

```bash
PRTE_MCA_hwloc_default_binding_policy=none \
  WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 1 mpi \
  -R '^(selection:count$|069:)'
```

(v) Follow-up replays on `dc49df1` passed strict comparison for cases
071 (0/30 files different) and 072 (0/29). Both passed `nccmp-tol`.
The two-worker run peaked at 43 °C on the RTX 4090.

```bash
PRTE_MCA_hwloc_default_binding_policy=none \
  WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 2 mpi \
  -R '^(selection:count$|(071|072):)'
```
