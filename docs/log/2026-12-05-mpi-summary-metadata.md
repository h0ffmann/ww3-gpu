# MPI matrix summary metadata

2026-12-05, agent, #330 (MPI-42). Baseline: `6c55203`, `WW3@30cd0999` (v, `git rev-parse HEAD` and `git ls-tree HEAD WW3`).

## What the summary records

`summary.tsv` keeps its row columns unchanged. Its comment header records the selected backend, MPI rank count, switch filter, and Kokkos routines or parts. It now also records the `WW_KOKKOS_XYP3_DEVICE_MPI` value and the inherited `CUDA_VISIBLE_DEVICES` and `WW_KOKKOS_DEVICE_ID` values (v, `regtests/cmake/summary.cmake`). An unset variable is written as `unset`; an explicitly empty value is written as `empty`. Old fixture configs need no new CMake variables because the summary reads these settings from its process environment and provides both defaults (v, `regtests/cmake/selftest.cmake`).

These lines record configuration at the CTest summary process. For CUDA MPI, the runner maps each visible-device list element to a local rank and sets `WW_KOKKOS_DEVICE_ID=0` inside that rank's process (v, `scripts/ww3-gpu.sh` and `docs/log/2026-12-04-trace-gpu-device-ids.md`). Therefore the header does not prove that each rank used its assigned device. The per-rank runner messages and supervised runtime output provide that evidence; no GPU or WW3 regtest was run for this change (⚠).

The transport field records the requested environment value, not successful transport. An unset value uses the default staged path where the XYP3 exchange applies; `1` requests the opt-in device exchange (v, `docs/log/2026-12-04-check-cuda-aware-flag.md`). Actual transport remains pending owner validation ⚠.

## Check

`nix develop /home/hoffmann/Documents/ChatGPT/ww3-gpu/picasso/labs/pratico#ww3 --command cmake -P regtests/cmake/selftest.cmake` passes the synthetic OpenMP, CUDA, and old-config cases (v). `git diff --check` passes (v). No WW3 regtest or GPU execution was run (v, task scope).
