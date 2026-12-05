# MPI BT4 build and case-input audit

Date, author, issue: 2026-12-05, Codex, #290.

## Question

Does the `switch_lab_mpi_bt4` variant replace `BT1` with `BT4`, which initialization shim prepares BT4, which routine consumes its grain-size data, and does the existing MPI case need another input file to exercise the source term?

## What was done

The worktree started from `origin/main` at `45d86a500fc71e86a02453939b0844f7a20af372`. The WW3 gitlink and initialized checkout both resolve to `30cd099928291f671ce137b561971e7768ce763a` (v, `git rev-parse HEAD`; `git ls-tree HEAD WW3`; `git -C WW3 rev-parse HEAD`). The routing guide located the source-term manual map and the fork patch record; I read the source-terms page before inspecting the pinned source.

I did not repeat any builds. The completed #335 build-only sweep is recorded in [the MPI build-only sweep report](2026-12-04-mpi-build-only-sweep.md#completion-update-2026-12-05). It reports CPU and CUDA exit code 0 and fresh executable hashes for the BT4 variant. Its reproducible commands are:

```sh
bash scripts/mpi-build-sweep.sh --backend cpu --output build/mpi-build-sweep/issue-335-complete/cpu
bash scripts/mpi-build-sweep.sh --backend cuda --output build/mpi-build-sweep/issue-335-complete/cuda
```

Vale passed on this report and its index entry (v, 2026-12-05; `nix shell nixpkgs#vale --command vale docs/log/README.md docs/log/2026-12-05-mpi-bt4-build-audit.md`, 0 errors, warnings, or suggestions).

I checked the variant and the matching existing case with:

```sh
cat switches/switch_lab_mpi_bt4
cat WW3/regtests/ww3_tp2.17/input/switch_NO_PDLIB
rg -n 'SBT4|SEDMAPD50|SED_D50|grainsize|D50' WW3/regtests/ww3_tp2.17/input WW3/regtests/ww3_tp2.17/input_deep --glob '*.nml' --glob '*.inp' --glob 'switch*'
nl -ba WW3/model/src/w3srcemd.F90 | sed -n '1680,1689p'
nl -ba WW3/model/src/w3gridmd.F90 | sed -n '2356,2375p;5613,5624p;5695,5708p'
nl -ba WW3/model/src/w3sbt4md.F90 | sed -n '340,375p'
nl -ba kokkos/src/fortran_iface/srce_shim.cpp | sed -n '1011,1030p'
```

## Result

(v, checked 2026-12-05) `switch_lab_mpi_bt4` contains `BT4` and no `BT1`. WW3's pinned `w3srcemd.F90:1682-1687` compiles `W3SBT1` only under `W3_BT1` and calls `W3SBT4` under `W3_BT4`, so this switch selects BT4 in place of BT1. The fork's `PATCH.md` §49 identifies the resident initialization entry point as `ww_srce_bt4_init`; its implementation copies BT4 constants and uploads the friction and error-function tables (`kokkos/src/fortran_iface/srce_shim.cpp:1011-1028`). The source-term consumer is `W3SBT4`: its argument list takes `D50` and its parameter description identifies that value as median grain size (`WW3/model/src/w3sbt4md.F90:340, 367-373`).

(v, checked 2026-12-05) The existing MPI case `ww3_tp2.17 -i input -s NO_PDLIB` already selects `BT4` (`WW3/regtests/ww3_tp2.17/input/switch_NO_PDLIB`). The case has no explicit `SBT4` namelist or grain-size file (checked by the `rg` command above), but the pinned grid setup defaults `SEDMAPD50` to false and `SED_D50_UNIFORM` to `2.E-4`, reads optional `SBT4` overrides, and fills the grain-size field uniformly when mapping is disabled (`WW3/model/src/w3gridmd.F90:2356-2368, 5615-5617, 5695-5704`). Therefore, this case needs no additional BT4 input to exercise the source with the default uniform grain size. A spatial grain-size map is only needed when `SEDMAPD50` is enabled. This conclusion is static; this task did not run WW3 or a regtest ⚠.

## What it changes

Nothing in the model or runtime configuration. This records that the #335 builds cover both backends and that the existing `ww3_tp2.17` MPI case has the BT4 switch and default grain-size input needed for a later validation run. Runtime execution and parity remain pending ⚠.
