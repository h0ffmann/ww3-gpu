# W3XYP3 fuses three same-range zero fills, CUDA timing pending

Date, author, issue/PR/WFIP: 2026-12-05, Codex, issue #348.

## Question

Can W3XYP3 clear VLCFLX, VLCFLY and CXTOT in one team loop because their ranges and fill values match, without changing the model arithmetic or write ranges?

## What was done

- Issue #348 records an instrumented full-case profile at its pickup baseline (f86bf4e, WW3 pin 30cd0999) on an RTX 4090. The command was WW3GPU_RUNS=/tmp/ww3-profile-cuda WW3GPU_SWITCH=switch_lab_ompg bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --timers; its log reports 24 xyp3.kernel calls totaling 0.668848 s and 24 xyp3.call calls totaling 0.707885 s (v, issue profile and /tmp/ww3-profile-cuda/ww3-gpu-full-cuda/kokkos/ww3_shel.out). These instrumented values locate work; they do not establish a speedup.
- On current origin/main 476c83e with WW3 pin cd057c92, the three initialization loops at kokkos/src/ww_kokkos/prop_xyp3.hpp now share one lp.par. Each iteration still writes zero to the same index of the same three arrays; CYTOT keeps its separate, shorter nxy range. No floating-point calculation, reduction, or store order within a cell changed (v, source diff and the corresponding Fortran assignments at WW3/model/src/w3pro3md.F90:944-947).
- The CUDA executable built successfully without running on the GPU (v, command: WW3GPU_SWITCH=switch_lab_ompg WW3GPU_RUNS=/tmp/ww3-348-zero-fill-build bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --build-only; toolchain: GNU Fortran 16.2.0, CUDA 12.9, Kokkos 5.2.2, RTX 4090 / Ada 8.9).
- The repository's generated Kokkos source-line totals were stale on the base; refreshed PORT_STATUS.md and site/data/port_score.tsv (v, command: python3 scripts/port_score.py --write && python3 scripts/port_score.py --check; the check passed).
- No model timing or WW3 regtest was run for this candidate (v, this session ran only the build-only command above).

## Result

- Static review confirms that the fused loop preserves each array's original indices and zero value, and removes two team-loop barriers for this initialization block (v, prop_xyp3.hpp and prop_loops.hpp).
- Runtime improvement and CUDA parity are unverified (⚠). This is a candidate, not a measured speedup; no result was added to bench/results/.

## What it changes

After the owner confirms a low-load window (1-minute load average below 2), compare parent 476c83e and this commit on the same RTX 4090 build and full-resident case. Use three uninstrumented repetitions per revision with WW3GPU_SWITCH=switch_lab_ompg bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos resident --repeat 3; compare ww3_shel medians. Do not use --timers. WW3 regtests remain for the owner's validation phase.
