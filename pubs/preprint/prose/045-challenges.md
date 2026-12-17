# Challenges: the regression tests are large {#sec:challenges}

WW3's regression tests are the only judge of the Kokkos port, and they are large.
@tbl:regtests gives their size at the fork commit `80644ba9`, counted on 2026-10-18.

| Set of `matrix.base` entries                                       | Entries           | Share  |
|:-------------------------------------------------------------------|:------------------|:-------|
| All entries                                                        | 758, in 60 tests  | 100 %  |
| Entries with the DIA (`NL1`)                                       | 310               | 41 %   |
| Entries with ST4 physics (`ST4`)                                   | 136               | 18 %   |
| Entries that the resident preset can select                        | 7 (all serial)    | 0.9 %  |
| Selected regtests of ww3-gpu                                       | 5, and the `ww3_ts1` pair | 0.7 % |

: Size of the WW3 regression matrix. Source: ww3-gpu `regtests/README.md` at `58167d7`, counts
from `just ww3-gpu-matrix-list`. The count of all entries is the number of lines that
`matrix.base` writes, and a machine section can disable some of them. {#tbl:regtests}

The December replay [@noaarecord, sec. 5] reports zero file differences
in three selections (v). OpenMP with one thread covered 104 model entries
and four driver checks (2,317 comparisons, `a63f08e` with local edits).
CUDA covered 41 entries (946 comparisons, `5083a44`). The resident CUDA
selection covered seven entries plus four checks (190 comparisons,
`f31d181`). The selections overlap. These are earlier runs and cannot
certify the later forecast revisions.
