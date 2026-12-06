# Resident CUDA partition output uses the rank's sea-point map

6 December 2026, RTX 4090, WW3 `cd057c92`. This replay follows
[WFIP-0003](../WFIPs/WFIP-0003-kokkos-regtest-matrix.md) and #418.

(v) Section 6 of Fortran `W3OUTG` calls `INIT_GET_ISEA` before testing
`MAPSTA` at each point (`model/src/w3iogomd.F90:2268-2281`). Its Kokkos
caller passes the rank map to the main field call immediately before the
partition call (`model/src/w3kokkos_outgmd.F90:259-305`). The partition
shim had left both map parameters at zero, so its lookup used ISEA zero
instead of a valid sea point. It now reuses the field call's mapping
for the same grid. A stand-alone call covering all sea points uses the
identity map.

(v) Entry 020 of the single-rank MPI resident matrix went from 8/34
files different to 0/34 with the mapping fix. The repeated Fortran
comparison before the fix was 0/34. CUDA ran the partition and field
output kernels 219 times each in the passing replay. The source-term
counter was zero. The replay used the stock strict comparison.

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 1 mpi \
  -R '^(selection:count$|020:)'
```

The separate restart-spectrum difference originally seen in entry 021
remains under investigation ⚠.
