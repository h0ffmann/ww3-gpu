# Resident CUDA replay status, 7 December 2026

## UFS strict comparisons

(v) The repeat on ww3-gpu `473dd0b` and WW3 `cd057c92` finished
for entries 073, 074 and 075. Each had two differences across 30
files. The second Fortran run matched the first across all 30 files
for each entry. The differences were in `out_grd.glo_1deg` and
`ww3_ounf_glo_1deg/ww3.202104.nc`. All three passed the
`nccmp-tol` diagnostic and failed strict `test.comp`.

```bash
# At ww3-gpu 473dd0b with the pinned toolchain and staged inputs.
PRTE_MCA_hwloc_default_binding_policy=none \
  WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 2 mpi \
  -R '^(selection:count$|(073|074|075):)'
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
rg 'Warning:' "$matrix"/logs/{73,74,75}.test_comp.FK.log
cut -f1-10 "$matrix"/rows/{73,74,75}.tsv
```

(v) The newer replays on `511a2e0` already passed strict parity for
all three entries. Their commands and results are in the
[resident CUDA validation log](2026-12-06-resident-cuda-validation.md#strict-ufs-replays-of-entries-073-and-076-7-december).

## Full-duration references

(v) At the 10:48 check on 7 December, São Paulo time, the four
high-resolution cases and the separate four-thread replay of 080
were still running their Fortran references. Strict comparisons
are pending ⚠. The temperature monitor's last sample was 37 °C
on GPU 0 of the RTX 4090. To check the reference stage and the
current device temperature on the run host, use:

```bash
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
tail -n 2 "$matrix"/regtests/ww3_ufs1.2/work_F_*/log.mww3
nvidia-smi -i 0 --query-gpu=temperature.gpu --format=csv,noheader
```
