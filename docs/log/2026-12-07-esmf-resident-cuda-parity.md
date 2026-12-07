# Strict ESMF resident CUDA replays

7 December 2026, Codex. [PR #447](https://github.com/h0ffmann/ww3-gpu/pull/447).

## Question

Do the coupled ESMF cases 077 and 078 match the Fortran reference?

## What was done

Use the [staged ESMF driver and 2021 inputs](2026-12-06-resident-cuda-validation.md#esmf-coupled-replay-startup-7-december).

```bash
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
# Use the staged ESMF driver and 2021 input described in the startup record.
ctest --test-dir "$matrix" -j 2 -FA '.*' \
  -R '^(07[78]:|record:summary$)' --output-on-failure
cut -f1-13 "$matrix"/rows/{77,78}.tsv
rg 'Warning:' "$matrix"/logs/{77,78}.test_comp.{FK,FG}.log
```

## Result

(v) Entries 077 and 078 passed strict `test.comp` at ww3-gpu
`84c0efc` and WW3 `cd057c92` with the staged ESMF 8.9.0 driver
and the corrected clock and field dictionary described in the
startup record. Each comparison matched 32 of 33 files directly.
The remaining file, `PET0.ESMF_LogFile`, also differed between
the two Fortran runs. The matrix recorded one Fortran self
difference and zero remaining CUDA differences per case. Both
cases passed `nccmp-tol` and exercised the resident source-term
and propagation kernels.

(v) The two-job replay used one MPI rank and one OpenMP thread per
case. The shared RTX 4090 trace peaked at 51 °C.

## What it changes

The coupled parity evidence covers entries 077 and 078. The high-resolution entries 081 and 082 are pending ⚠.
