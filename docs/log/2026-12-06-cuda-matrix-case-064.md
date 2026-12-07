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

## Follow-up cases 053 to 055

(v) At ww3-gpu `8b8200a`, the same staged-input adjustment applied to
`ww3_tic1.1/input_IC3NL/ww3_shel.inp`, where all eight flags are false.
Cases 053, 054, and 055 each passed strict `test.comp` with 0/40 files
different. Each ran the resident horizontal propagation kernel on 34560
spectra and ran the field output kernel 33 times. The source-term count
was zero. These cases produced no NetCDF tolerance verdict. The GPU
peaked at 39 °C with three workers.

Use the commands above with `WW3GPU_MPI_RANKS=1`,
`input="$matrix/regtests/ww3_tic1.1/input_IC3NL/ww3_shel.inp"`, and
`-j 3 -R '^(05[3-5]:|record:summary$)'` for the final CTest invocation.

## Coupled case 062 stops at startup

(v) The coupled replay of case 062 used ww3-gpu `511a2e0` with a
diagnostic launcher and WW3 `cd057c92`. The staged archiver operation
allowed OASIS and the toy model to build. The launcher assigned one
MPI rank to WW3 and one to the CPU-only toy model. WW3's runner removes
the staged NetCDF files before launch
(`regtests/bin/run_cmake_test:561-569`), so the launcher restored them
before starting the two programs.

(v) Both ranks initialized OASIS, and the toy model read its grid.
A debugger backtrace showed that WW3 then called
`MPI_COMM_SPLIT_TYPE(MPI_COMM_WORLD, ...)` at
`model/src/w3initmd.F90:764-765`. At the same time the toy rank waited
in the OASIS `MPI_Barrier` from `oasis_enddef`. The split spans both
programs even when Fortran is selected in the Kokkos-enabled
executable. The stalled replay was stopped before comparison.

```bash
gdb -nx -batch -p "$ww3_pid" -ex 'bt 14' -ex detach
gdb -nx -batch -p "$toy_pid" -ex 'bt 14' -ex detach
```
