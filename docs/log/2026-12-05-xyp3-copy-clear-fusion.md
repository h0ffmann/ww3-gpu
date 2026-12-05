# W3XYP3 copies and clears with one team barrier, CUDA timing pending

Date, author, issue/PR/WFIP: 2026-12-05, Codex, issue #348.

## Question

Can W3XYP3 copy each `VQ` value into `AQ` and clear that same `VQ` value in one team loop, saving one barrier per local time step without changing arithmetic or output values?

## What was done

- Developed on `f9408df` (`perf: use static W3XYP3 team scheduling`), then replayed onto current `origin/main` `d892316` on 2026-12-05. The WW3 pin on the current base is `cd057c92`.
- Combined the two same-range assignments in `kokkos/src/ww_kokkos/prop_xyp3.hpp` into one `lp.par` body. The Fortran assignments are `AQ = VQ` then `VQ = 0.` at `WW3/model/src/w3pro3md.F90:1149-1150` (v, read at the pinned WW3 commit). Each C++ iteration reads `vq[i]` before storing zero to that index; it writes `aq[i]` and `vq[i]`, separate work arrays. No floating-point operation or order of model calculations changed (v, static review of `prop_xyp3.hpp` and the WW3 source lines above).
- Kokkos `TeamThreadRange` `parallel_for` maps each index to a team thread and does not add a team barrier at the end in the pinned 5.2.2 CUDA header (`Kokkos_Cuda_Team.hpp`, lines 483-497 under the `Kokkos_DIR` recorded in `kokkos/build/openmp-release/CMakeCache.txt`). The existing `TeamLoops::par` still supplies the barrier after the fused loop. The change removes only the former barrier between the copy and clear loops (v, source review).
- `just kokkos-test serial-debug` passed 11/11 checks (v, command: `just kokkos-test serial-debug`). `just kokkos-test openmp-release` passed 11/11 checks (v, command: `just kokkos-test openmp-release`).
- After replay onto current `origin/main`, `just kokkos-test serial-debug` and `just kokkos-test openmp-release` each passed 11/11 checks. The CUDA resident executable built without running on the GPU (v, commands: `just kokkos-test serial-debug`; `just kokkos-test openmp-release`; `WW3GPU_SWITCH=switch_lab_ompg WW3GPU_RUNS=/tmp/ww3-xyp3-cuda-build-main bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --build-only`; toolchain: pinned `#cuda`, RTX 4090 / Ada 8.9).
- No CUDA timing or WW3 regtest was run for this candidate. The shared node was above the issue's low-load threshold, and the owner retains the GPU timing and validation phase.

## Result

- Static review supports the same per-index read-before-clear sequence and the existing post-loop team barrier (v, code review and the pinned WW3 statements above).
- Runtime improvement and CUDA parity are unverified (⚠). The change is a candidate, not a measured speedup. No timing was added to `bench/results/`.

## What it changes

Compare the parent `f9408df` with this commit on the same RTX 4090, build and full-resident case after the GPU is free and the load average is below 2. Run three uninstrumented repetitions per revision and compare `ww3_shel` medians. Do not use `--timers` for those timings. Keep the change only if the result is repeatable; the owner will run WW3 regtests during the validation phase.
