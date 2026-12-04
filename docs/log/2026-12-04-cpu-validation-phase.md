# CPU validation phase: the merged port replayed against the Fortran

2026-12-04. The owner called the validation phase for the CPU ("Yes - CPU validation now")
on `main` `7fd4135` (`WW3@41dccdfb`), this workstation (i9, 32 threads, OpenMP backend),
with `WW_KOKKOS_VA_POISON=1` as every `ww3-gpu.sh` run has. No `--gpu` run and no CUDA
execution: those stay supervised (the GPU rule). Machine: `uname -a` Linux 7.0.0-44 x86_64.

## Runs and verdicts

| Command | Verdict | Evidence |
|---|---|---|
| `just smoke-ww3-gpu` (ww3_ts1) | PASS | every model file but the NetCDF byte-identical to `--ww3-noaa`; `nccmp-tol` PASS (1 judged, 25 unlisted) |
| `just full-ww3-gpu` (bench_small) | PASS on bytes | same wording: byte-identical to `--ww3-noaa` |
| `just ww3-gpu-matrix 8 all` (310 entries) | in flight | first 92 results below ⚠ |

Wall times, one run each, `full`: `--ww3-noaa` 26.63 s; `--ww3-gpu --cpu` with the
Kokkos SNL1 on 111.72 s; with `WW_KOKKOS_SNL1=0` in the same executable 26.72 s. On
`smoke`: 6.03 / 5.32 / 5.10 s. The OpenMP-host `full` case is ~4.2x slower with the port
than the Fortran of the same executable: parity holds, speed does not, on this backend and
this grid. Recorded as a defect of the runtime for a separate change (AGENTS.md, "Speed is
the goal"), not fixed here: nothing in this session touches translated arithmetic.

## The matrix failures so far are the port's own banner lines

Entries 10-16 and 85-92 (all `MPI`-switch entries and `mww3_test_08`) failed `WW3GPU_STRICT`
with 1-3 files different, `nccmp-tol` PASS, `ww3_self` 0, `kokkos_spectra` > 0. The differing
file is always a diagnostic unit (`fort.20` in `ww3_shel`, `fort.50/51/52` in `ww3_multi`):
`diff work_F vs work_K` shows only the wiring banner lines - the parts line of section 8
(`... SNL1=F ... (0 of 19 on Kokkos)` versus `... SNL1=K ... (1 of 19 on Kokkos)`) and the
older `Kokkos DIA (W3SNL1) enabled.` line the K run prints and the F run does not. No model
field differs. Every strict entry that differs this way fails, because the two Fortran runs
agree on those files (they both print `0 of 19`), so the `ww3_self` excuse cannot apply.

Open for the owner (a comparison-gate change is human-reviewed by rule, and silencing a
banner the `log.ww3` line is meant to carry is a behaviour change):

- route the two banner lines to a file the matrix does not compare, or
- teach `test.comp` the banner: a file whose every differing line matches the known
  `Kokkos parts (...)` / `Kokkos DIA ... enabled.` texts is recorded as `port_banner`,
  not as a difference, or
- keep failing these entries until the validation phase also replays the parts-off pair.

No `ports.tsv` row moved to `regtested` in this change: the matrix verdict is not complete
and the banner question is open. The `regtested` column of the rows this phase will flip
stays `no: postponed (ADR-0016)` until a merged entry shows `test.comp` 0 differing files
with the banner question settled.
