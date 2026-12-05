# MPI case coverage manifest

Date: 2026-12-05. Issue: #339. Branch: `goal/339-mpi-coverage-manifest`.
Baseline and reference pins were checked with `git rev-parse HEAD` and `git -C WW3 rev-parse HEAD`: root `f86bf4ed72e27f77a9e1248ccd36f87172cd6ebb`, WW3 `30cd099928291f671ce137b561971e7768ce763a` (v, 2026-12-05). The static mapping in [the #281 report](2026-12-04-mpi-cases-kokkos-parts.md) is already present; this entry records a parser for matrix command templates and does not repeat its case-by-case compatibility claims.

`scripts/mpi_case_coverage.py` reads the source templates in `WW3/regtests/bin/matrix.base` and emits TSV columns for source line, test, literal `-s` switch arguments, switch words, rank/thread arguments, candidate part, opt-in flags and an exclusion reason. It retains rank placeholders such as `$np`. Matrix conditions are not evaluated; rows are command templates, and `resident` is a candidate label referring to the static report, not a runtime verdict (⚠).

Checks: `python3 scripts/mpi_case_coverage.py --self-test` (PASS); `python3 scripts/mpi_case_coverage.py` (emits TSV; source-template inventory only). No regtests or GPU work was run (v).
