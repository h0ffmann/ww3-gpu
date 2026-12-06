# Strict resident propagation parity

6 December 2026. Related work is [WFIP-0003](../WFIPs/WFIP-0003-kokkos-regtest-matrix.md) and #400.

## Question

Do the regular-grid propagation paths match the Fortran byte for byte in the
resident serial ST4/NL1 lab selection?

## What was done

(v) WW3 compared the Fortran and Kokkos paths of the same executable. On the
Intel Core i9-14900, the Kokkos OpenMP backend used one thread per model run
and CTest scheduled up to two entries at once. The run started from merged
`main` at `bd3d879`, with WW3 `cd057c92` and Pratico `5da5237`.
The batch had a 110-minute timeout with a 60-second termination grace.
The fresh CMake cache recorded `WW3GPU_STRICT:BOOL=ON`.

```bash
WW3GPU_KOKKOS=resident WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
  timeout --kill-after=60s 110m just ww3-gpu-matrix 2 serial
```

(v) The [RTX 4090 replay](2026-12-06-resident-cuda-validation.md) ran the same
selection on `f31d181` with the same WW3 pin.

```bash
WW3GPU_KOKKOS=resident WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix-cuda 1 serial
```

(v) Comparing `f31d181` with `bd3d879` under `kokkos/src`, `switches`,
`regtests`, `WW3` and `picasso` found one change, the selection count fixture
in `regtests/cmake/count.cmake`.

## Result

(v) Both batches passed all 11 CTest checks, including seven model pairs
each. The NetCDF diagnostic recorded six passes and one entry with no
comparable NetCDF output on each backend.

| Kokkos backend | Model pairs passed | Strict file differences | Batch wall time |
|---|---:|---:|---:|
| OpenMP on Core i9-14900 | 7 of 7 | 0 of 190 | 1,205.71 s |
| CUDA on RTX 4090 | 7 of 7 | 0 of 190 | 1,215.12 s |

(v) The two matrix summaries recorded the same comparisons and counters.

| Entry | WW3 case | Strict file differences per backend | XYP3 counter | KTP3 counter |
|---|---|---:|---:|---:|
| 001 | `ww3_tp2.6` | 0/36 | 0 | 0 |
| 002 | `ww3_tp2.6` ASCII | 0/38 | 0 | 0 |
| 003 | `ww3_tp2.15` default | 0/23 | 34,560 | 13,248 |
| 004 | `ww3_tp2.15` Adriatic 5 km | 0/23 | 34,560 | 263,040 |
| 005 | `ww3_tp2.15` with `input_const` | 0/23 | 34,560 | 13,248 |
| 006 | `ww3_tp2.15` with `input_rho` | 0/25 | 34,560 | 13,248 |
| 007 | `ww3_ts2` | 0/22 | 115,200 | 0 |

(v) The `kokkos_parts` column of the matrix summary records positive XYP3
counts in entries 003 to 007 and positive KTP3 counts in entries 003 to 006.
Entries 001 and 002 ran unstructured propagation. The four `ww3_tp2.15`
variants (003 to 006) enable both spatial sweeps and refraction in their
grid inputs. At WW3 `cd057c92`, `w3kokkos_prop3md.F90:282` passes the sweep
flags and `:635` passes the refraction flag. In the Kokkos code,
`prop_xyp3.hpp:563` calls `W3QCK3` for each enabled sweep, and
`prop_ktp3.hpp:373` and `:378` call `W3QCK1` when refraction is enabled.
These branch checks establish execution of the two inner routines from
their parent counters.

## What it changes

(v) `just port-score` counts four more routines, `W3XYP3`, `W3KTP3`, `W3QCK3`
and `W3QCK1`. The total rises from 18 routines and 93.2 % to 22 routines and
98.6 % of the self time in the committed single-core profile
(`just profile-case full`). The verdict covers the resident serial lab
selection. MPI parity and the wavenumber-shift branch remain pending ⚠.

**Update, 6 December 2026 (v).** Merged `main` independently credited four
ST1 routines in #422. Regenerating the ledger with both sets of evidence
gives 26 routines and 98.6 % of the profiled self time.
