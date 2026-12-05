# CUDA W3SDS4 team scratch: overlap traced, stride-safe on main, now guarded

Date, author, issue/PR: 2026-12-05, Qwen Code, #350 (follow-up to #367; pins: `origin/main`
`ae2782c9`, `WW3@cd057c92`).

## Question

Why did a supervised GPU run of `--kokkos resident` on the `full` case (RTX 4090, `sm_89`) fail
`nccmp-tol` on `hs` by metres, while the same preset on the CPU is byte-identical, and is the
defect still on `main`?

## What was done

The owner's run (`WW3GPU_SWITCH=switch_lab_ompg ... --ww3-gpu full --gpu --kokkos resident
--timers`, on a checkout at `476c83e`) reported `hs` FAIL `max|d|` 1.631 m, `rms` 1.347, `max rel`
1.527, with every other variable either 0-diff (`unlisted`) or absent from one file. The counters
placed the fault on the device, not a host sync: the `VA` crossed host-to-device once and never
back (`VA host-to-device copies: 1`, `device-to-host: 0`, `host reads: 0`) with host poison active
(`VA host copies poisoned: 97`), so a missing sync would have poisoned the output with NaN. A
different `hs` therefore meant the device `VA` itself held a different spectrum: a fault in an
on-device batch loop (`SRCE`/`XYP3`/`KTP3`), the magnitude the mutation audit already tabulates
for a skipped index (`kokkos/src/fortran_iface/PATCH.md` §20: `hs` `max|d|` 0.57–1.74 m).

Traced to the `W3SDS4` team scratch. At the stale commit the run built (the `7d0ac66` region, the
last of the #367 fence/staging commits), `w3srce_team_device` passed the `W3SDS4` `brlambda` cache
(its five scratch slices) as `sh, sh + nk, sh + 2*nk, sh + 3*nk, sh + 4*nk`. `brlambda` is `NSPEC`
reals, not `NK`, so it overran the four coefficient arrays sharing that buffer and `W3SDS4`
corrupted its own work, issue #350. A fix commit `ea0f785` (branch `goal/350-srce-scratch-offsets`)
re-strides them at `sh, sh + nspec, …` to match the `NSPEC + 4*NK` allocation.

Checked current `main` (`#395`, `ae2782c9`): the team-parallel rework replaced that call with
`st4::w3sds4_team(..., ctx->sds4, ctx->nw.ue)` (`srce_kernel.hpp:1241`) and moved `brlambda` into
its own `rw` slot, `DeviceCtx::brlambda(nspec) = rw + 17*nspec` (`srce_kernel.hpp:799`), with the
ST4 work block starting at `DeviceCtx::st4w(p)` (`srce_kernel.hpp:813`) and the per-point `rw` sized
by `srce_work_reals` (`srce_kernel.hpp:145`). Every `NSPEC`-sized array now sits at a distinct
`NSPEC` stride, so the #350 overlap is gone by construction and `ea0f785` no longer applies: its
target lines are gone from the file.

## Result

- (v) The static layout argument settles the overlap. `brlambda` occupies `[17*nspec, 18*nspec)`;
  `st4w(p)` starts at `(18 + ref1 + 2*ic + 2*tr1 + is1)*nspec + nth + (2 + ic)*nk + …` and
  `srce_work_reals` adds the `MAX` of the ST4 routines' work, so `st4w + sds4_work_reals <=
  work_reals` always. On the lab grid (`NK=25`, `NTH=24`, `nspec=600`, standard-lab switches off)
  `brlambda` ends at 10800, `st4w` starts at 10874, and the `sds4` work ends at `10874 +
  sds4_work_reals` within the allocation. The overlap and the overrun are both impossible in the
  current layout.
- The overlap was CPU-invisible: the CPU default does not take the team kernel, so the serial suites
  (`serial-debug`, `openmp-release`) never exercised the `brlambda`/coefficient sharing that the GPU
  path did. A serial unit test is not the fix here (ADR-0010: the port has none).
- ⚠ GPU parity is not proven by this entry: the owner must re-run `--ww3-gpu full --gpu --kokkos
  resident` on `main` (and #350's regtest entry `ww3_tp2.15`, `ST4;NL1`) to confirm `hs` now
  matches. Until that run, #350 stays open and no `kokkos/ports.tsv` row moves to `regtested`.

## What it changes

- `srce_shim.cpp`: a host guard `check_device_scratch(p, q, work_reals)`, run once in
  `ww_srce_init` before the per-point `rw` buffer is allocated. It re-derives the device layout
  from the real `DeviceCtx` accessors (not a hand-copied formula) and throws, surfaced as
  `WW_KOKKOS_ERR_KERNEL`, if the `brlambda` slice overruns the ST4 work block, or the work block
  exceeds `work_reals`. It reads no model data and changes no arithmetic; both checks are identities
  of the current layout, so they fire only if a future change reintroduces #350.
- No change to the translated source-term arithmetic (`translate, don't improve`): the fix already
  landed as part of the #394/#395 rework. This entry records the root cause and adds the guard so
  the same overlap cannot return silently.
