# Per-part execution evidence in MPI matrix rows

2026-12-05, agent, #334 (MPI-41). Baseline: `f86bf4ed`, `WW3@30cd0999` (v, `git rev-parse HEAD` and `git -C WW3 rev-parse HEAD`).

## Question

Can a matrix row show, for each requested Kokkos part, whether the part is built, selected, reported by the Kokkos parts banner, and called on at least one MPI rank?

## What was done

Added a `kokkos_parts` row field in `regtests/cmake/run_entry.cmake` and its summary header in `summary.cmake`. The evidence records per-part `built`, `selected`, whether its banner says Kokkos (`banner=yes`), summed `count`, and `positive=yes/no`. A missing Kokkos log is `count=missing`; a logged zero is `count=0,positive=no`. The existing `port_banner` classifier was moved to a shared helper without changing its rule; fixtures cover banner-only and mixed model/banner diffs. `ww3gpu_row_verdict` is unchanged (v, inspected source and `git diff`).

Added self-test fixtures in `regtests/cmake/selftest.cmake` for summed rank counters, a selected no-call part, a requested part absent from the parts banner, and missing counters/banner. Existing synthetic strict-verdict fixtures retain their verdict inputs (v, `cmake -P regtests/cmake/selftest.cmake`).

## Result

`nix develop /home/hoffmann/Documents/ChatGPT/ww3-gpu/picasso/labs/pratico#ww3 --command cmake -P /home/hoffmann/.codex/worktrees/issue-334-mpi-part-run/ww3-gpu/regtests/cmake/selftest.cmake` passed, including the synthetic fixtures and matrix pin counts (v). `just ww3-gpu-matrix-selftest` could not start because this worktree lacks its `picasso` submodule checkout (⚠). No WW3 regtests or GPU execution were run (v, task scope); runtime evidence remains pending.

## What it changes

Each explicit Kokkos-parts run now reports per-part execution evidence in `summary.tsv`. Strict parity verdict, tolerances, default flags, and WW3 sources are unchanged (v, diff inspection). Runtime behavior is unverified until the owner opens validation (⚠).
