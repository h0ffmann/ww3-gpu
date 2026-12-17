# Evidence ladders {#sec:ladders}

The 17 December snapshot of `main` at `caefbd3` lists 1,023 WW3 routines.
The rows overlap. A translation can exist before WW3 calls it. A wired
routine can still lack a regression comparison.

| Evidence | Routines | Share of Fortran lines |
|:---|---:|---:|
| C++ translation available | 344 | 29.34% |
| Callable from WW3 | 91 | 9.11% |
| Regression evidence recorded | 28 | 3.77% |

: Kokkos inventory (v). Run `python3 scripts/port_score.py --check` and read
`site/data/port_score.tsv` at the snapshot [@ww3gpu]. {#tbl:ladders}

The 28 routines accounted for 99.2% of self time in an older single-thread
profile of the 120 × 80 test grid. That share cannot tell us how long the
RTX 4090 was active during either forecast. A routine can run on both
processors, and host and device work can overlap.
