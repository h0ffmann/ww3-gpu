# Port reports

Use [the ledger](../ports.tsv) for current status. Each report describes a particular revision.
Run `python3 scripts/port_score.py --check` to find missing reports.

Name the file `<ROUTINE>_KOKKOS.md`. Use uppercase letters, as in
[W3SNL1](W3SNL1_KOKKOS.md) and [INSNL1](INSNL1_KOKKOS.md).

1. **Routine and implementation.** Cite the WW3 file, lines and commit. List the Kokkos files.
   Say whether WW3 at the pin calls the routine.
2. **Benchmarks.** Put measurements between `<!-- bench:start -->` and `<!-- bench:end -->`.
   The website reads this table. It shows slower steps in grey and faster steps in shades of `--proof`.
3. **WW3 regtests.** Give the commands, backend, coverage and verdict. Include the matrix and CI results.
   Compare the Fortran and Kokkos paths in one executable. Compare each CPU pair with `--ww3-noaa`.
   Record pending checks explicitly. Static analysis alone cannot establish a regtest result.
4. **Historical tests.** Identify any GoogleTest suites that the project removed.
   Keep earlier L1 evidence with its date. Since 2026-10-14, only WW3 regtests validate the port (ADR-0010).

## The bench table

One row per measurement, and nothing typed that a file does not hold:

| column | what it holds |
|---|---|
| `step` | the order of the steps on the page, 1, 2, 3 … |
| `date` | the day the number was measured |
| `what` | what was timed, in a few words |
| `backend` | where it ran |
| `value` | the time of this step |
| `baseline` | the time of what this step is compared with, in the same unit |
| `unit` | `ms` or `s` |
| `source` | the file or the command the number comes from |

The speed-up is `baseline / value`, computed by the site, never typed. A number in the table is
copied from its source; the source is the authority when the two differ.
