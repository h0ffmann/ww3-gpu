# Team-parallel CUDA W3SRCE and register/stack reduction

Date, author, issue: 2026-12-05, Antigravity, #367 (pins: `origin/main` `c23b024`, `WW3@30cd0999`).

## Question

Why did `srce.batch.kernel` take 13.967 s (90.5% of 15.44 s `ww3_shel`) in the owner's RTX 4090
fenced profile, and how can CUDA `W3SRCE` use the remaining threads of each block and reduce
register and stack pressure without changing model arithmetic?

## Diagnosis

1. Source inspection of `kokkos/src/ww_kokkos/srce_kernel.hpp:729-752` (v, at `c23b024`) shows that
   `w3srce_team` only parallelises `W3SNL1` across team threads (`TeamThreadRange`). Every other
   phase (`init`, `W3SPR4`, `W3SLN1`, `W3SIN4`, `W3SDS4`, `W3SDB1`, `W3SBT1`, dynamic time-step and
   spectrum loops, and `finish`) runs inside `Kokkos::single(Kokkos::PerTeam)` on one thread per
   CUDA block. In the committed CPU profile `docs/data/ww3_full_gprof.tsv` (v, `just profile-case
   full`), those single-threaded phases account for 45.34% of total CPU time (`w3sds4` 23.23%,
   `w3sin4` 12.66%, `w3srce` body 5.60%, `w3spr4` 3.12%, `w3sdb1`/`w3sbt1`/`w3sln1` 0.73%), while
   the already team-parallel `w3snl1` accounts for 48.35%.
2. Inspecting the baseline `cuda-release` object file with `cuobjdump --dump-resource-usage
   kokkos/build/cuda-release/CMakeFiles/ww_kokkos.dir/src/fortran_iface/srce_shim.cpp.o` (v,
   `sm_89`, `ptxasOptions = --fmad false`) gave:
   - `run_batch<Kokkos::Cuda>` (two identical copies, `Schedule<Dynamic>` and static `TeamPolicy`):
     `REG: 162`, `STACK: 3616`, `SHARED: 16` (+ ~29.7 KB dynamic `snl1` scratch for `NK=25, NTH=24`).
   - `cuobjdump --dump-ptx` showed `w3srce_team` allocated `__local_depot13[1808]` and
     `Kokkos::single(step_c)` allocated `__local_depot14[1504]`.
   - On `sm_89` (65,536 registers/SM, 256-register warp allocation granularity), 162 registers/thread
     rounds to 168 registers/thread (5,376/warp), capping occupancy at 12 warps/SM (25%).

## What was changed

All changes stay on the CUDA backend (`!SpaceAccessibility<ExecSpace, HostSpace>`). Host backends
(`Kokkos::Serial`, `Kokkos::OpenMP`, `w3srce_lanes`), the Fortran path, `--fmad=false`,
`WW_KOKKOS_LIBM`, the resident `VA` memory contract, and `WW_KOKKOS_SRCE_TEAM_SIZE` (`AUTO`
default) are preserved.

1. **Coalesced cumulative breaking table and DIA prep** (`kokkos/src/ww_kokkos/st4_arrays.hpp`,
   `kokkos/src/fortran_iface/st4_shim.cpp`, `kokkos/src/ww_kokkos/st4_libmvec.hpp`,
   `kokkos/src/ww_kokkos/snl1_team.hpp`):
   - Built `cumulw_t` (`LayoutLeft`, `(MSPEC, MSPEC)`) as an exact bit transpose of `cumulw` once
     during `st4_shim` grid upload so CUDA warps parallelising `W3SDS4` over target bin `is` read
     unit-stride contiguous words instead of stride-`MSPEC` columns (falls back to `cumulw` if
     `cumulw_t` is empty).
   - Added `mvec_powf_lane(i, n, x, y)` matching `mvec_powf`'s exact device per-lane dispatch
     (`i + 4 <= n ? dm::dev::mvec_powf : dm::powf`).
   - Coalesced `snl1_team` section 2 on device across `TeamThreadRange(team, nspec)` instead of
     `TeamThreadRange(team, nfr)` with an inner `nth` loop.
2. **Team-parallel CUDA source terms** (`kokkos/src/ww_kokkos/st4_spr4.hpp`, `st4_sin4.hpp`,
   `st4_sds4.hpp`, `srce_ln1.hpp`, `srce_bt1.hpp`, `srce_db1.hpp`):
   - `w3sds4_team<kStandardLab>`: parallelises pre-initialisation, saturation (`sds4_sat`, keeping
     each bin's `j = 0..nsat-1` dot product in exact order), spontaneous breaking (`sds4_case1`),
     and the `O(NK^2 * NTH^2)` cumulative breaking loop (`sds4_turb`, keeping each bin's
     `ik2 = ik1..ik-dikcumul` and `j = 0..nth-1` sums in exact order). Reuses `snl1::TeamScratch`
     (`nw.sa1`, `nw.sa2`, `nw.da1c..da1m`, idle outside `W3SNL1`) to hold `brlambda` and `bth0` in
     shared memory for warp-broadcast reads with zero extra shared memory.
   - `w3sin4_team<kStandardLab>`: parallelises `DSTAB` zeroing (`3*NSPEC`), per-`IK` orbital band
     sums (`NK`), all `NTH` directional wind-input evaluations per `IK` (including `dm::expf` and
     `dm::powf`), and the final `D`/`S` copy (`NSPEC`), while keeping `uorb`/`aorb` and
     `stressstab`/`stressstabn` accumulations in exact Fortran `(IK, ITH)` order.
   - `w3spr4_team`: parallelises the `3*NK` `powf` calls and per-`IK` `eb`/`eb2` sums across `NK`
     threads while keeping `elcs`, `elsn`, `amax`, and frequency-integrated means in exact order.
   - `w3sln1_team`, `w3sbt1_team`, `w3sdb1_team`: parallelise their independent `NTH`, `NK`, and
     `NSPEC` loops across the team.
3. **CUDA driver specialisation and launch bounds** (`kokkos/src/ww_kokkos/srce_kernel.hpp`,
   `kokkos/src/fortran_iface/srce_shim.cpp`):
   - Added `w3srce_team_device<kStandardLab>`, parallelising initialisation, ice scaling,
     `vs`/`vd` and per-bin `dt` candidate evaluation, fused spectrum update, diagnostic division
     terms, `MLIM`/`SEED`/parametric-tail updates, per-`IK` finish band sums, and final clipping,
     while folding `dt` min, diagnostic sums, and `efinish`/`mwxfinish`/`mwyfinish` in exact order.
   - Specialised `run_batch<Kokkos::Cuda>` on `kStandardLab` (dead-code-eliminating optional
     `REF1`/`IC4`/`IC1`/`IS1`/`BT4`/`TR1`/`FLD2`/`SEED`/`STAB3`/cases 2 and 3/analytic-tail
     paths from the hot standard-lab kernel while keeping all general switches supported via
     `kStandardLab = false`).
   - Marked `w3spr4_team`, `w3sin4_team`, `w3sds4_team`, and `snl1_team` `__noinline__` on
     `__CUDACC__` and launched `team_size <= 256` (`AUTO`, 32, 64, 128, 256) with
     `Kokkos::LaunchBounds<256, 2>`, keeping an unbounded fallback for `team_size > 256`.

## Compiler resource comparison (`sm_89`, compile-only)

Command: `cuobjdump --dump-resource-usage kokkos/build/cuda-release/CMakeFiles/ww_kokkos.dir/src/fortran_iface/srce_shim.cpp.o` (v, `cuda-release`, `nvcc` 12.9.86, `--fmad=false`).

| Kernel (`sm_89`) | Registers / thread | Stack / thread (B) | Max warps / SM (reg limit) | Notes |
|---|---:|---:|---:|---|
| Baseline `run_batch` (`c23b024`) | 162 (168 alloc) | 3,616 | 12 (25.0%) | Single-thread ST4/SRCE; duplicate Dynamic/Static kernels |
| New `body_std` (`LaunchBounds<256, 2>`) | 128 | 2,112 | 16 (33.3%) | Team-parallel ST4/SRCE; `snl1` 0 B, `spr4` 160 B, `sds4` 176 B |
| New `body_gen` (`LaunchBounds<256, 2>`) | 128 | 2,832 | 16 (33.3%) | General switches (`REF1`/`IC4`/`BT4`/`TR1`/`FLD2`/`SEED`) |

## Gates run and validation status

- `serial-debug` configure, build, and `ctest` (ASan + UBSan): 11/11 passed (v).
- `openmp-release` configure, build, and `ctest`: 11/11 passed (v).
- `cuda-release` configure and full build (compile-only, no GPU execution): succeeded with zero
  warnings in modified files (v).
- WW3 regtests: not run; `regtested` remains `no: postponed (ADR-0016)` (⚠).
- CUDA full-resident runtime and parity: no GPU execution was run in this session (⚠); CUDA parity
  discrepancy tracked separately in #350 remains unresolved (⚠).

## Owner interactive verification commands

Run one setting at a time on an idle machine (1-minute load average below 2) from a checkout of
this branch and compare against the clean `origin/main` `AUTO` baseline:

```bash
unset WW_KOKKOS_SRCE_TEAM_SIZE
WW3GPU_SWITCH=switch_lab_ompg WW3GPU_RUNS=/tmp/ww3-367-auto bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --repeat 3
WW3GPU_SWITCH=switch_lab_ompg WW_KOKKOS_SRCE_TEAM_SIZE=32 WW3GPU_RUNS=/tmp/ww3-367-32 bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --repeat 3
WW3GPU_SWITCH=switch_lab_ompg WW_KOKKOS_SRCE_TEAM_SIZE=64 WW3GPU_RUNS=/tmp/ww3-367-64 bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --repeat 3
WW3GPU_SWITCH=switch_lab_ompg WW_KOKKOS_SRCE_TEAM_SIZE=128 WW3GPU_RUNS=/tmp/ww3-367-128 bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --repeat 3
WW3GPU_SWITCH=switch_lab_ompg WW_KOKKOS_SRCE_TEAM_SIZE=256 WW3GPU_RUNS=/tmp/ww3-367-256 bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --repeat 3
```
