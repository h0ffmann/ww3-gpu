# ST4 serial regtests on resident CUDA

6 December 2026. This run completes the serial selection in
[WFIP-0003](../WFIPs/WFIP-0003-kokkos-regtest-matrix.md) used in the
[earlier batches](2026-12-06-serial-matrix-and-cuda-resident-batches.md).

## Run and verdict

(v) The run used ww3-gpu `f31d181`, WW3 `cd057c92`, an Intel Core i9-14900,
and an NVIDIA GeForce RTX 4090. CTest ran one case at a time with strict
comparison. The following command reproduces the run.

```bash
WW3GPU_KOKKOS=resident WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix-cuda 1 serial
```

(v) All seven cases and all four CTest fixtures and checks passed. In
`build/ww3-gpu-matrix-cuda-serial-kokkos-resident-lab/summary.tsv`,
`test.comp` reports zero differences across 190 file comparisons. The
NetCDF comparator passed on six cases and was inapplicable to `ww3_ts2`.

(v) The 5 km Adriatic case, `004:ww3_tp2.15:default`, was the longest
CTest entry at 512.57 seconds. Its row records zero differences across
23 file comparisons and 137,000 spectra processed by the fused CUDA
source-term routine `W3SRCE`. The counter was positive on five of the
seven entries. The two `ww3_tp2.6` entries recorded zero `W3SRCE` work.
CTest ran the cases in matrix order.

## GPU temperature

(v) On the RTX 4090, the GPU sensor ranged from 39 to 48 °C across 604
samples. A local watchdog sampled the sensor about every two seconds
with `nvidia-smi -i 0 --query-gpu=temperature.gpu --format=csv,noheader,nounits`.
It was configured to stop the run at 78 °C or on a failed query. It did
not trigger.

MPI coverage is pending ⚠.
