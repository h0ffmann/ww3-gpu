# Strict OpenMP replays of the Adriatic and ST1 cases

2026-12-06. The replays used ww3-gpu `bd3d879`, WW3 `cd057c92` and the
OpenMP backend on the Intel Core i9-14900. The checkout used the picasso
toolchain at `5da5237` from an existing local tree. Nix reported that tree
as dirty. The toolchain banner identified GNU Fortran 16.2.0.
Each pair used the Fortran and Kokkos paths of one executable.

## Commands

Run from the pinned checkout with its submodules available.

```bash
WW3GPU_ROUTINES=SNL1,SDS4,SIN4,SPR4 WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix 1 serial -R '^(selection:count$|007:ww3_tp2\.15:default$)'

WW3GPU_KOKKOS=FLX1,SPR1,SIN1,SDS1 WW3GPU_SWITCH_WORDS=ST1 \
  WW3GPU_OMP_THREADS=4 just ww3-gpu-matrix 1 omp \
  -R 'mww3_test_05:ST1_PR3_UNO_OMP$'
```

The first command selects the 5 km Adriatic configuration.
The second selects the non-MPI ST1 mosaic and keeps its original switches.
Each build directory's `summary.tsv` gives the verdict and execution counts.

## Results

| Entry | Host threads | Differing files | NetCDF comparison | Positive execution counters |
|---|---|---|---|---|
| `007:ww3_tp2.15:default` (5 km) | 1 | (v) 0/23 | PASS, `dir,dp,fp,hs` | `SNL1:2171782,SDS4:2171782,SIN4:4475084,SPR4:2440302` |
| `010:mww3_test_05:ST1_PR3_UNO_OMP` | 4 | (v) 0/27 | PASS, `hs` | `FLX1:300876,SPR1:1486426,SIN1:1185550,SDS1:1185550` |

## DB1 in the OpenMP source-term batch

The follow-up used the same source revisions, toolchain and machine as the
replays above. It enabled only the Kokkos `SRCE` part and used the lab switch
overlay for the 5 km Adriatic case.

```bash
WW3GPU_KOKKOS=SRCE WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
  WW3GPU_SWITCH_WORDS='ST4;NL1;PR3;UQ;SHRD;!PDLIB;!MGP;!MGG' \
  just ww3-gpu-matrix 1 serial -R '^004:ww3_tp2\.15:default$'
```

(v) The staged switch at
`build/ww3-gpu-matrix-serial-kokkos-SRCE-lab/regtests/ww3_tp2.15/input/switch_KOKKOS`
contains `DB1`. At WW3 `cd057c92`,
`model/src/w3srcemd.F90:1656-1659` dispatches the Fortran `W3SDB1` under
`W3_DB1`. In ww3-gpu `bd3d879`, the Kokkos integration calls
`w3sdb1_point` in [the point path](../../kokkos/src/ww_kokkos/srce_kernel.hpp#L423)
and `w3sdb1_team` in [the team path](../../kokkos/src/ww_kokkos/srce_kernel.hpp#L1243).
The source-term counter measures work done by the batch. The replay does
not report separate counters for the internal DB1 branches.

(v) Entry 004 passed strict `test.comp`, with zero differences across 23
files. The NetCDF comparison passed for `dir,dp,fp,hs`. The summary records
`SRCE:137000`, and the Kokkos log records 25 W3SRCE batch calls. The selection
and the call sites establish DB1 coverage in this source-term batch. Other
configurations and individual DB1 branch coverage remain pending ⚠.

## BT1 in the OpenMP source-term batch

The next replay used ww3-gpu `cc02c9e`, WW3 `cd057c92` and picasso `5da5237`.
It ran on the same machine as the DB1 replay. It selected the 15 km Adriatic
case with the same lab overlay and enabled only `SRCE`.

```bash
WW3GPU_KOKKOS=SRCE WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
  WW3GPU_SWITCH_WORDS='ST4;NL1;PR3;UQ;SHRD;!PDLIB;!MGP;!MGG' \
  just ww3-gpu-matrix 1 serial -R '^003:ww3_tp2\.15:default$'
```

(v) The staged switch contains BT1. At WW3 `cd057c92`,
`model/src/w3srcemd.F90:1682-1684` selects `W3SBT1` under `W3_BT1`.
In the Kokkos source-term batch, the BT1 branches call `w3sbt1_point` or
`w3sbt1_team` ([point path](../../kokkos/src/ww_kokkos/srce_kernel.hpp#L431),
[team path](../../kokkos/src/ww_kokkos/srce_kernel.hpp#L1247)).

(v) Entry 003 passed strict `test.comp`, with zero differences across 23
files. The NetCDF comparison passed for `dir,dp,fp,hs`. The summary reports
`SRCE:6900`, and the Kokkos log records 25 batch calls. The switch and call
sites establish coverage of BT1 in this case. The replay did not count
its internal branches separately ⚠.
