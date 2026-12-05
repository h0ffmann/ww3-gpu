# Plan: Team-parallel CUDA W3SRCE and register/stack reduction

Date, issue: 2026-12-05, #367 (pins: `origin/main` `c23b024`, `WW3@30cd0999`).

## Cost attacked and profile rank (ADR-0002)

In the owner-supplied fenced RTX 4090 profile (`WW3GPU_RUNS=/tmp/ww3-profile-cuda
WW3GPU_SWITCH=switch_lab_ompg bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident
--timers`, v, 2026-12-05), `srce.batch.kernel` takes 13.967 s out of 15.44 s `ww3_shel` (90.5%),
ahead of `xyp3.kernel` (0.669 s, 4.3%) and `ktp3.kernel` (0.111 s, 0.7%).

In the committed single-thread CPU profile of `full` (`docs/data/ww3_full_gprof.tsv`, v,
`just profile-case full`), the source terms inside `W3SRCE` rank as:

| Routine | CPU self share (`ww3_full_gprof.tsv`) | Baseline CUDA execution in `w3srce_team` |
|---|---:|---|
| `w3snl1` | 48.35% | Team-parallel (`TeamThreadRange`) |
| `w3sds4` | 23.23% | Single thread (`Kokkos::single`) |
| `w3sin4` | 12.66% | Single thread (`Kokkos::single`) |
| `w3srce` body | 5.60% | Single thread (`Kokkos::single`) |
| `w3spr4` | 3.12% | Single thread (`Kokkos::single`) |
| `w3sdb1` + `w3sbt1` + `w3sln1` | 0.73% | Single thread (`Kokkos::single`) |

Static inspection of `kokkos/src/ww_kokkos/srce_kernel.hpp:729-752` (v) and
`cuobjdump --dump-resource-usage` on `srce_shim.cpp.o` at `c23b024` (`sm_89`, v) showed two linked
limits:

1. Every phase of `w3srce_team` except `W3SNL1` executes inside `Kokkos::single(Kokkos::PerTeam)`,
   leaving 31 to 255 threads per CUDA block idle while one thread executes `W3SDS4` (including the
   `O(NK^2 * NTH^2)` cumulative breaking loop), `W3SIN4` (600 `expf`/`powf` evaluations per call),
   `W3SPR4`, `W3SDB1`, `W3SBT1`, `W3SLN1`, and all spectral loops.
2. `run_batch<Kokkos::Cuda>` compiled to 162 registers/thread (capping `sm_89` occupancy at
   12 warps/SM, 25%) and 3,616 bytes/thread of local stack (`__local_depot13` 1,808 B +
   `__local_depot14` 1,504 B + caller 296 B) while instantiating two redundant copies (`Dynamic`
   and static `TeamPolicy`, even though CUDA ignores `Schedule<Dynamic>`).

## Design

Keep host backends (`Kokkos::Serial`, `Kokkos::OpenMP`, `w3srce_lanes`), the Fortran path, the
resident `VA` memory contract, and `WW_KOKKOS_SRCE_TEAM_SIZE` (64 default; `AUTO` is an explicit
request) unchanged:

1. Transpose `CUMULW` once at grid upload (`st4_arrays.hpp`, `st4_shim.cpp`) into `cumulw_t`
   (`LayoutLeft`, `(MSPEC, MSPEC)`) so a CUDA warp parallelising `sds4_turb` over target bins `is`
   reads coalesced 128-byte lines instead of stride-`MSPEC` columns.
2. Add single-lane device helper `mvec_powf_lane` (`st4_libmvec.hpp`) matching `mvec_powf`'s exact
   per-lane dispatch (`i + 4 <= n ? dm::dev::mvec_powf : dm::powf`) and coalesce `snl1_team.hpp`
   section 2 across `nspec` on CUDA.
3. Add CUDA team-parallel helpers `w3spr4_team`, `w3sin4_team<kStandardLab>`,
   `w3sds4_team<kStandardLab>`, `w3sln1_team`, `w3sbt1_team`, `w3sdb1_team`, and
   `w3srce_team_device<kStandardLab>`, reusing the already-allocated `snl1::TeamScratch` buffers
   outside `W3SNL1` (zero extra shared memory).
4. Specialise `run_batch<Kokkos::Cuda>` on `kStandardLab` (true for standard ST4 + NL1 + LN1 +
   BT1 + DB1 without `REF1`/`IC4`/`IC1`/`IS1`/`BT4`/`TR1`/`FLD2`/`SEED`/`STAB3`/cases 2 and 3/analytic
   tail), mark the four heavy team phases `__noinline__` on `__CUDACC__`, and apply
   `Kokkos::LaunchBounds<256, 2>` for requested team sizes up to 256 (`AUTO`, 32, 64, 128, 256) so
   `ptxas` targets at most 128 registers/thread (16 warps/SM on `sm_89`).

## Static parity argument (ADR-0016)

- No floating-point expression, parenthesisation, constant, limiter, `--fmad=false` flag, or
  `ww::dm::*` device libm call changes.
- Only independent spectral bins (`is`), frequencies (`ik`), or directions (`ith`) execute in
  parallel via `TeamThreadRange`.
- Every cross-bin reduction (`uorb`/`aorb` in `W3SIN4`; `stressstab`/`stressstabn` in `W3SIN4`;
  `elcs`/`elsn`/`amax`/`emean`/`fmean`/`fmean1`/`wnmean`/`fmeanws` in `W3SPR4`; `MAXVAL(bth)` and
  `ik2`/`j` sums in `W3SDS4`; `dt` minimum and `phiaw`/`phibbl`/`whitecap[2]`/`hstot` in `W3SRCE`;
  `efinish`/`mwxfinish`/`mwyfinish` in `finish`) executes in the exact Fortran index order.
- `cumulw_t(is0, is2 + j)` is a verbatim bit copy of `cumulw(is2 + j, is0)`.
- `mvec_powf_lane(i, n, x, y)` invokes the exact same function as `mvec_powf(n, ...)` for every
  lane `i`.

## Regtest and timing left for the owner

- Under ADR-0016 and `AGENTS.md`, no WW3 regtest or `--gpu` run executes from an unattended agent
  session (`regtested` stays `no: postponed (ADR-0016)` and CUDA parity `#350` remains open ⚠).
- The owner verifies runtime on the idle RTX 4090 with the serialized `--repeat 3` full-resident
  sweep from issue #367 (`AUTO`, 32, 64, 128) and runs WW3 regtests in the validation phase.
