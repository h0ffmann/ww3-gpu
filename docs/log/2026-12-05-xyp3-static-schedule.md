# W3XYP3 static league scheduling, unmeasured on CUDA

Date, author, issue/PR/WFIP: 2026-12-05, Codex, issue #348.

## Question

Can static scheduling of the W3XYP3 component league reduce device kernel time while preserving each component's arithmetic and writes?

## What was done

- Baseline: `18f97e2798e4d2627610984a13e36dbeaa303bfc`, refreshed from `origin/main` on 2026-12-05 (`git fetch origin main`; `git show -s --format='%H %D %s' origin/main`). The WW3 submodule pin was not changed.
- Changed only `TeamPolicy` in `kokkos/src/fortran_iface/prop3_shim.cpp`: `Schedule<Dynamic>` to `Schedule<Static>`. The Kokkos execution-policy documentation defines dynamic scheduling as work stealing (v, [Kokkos execution policies](https://kokkos.org/kokkos-core-wiki/API/core/Execution-Policies.html), read 2026-12-05).
- The league item still selects the same `isp`, field and work-array offsets, then calls the unchanged `w3xyp3_loops`. The `TeamThreadRange` loops, barriers and separate `ww_xyp3_scatter` launch are unchanged. The wrapper maps each spectral component to its own field, work arrays and output component (`kokkos/src/fortran_iface/prop3_shim.cpp`, `Cols::put` and the `ww_xyp3_team` body). Static scheduling changes which team receives a league item; no operation within an item or order within a component changed (v, static source review on this commit).
- `just kokkos-test serial-debug` initially could not configure because the worktree did not have the read-only `WW3/` submodule. After `git submodule update --init WW3` checked out the pin, the same command passed all 11/11 checks (v; command: `just kokkos-test serial-debug`). `just kokkos-test openmp-release` built the shim and passed all 11/11 checks (v; command: `just kokkos-test openmp-release`).
- `just vale docs/log/2026-12-05-xyp3-static-schedule.md` and `lychee docs/log/README.md docs/log/2026-12-05-xyp3-static-schedule.md` passed from the `pratico` development shell (v; command: `nix develop ./picasso/labs/pratico#pratico --command bash -lc 'just vale docs/log/2026-12-05-xyp3-static-schedule.md && lychee docs/log/README.md docs/log/2026-12-05-xyp3-static-schedule.md'`).
- The issue's fenced CUDA profile reports `xyp3.kernel` 0.672 s of 0.695 s `xyp3.call` in one full-case run on an RTX 4090 (⚠, one instrumented run; not an uninstrumented speedup). Its command was:

  ```bash
  WW3GPU_RUNS=/tmp/ww3-profile-cuda WW3GPU_SWITCH=switch_lab_ompg \
    bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --timers
  ```

## Result

- The scheduling change is a performance candidate aimed at device-side dynamic work assignment (⚠, CUDA runtime was not measured).
- The source change does not alter W3XYP3 arithmetic (v, source review). No WW3 regtest or CUDA execution was run, and no parity or speed claim is made (⚠).

## What it changes

The owner can compare this candidate with the same uninstrumented three-run CPU and CUDA command after the CUDA validation discrepancy is resolved:

```bash
WW3GPU_SWITCH=switch_lab_ompg bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --kokkos resident --repeat 3
WW3GPU_SWITCH=switch_lab_ompg bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --repeat 3
```

Keep the change only if that replay shows a reduction and the later validation phase confirms parity. Do not add the instrumented profile to `bench/results/`.
