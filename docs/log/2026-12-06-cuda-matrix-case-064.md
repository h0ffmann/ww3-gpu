# Resident CUDA case 064 passes with lab input

6 December 2026, RTX 4090, WW3 `cd057c92`, ww3-gpu `ebb3b9d`.

(v) With the lab switch overlay, `ww3_shel` skips the eight ice and mud
input records (`model/src/ww3_shel.F90:655-681`). The upstream
`input_oasacm3/ww3_shel.inp` supplies all eight with both flags false.
The lab replay removed those records from the staged input shared by
Fortran and CUDA. The original-switch diagnostic ran Fortran, but the
resident CUDA source-term routine refused its switch configuration.

(v) With the staged lab input, strict `test.comp` gave 0/23 and
`nccmp-tol` passed. The resident source-term routine processed 220080
spectra. GPU temperature peaked at 41 °C. The replay covers the standalone
`OASACM3` entry at one rank.

```bash
export WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=2
export WW3GPU_CUDA_DEVICES=0 WW3GPU_OMP_THREADS=1
export PRTE_MCA_hwloc_default_binding_policy=none
just ww3-gpu-matrix-cuda 1 mpi -R '^setup:'
matrix="$PWD/build/ww3-gpu-matrix-cuda-mpi-resident"
input="$matrix/regtests/ww3_tp2.14/input_oasacm3/ww3_shel.inp"
sed -i -E '/^[[:space:]]*F[[:space:]]+F[[:space:]]+(Ice parameter [1-5]|Mud parameter [1-3])[[:space:]]*$/d' "$input"
nix develop ./picasso/labs/pratico#cuda --command \
  ctest --test-dir "$matrix" -j 1 -R '^(064:|record:summary$)' \
  -FA '.*' --output-on-failure
```
