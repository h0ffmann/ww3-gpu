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

## Update (2026-12-05)

Review of the pinned W3INIT parts-banner contract found that a missing banner cannot establish per-part build status: W3KOKKOS_REPORT emits its inventory after setup, and only a present inventory lists the build's available parts as K/F (v, `WW3/model/src/w3initmd.F90:868-871` and `w3kokkosmd.F90:1454-1547`). The parser now reports `built=unknown` when the banner is absent; the existing global executable `built` column remains unchanged. A missing per-part counter in an existing log is zero calls because counter printers report zero, with FLX suppressing zero lines; a missing log remains `count=missing` (v, `kokkos/src/fortran_iface/snl1_shim.cpp:108-110`, `flx_shim.cpp:136-140`). No parity verdict logic changed.

## Update (2026-12-05, counter formats)

The counter parser now recognizes the established formats in the shim exit printers: `W3<R> spectra computed`, `W3FLX<n> points computed`, `W3XYP3 spectra`, `W3KTP3 point calls`, `W3OUTG Kokkos calls`, `W3ULEV Kokkos calls`, `W3SIC4 points`, `W3CPRT Kokkos calls`, `W3<part> calls` for wave-support parts, and `DISTAB calls` (v, inspected the matching `print_counts` routines under `kokkos/src/fortran_iface/`; reproducible search: `rg -n 'computed:|W3.*(calls|spectra|points)|DISTAB calls' kokkos/src/fortran_iface/*shim.cpp`).

`PDLIB`, `IOPE`, `UPDV`, `ST4_TABLES`, and `FLX_TABLES` have no per-part counter format, so an existing log reports `count=unsupported,positive=unknown`. Any other unrecognized format is `count=unreadable,positive=unknown`. A missing K log remains `missing`. When a supported, zero-printing format has no line in an existing log, the count is `missing`; FLX is the known zero-suppressing format, so its absent line means `count=0,positive=no` (v, `flx_shim.cpp:136-140`; other supported `print_counts` statements print their count unconditionally). Synthetic self-test fixtures cover alternate formats, unsupported and unreadable parts, missing expected counters, and FLX's suppressed zero (v, pinned-shell CMake self-test).

## Update (2026-12-05, parser integration)

`run_entry.cmake` now obtains per-part counter lines through `ww3gpu_read_part_counters`, which keeps the recognized counter-label shapes and drops unrelated diagnostics before summing rank counters (v, `regtests/cmake/run_entry.cmake` and `ww3gpu_common.cmake`). The fixture writes alternate XYP3, KTP3, OUTG, and IC4 counter lines plus unrelated lines to a log, then runs the same extraction helper and per-part parser used by the entry; it confirms all alternate formats survive extraction (v, pinned-shell CMake self-test).
