# MPI case coverage manifest

Date: 2026-12-05. Issue: #339. Branch: `goal/339-mpi-coverage-manifest`.
Baseline and reference pins were checked with `git rev-parse HEAD` and `git -C WW3 rev-parse HEAD`: root `f86bf4ed72e27f77a9e1248ccd36f87172cd6ebb`, WW3 `30cd099928291f671ce137b561971e7768ce763a` (v, 2026-12-05). The static mapping in [the #281 report](2026-12-04-mpi-cases-kokkos-parts.md) is already present; this parser inventories source command templates and does not repeat its case-by-case compatibility claims.

`python3 scripts/mpi_case_coverage.py` emits a TSV row per `matrix.base` command template. It records source line, test, `-s` switch labels and resolved switch words when one file is unambiguous, rank/thread arguments, supported enclosing equality guards, a status, candidate port parts, opt-in flags and unresolved/exclusion reasons. A recognized guard is still conditional because matrix selection values are supplied at run time. Unsupported guard syntax is explicitly `unknown-guard`; unresolved or ambiguous switch files are named in the last column. Candidates come from recognized switch words plus `parts.d` opt-in annotations. These are source-level candidates, not proof that a WW3 executable calls a Kokkos part (⚠).

The miniature self-test covers nested supported guards, rank placeholders and unsupported conditions. `python3 scripts/mpi_case_coverage.py --self-test` passes. Reproduce the manifest counts with:

```bash
python3 scripts/mpi_case_coverage.py > /tmp/mpi-cases.tsv
awk -F '\t' 'NR > 1 && $7 != "not-mpi" {n++} END {print n+0}' /tmp/mpi-cases.tsv
awk -F '\t' 'NR > 1 && $7 == "unknown-guard" {n++} END {print n+0}' /tmp/mpi-cases.tsv
```

The commands report 342 MPI rank command templates and 181 rows with an unknown guard (v). `nix shell nixpkgs#vale --command bash scripts/vale.sh docs/log/2026-12-05-mpi-coverage-manifest.md docs/log/README.md` passes (v). No regtests or GPU work was run.
