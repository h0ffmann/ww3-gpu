# Resident CUDA MPI replays

7 December 2026. Follow-up to PRs #433, #441 and #445.

## Question

Can the resident CUDA matrix complete the cases that previously stopped during
build or coupled startup, and which cases still prevent a full strict pass?

## What was done

Ran the cases on the RTX 4090 with one MPI rank and one OpenMP thread per
case. The ordinary MPI replays used ww3-gpu `511a2e0` and WW3 `cd057c92`.
The ESMF replays used ww3-gpu `84c0efc`, the same WW3 pin, and ESMF 8.9.0
with the historical cap driver staged as in PR #445 (v, run logs and pins).
From the configured and staged build in the CUDA shell:

```bash
ctest --test-dir build/ww3-gpu-matrix-cuda-mpi-resident \
  -j 1 -FA '.*' -R '^013:' --output-on-failure
ctest --test-dir build/ww3-gpu-matrix-cuda-mpi-resident \
  -j 2 -FA '.*' -R '^(032|038):' --output-on-failure
ctest --test-dir build/ww3-gpu-matrix-cuda-mpi-resident \
  -j 2 -FA '.*' -R '^(07[78]:|record:summary$)' --output-on-failure
```

## Result

- Case 013 passed with `test.comp=0/25` and `nccmp-tol=PASS` (v, CTest
  verdict and row 13).
- Case 038 passed with `test.comp=0/44` and `nccmp-tol=PASS` (v, CTest
  verdict and row 38).
- ESMF cases 077 and 078 each passed with `test.comp=0/33`,
  `nccmp-tol=PASS` and `ww3_self=1/33`. The Fortran repeat reproduced the
  difference in `PET0.ESMF_LogFile` for each case (v, CTest verdicts and
  rows 77 and 78).
- Case 032 stopped in SCRIP integration in both legs, with the same
  `num_subseg exceeded limit` message, grid 1, cell 1625, edge 2 and
  remaining segment fraction (v, the Fortran and CUDA logs). The runs
  produced no file comparison.
- Cases 021 and 035 remain strict failures (v, CTest and comparator logs).
  Both show missing peak-frequency values at the same composite grid
  cells and time steps (v, compared the NetCDF masks).

The monitored GPU temperature peaked at 38 °C during the case 013 run and
51 °C during the ESMF pair (v, maximum of the watchdog samples from
`nvidia-smi --query-gpu=temperature.gpu --format=csv,noheader`).

### Original bottom-friction and ice switches

Replayed cases 049–052 and 056–061 with their original switches and
inputs, one MPI rank and one OpenMP thread per case on the RTX 4090
(v, staged switch files and run logs). The standard resident matrix
overlays lab source terms. In the isolated replay, the generated
`switch_*_KOKKOS` files instead used the original switch words plus
`KOKKOS`. The strict resident flags were unchanged. Run from the
configured CUDA shell after staging the corresponding entries in the
CTest manifest:

```bash
# Manifest containing cases 049 and 056.
ctest --test-dir "$out" -j 2 --output-on-failure
# Manifest containing cases 050–052 and 057–061.
ctest --test-dir "$out" -j 3 --output-on-failure
```

All ten Fortran legs completed. Each CUDA leg stopped in `W3INIT` because
`WW_KOKKOS_SRCE=1` requires `ST4` and `NL1`, while the original switches
use `ST0` and `NL0` (v, per-case CTest rows and CUDA logs). The runs did
not reach file comparison. The three-job batch peaked at 38 °C (v,
maximum of the watchdog temperature samples).

## What it changes

The four passes close their earlier build or coupled startup failures at the
recorded pins. Full resident MPI validation remains pending. The ESMF cases
081 and 082 and the MPI cases 079 and 080 were still running when this
entry was written (v, process and CTest logs).
