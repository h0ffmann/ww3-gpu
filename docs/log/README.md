# Research log

The lab notebook: one dated file per thing tried, `YYYY-MM-DD-<slug>.md`, written the day it
happened by whoever (person or agent) did it. A plan says what we intend (`docs/*_YYYYMM.md`), a
WFIP what we will build (`docs/WFIPs/`), `PORT_STATUS.md` and `bench/` what we measured and kept;
this log is everything in between, **negative results included**: the build that failed, the
tolerance that did not hold, the idea that cost a day and went nowhere. Those are results too, and
the proposal's D6 (`docs/WFIPs/README.md`) promises them as "what the lab can repeat".

Rules:

- **Append, never rewrite.** An entry is not edited after its day except to add a dated
  *Update* at the bottom; a wrong entry is corrected by a new one that links it.
- **Same evidence rule as everywhere** (`AGENTS.md`): every claim `(v)` with what was checked or
  `⚠`; every number with the command, commit and machine. A number here is not in a table; it
  moves to `PORT_STATUS.md` or `bench/results/` only through that file's own rules.
- **Link both ways**: the entry names the issue, PR or WFIP it belongs to, and that issue or PR
  links the entry.

An entry has four headings, kept even when one is "nothing":

```markdown
# <what was tried, as a title>

Date, author, issue/PR/WFIP.

## Question
## What was done   (commands, commits, machine)
## Result          ((v)/⚠; numbers with their command)
## What it changes (next step, or "nothing: recorded so nobody repeats it")
```

## Entries

| Date | Entry | For |
|---|---|---|
| 2026-10-08 | [SPIKE-001 quick wins: research metadata, forms, log, results data, agent environment](2026-10-08-spike-001-quick-wins.md) | #65 |
| 2026-10-11 | [Graphify on WW3 at the pin: raw and preprocessed, code only](2026-10-11-graphify-on-ww3.md) | #68, ADR-0007 |
| 2026-10-14 | [ponytail enabled as a Claude Code plugin, off by default](2026-10-14-ponytail-plugin.md) | AGENTS.md skills |
| 2026-10-14 | [ai-memory 3.0.0 installed on the owner's workstation](2026-10-14-ai-memory-install.md) | ADR-0009 |
| 2026-10-14 | [The Kokkos port's own tests removed; WW3's regtests are its only tests](2026-10-14-kokkos-regtests-only.md) | ADR-0010, WFIP-0003 |
| 2026-10-14 | [Graphify on ww3-gpu's own code: build cost, query cost, what it misses](2026-10-14-graphify-on-ww3-gpu.md) | ADR-0007 revision |
| 2026-10-15 | [ST4 translated to Kokkos, eight routines in parallel, not regtested](2026-10-15-st4-kokkos-translation.md) | #45 |
| 2026-10-15 | [W3SRCE translated to Kokkos with its three Fortran source terms, not regtested](2026-10-15-w3srce-kokkos-translation.md) | #42 |
| 2026-10-16 | [Propagation (PR3 with UQ) translated to Kokkos, six routines, nothing run](2026-10-16-propagation-kokkos-translation.md) | #42 |
| 2026-10-16 | [W3WAVE support routines translated to Kokkos; the two translation units joined on one branch](2026-10-16-w3wave-support-kokkos-translation.md) | #42 |
| 2026-10-16 | [W3WAVE support unit finished, W3MAP3 and W3MAPT added, every launcher built for CUDA](2026-10-16-w3wave-support-finished-pr3-maps.md) | #42 |
| 2026-10-16 | [NOAA's operational switches translated to Kokkos; what the reviews found in WW3](2026-10-16-noaa-ops-kokkos-translation.md) | #42, PR #152 |
| 2026-10-16 | [ST0, ST1, ST2, ST3, ST6, FLX1-5 and SWL translated to Kokkos, one agent per routine](2026-10-16-st-flx-swl-kokkos-translation.md) | #42, PR #157 |
| 2026-10-16 | [The 92 easiest routines left in Fortran translated to Kokkos, one agent per routine](2026-10-16-easy-batch-kokkos-translation.md) | #42, PR #159 |
| 2026-10-16 | [W3WAVE's support routines wired, a master Kokkos flag, and the pin-move checkpoint](2026-10-16-w3wave-support-wiring-checkpoint.md) | #42 |
| 2026-10-15 | [The ST4 checkpoint, first half: byte-identical on ww3_ts1 and bench_small, the matrix running](2026-10-15-st4-checkpoint.md) | #45, ADR-0011 |
| 2026-10-14 | [Matrix entry 16 (`ww3_ts1 -g ST4_T500`): the Kokkos DIA fails `nccmp-tol`, and the Fortran alone does too](2026-10-14-hoff-matrix-entry16.md) | WFIP-0003 |
| 2026-10-15 | [Matrix entries 51 and 54 (`ww3_ts3`, ST1): the same amplification as entry 16](2026-10-15-hoff-matrix-entries51-54.md) | WFIP-0003 |
| 2026-10-15 | [Matrix entries 6 and 10 (`ww3_tp2.15`, 5 km grid and ST6): the same amplification as entry 16](2026-10-15-hoff-matrix-entries6-10.md) | WFIP-0003 |
| 2026-10-14 | [The Kokkos DIA byte-identical inside WW3: `AF11` used the `-O0` chain of `x**11`](2026-10-14-snl1-bitwise-af11.md) | WFIP-0003, PR #120 |
| 2026-10-14 | [The first published ai-memory page, and `memory/`](2026-10-14-memory-publish.md) | ADR-0009 |
| 2026-10-15 | [The OpenMP entries of the regtest matrix: 25 of 25 byte-identical, with nesting allowed](2026-10-15-hoff-matrix-omp.md) | WFIP-0003, PR #120 |
| 2026-10-17 | [The ST4 regtest matrix of 2026-10-15, stopped at entry 91: 81 entries compared, 0 files different](2026-10-17-st4-matrix-partial.md) | #42, ADR-0011 |
| 2026-10-17 | [WW3's Fortran with glibc's fma builds and with its sse2 builds: byte-identical on two cases](2026-10-17-glibc-fma-builds-ww3.md) | #42 |
| 2026-10-17 | [`ww3_shel` with the resident Kokkos preset against pure NOAA WW3: one timed run on the CPU](2026-10-17-resident-timing-cpu-gpu.md) | #42, WFIP-0005 |
| 2026-10-17 | [W3XYP3 and W3KTP3 wired into WW3, batched, byte-identical on the CPU](2026-10-17-prop3-wiring.md) | #42, PR #173 |
| 2026-10-17 | [The source-term inputs kept on the device (WFIP-0005 unit 4), and why unit 5 waits](2026-10-17-resident-unit4.md) | #42, WFIP-0005 |
| 2026-10-17 | [A mutation audit of the resident-step pieces: which deliberate breakages the CPU checks catch](2026-10-17-mutation-audit.md) | #42, WFIP-0005 |
| 2026-10-17 | [Handover: the `goal/42-gpu-fast` integration branch, stopped for another session](2026-10-17-gpu-fast-handover.md) | #42, WFIP-0005 |
| 2026-10-18 | [The resident preset on WW3's regtest inputs: refused by every matrix.base switch, passed with the lab switch's source terms](2026-10-18-resident-regtest-lab-switch.md) | #42, WFIP-0003 |
| 2026-10-18 | [The resident preset under MPI: refused by design; SRCE and KTP3 alone run, one entry differs](2026-10-18-resident-mpi-lab-switch.md) | #42, WFIP-0003 |
| 2026-10-18 | [Where the Kokkos resident run of `full` spends its wall time on the CPU](2026-10-18-resident-profile.md) | #42, WFIP-0005 |
| 2026-10-18 | [Five bit-neutral speed-ups of the resident preset: three built, two checked, one Fortran change tested](2026-10-18-resident-five-speedups.md) | #42, WFIP-0005 |
| 2026-10-18 | [The CUDA build of `ww_kokkos` and of the fork for the resident preset, build only: 51 nvcc warnings, none in a wired part](2026-10-18-cuda-build-only.md) | plan 2026-10-18-002 U5, ADR-0014 |
| 2026-10-18 | [The boundary and track outputs read only their columns of the resident `VA`](2026-10-18-resident-output-readers.md) | #42, WFIP-0005 |
| 2026-10-18 | [`ww3_multi` and the resident `VA`: the defect reproduced, column syncs at the exchanges, no read at `W3WAVE`'s return](2026-10-18-ww3-multi-resident-va.md) | plan 2026-10-18-002 U1 + U7, WFIP-0005 |
| 2026-10-18 | [`W3CPRT` on the resident `VA`: partitioning without copying the spectrum back](2026-10-18-cprt-resident.md) | plan 2026-10-18-002 U9, WFIP-0005 |
| 2026-10-18 | [U3 on the integrated pin: the resident serial, OMPG, `ww3_multi` and `ww3_tnc1` entries; the restart pair designed, not run](2026-10-18-u3-regtests-v2.md) | plan 2026-10-18-002 U3, #191 |
| 2026-10-18 | [Strict mode sees `W3OUTG`'s Fortran fallback, stops only where a run names its parts, and the missed-sync poison is on by default](2026-10-18-strict-outg-poison.md) | #191 review findings 1 to 3 |
| 2026-10-18 | [One thread of the resident `W3SRCE` batch: 91 % in the port's own code, 9 % in libm](2026-10-18-srce-lanes-s0-profile.md) | plan 2026-10-18-005 S0, #197 |
| 2026-10-18 | [Handover of goal `abbb0456`: what #191 delivered, the open branches (the review follow-up, plan 006, the Fortran A/B harness), what waits on the owner, the traps met](2026-10-18-goal-abbb0456-handover.md) | PR #191, PR #198 |
| 2026-10-18 | [`W3SIN4`'s stress scan with one sea point per vector lane: bit-identical, 5.1 % off the one-thread `W3SRCE` kernel](2026-10-18-srce-lanes-sin4.md) | plan 2026-10-18-005 L2 |
| 2026-10-18 | [Handover of goal `c3e7eecf`: the NOAA record and its ten-run median, plan 005 up to L2 (#199), what waits on the owner, the traps met](2026-10-18-goal-c3e7eecf-handover.md) | PR #197, PR #199 |
| 2026-10-18 | [`W3SDS4` with one sea point per vector lane: bit-identical, 19 % off the one-thread `W3SRCE` kernel after L2](2026-10-18-srce-lanes-sds4.md) | plan 2026-10-18-005 L3 |
| 2026-10-18 | [`W3XYPUG` and `W3XYPFSN2` on Kokkos give the Fortran's bytes on `ww3_tp2.6`, 2 of 2 entries; `KTP3` and the source terms not exercised there](2026-10-18-xypug-tp2.6.md) | #196, ADR-0016 |
| 2026-10-19 | [`ww3_tp2.6` rerun on the rebased pin `aa382393`: `W3XYPUG` and `W3XYPFSN2` still give the Fortran's bytes, 2 of 2 entries](2026-10-19-xypug-tp2.6-rebased.md) | #196, ADR-0016 |
| 2026-10-19 | [`W3XYPUG` and `W3XYPFSN2`: four bit-neutral speed-ups behind switches, 0/36 and 0/38 files different, kernel 0.82 times at 32 threads](2026-10-19-xypug-speedups.md) | #196, ADR-0016 |
| 2026-10-29 | [What "WW3 7.14" means for ondaseventos: metocean/WW3 `7.14.mos-92e2cf6` is NOAA of 2023 plus MetOcean commits that change ST4; the image builds, the fork stays on NOAA](2026-10-29-metocean-ww3-714-mos.md) | plan 2026-10-29-001 |
| 2026-12-04 | [`OUTG` uses `INIT_GET_ISEA` under `MPI`](2026-12-04-mpi-m4-outg.md) | MPI plan M4 |
| 2026-12-04 | [The second restart stream reads the resident `VA` on the host](2026-12-04-mpi-m5-restart.md) | MPI plan M5 |
| 2026-12-04 | [`ww3_multi` under MPI: the point-output `VA` read is by column](2026-12-04-mpi-m7-multi-point-sync.md) | MPI plan M7 |
| 2026-12-04 | [The PDLIB block solver runs on Kokkos with its MPI hooks in Fortran](2026-12-04-mpi-m6-pdlib-block-solver.md) | MPI plan M6 |
| 2026-12-04 | [CUDA build sweep: what compiles for CUDA after resident, MPI and REF1](2026-12-04-cuda-build-sweep.md) | #42 |
| 2026-12-04 | [CPU validation phase: the merged port replayed against the Fortran](2026-12-04-cpu-validation-phase.md) | #42 |
| 2026-12-04 | [The PDLIB explicit paths run on Kokkos](2026-12-04-m6b-pdlib-explicit.md) | MPI plan M6b |
| 2026-12-04 | [The node-local rank reaches the shim: M8 without launcher help](2026-12-04-m8-local-rank.md) | MPI plan M8 |
| 2026-12-04 | [The matrix excuses the port's own banner lines (`port_banner`)](2026-12-04-port-banner-rule.md) | #42 |
| 2026-12-04 | [health grows h2 and h3 on the owner's runner piabrota3](2026-12-04-health-piabrota3.md) | #267 |
| 2026-12-04 | [Per-output `VA` sync under `MPI` without blanket whole-spectrum reads](2026-12-04-mpi-m8-device-bind-resident-outputs.md) | #42, #269 |
| 2026-12-04 | [Resident `W3ULEV` and asymmetric CPU-MPI vs GPU-CUDA comparison](2026-12-04-resident-ulev-and-compare.md) | #42 |
| 2026-12-04 | [Resident `BT4`, `IC1`, and `IS1` in `W3SRCE` plus OpenMP and MPI vs CUDA compare recipes](2026-12-04-resident-bt4-ic1-is1-compare.md) | #42 |
| 2026-12-04 | [Audit of output, restart and multi-grid spectrum reads under `MPI`](2026-12-04-mpi-audit-spectrum-reads.md) | #278, #42 |
| 2026-12-04 | [Static verification of `ww3gpu_lab_switch` overlays on parallel and grid keys](2026-12-04-verify-lab-switch-overlays.md) | #302 |
| 2026-12-04 | [MPI-07 audit: forcing and propagation writes to the resident spectrum](2026-12-04-mpi-audit-spectrum-writes.md) | #279, MPI plan |
| 2026-12-04 | [MPI regtest cases mapped to Kokkos parts (configure and list only)](2026-12-04-mpi-cases-kokkos-parts.md) | #281, #42 |
| 2026-12-04 | [Detecting a Kokkos path that never ran in the regtest matrix](2026-12-04-detect-kokkos-never-ran.md) | #295, #286 |
| 2026-12-04 | [Static check of PDLIB implicit solver callback signatures across the Fortran and C++ boundary](2026-12-04-pdlib-callback-signatures.md) | #296 |
| 2026-12-04 | [Trace GPU device IDs after the single-run launcher masks each rank](2026-12-04-trace-gpu-device-ids.md) | #297 |
| 2026-12-04 | [Map explicit MPI part flags across the runner and regtest matrix](2026-12-04-map-mpi-part-flags.md) | #298 |
| 2026-12-04 | [Verification of CPU thread division among local MPI ranks](2026-12-04-verify-cpu-threads-mpi.md) | #299 |
| 2026-12-05 | [IC4 under MPI: build evidence and runtime eligibility](2026-12-05-ic4-mpi-build-audit.md) | #289 |
| 2026-12-05 | [MPI CPU and CUDA validation handoff](2026-12-05-mpi-validation-handoff.md) | #331 |
| 2026-12-04 | [Static check of `WW_KOKKOS_XYP3_DEVICE_MPI` visibility across both halves of a pair](2026-12-04-check-cuda-aware-flag.md) | #305 |
| 2026-12-05 | [XYP3 device MPI opt-in: current runner trace and synthetic rank check](2026-12-05-xyp3-device-mpi-runner.md) | #337 |
| 2026-12-04 | [Verify coastal forcing inputs before MPI validation assignment](2026-12-04-verify-coastal-forcing-inputs.md) | #306, #281 |
| 2026-12-04 | [Build-only MPI sweep driver and initial CPU evidence](2026-12-04-mpi-build-only-sweep.md) | #335 |
| 2026-12-05 | [MPI CPU and CUDA build-only sweeps completed: all switch variants linked](2026-12-04-mpi-build-only-sweep.md#completion-update-2026-12-05) | #335 |
| 2026-12-05 | [TR1 MPI build audit and shallow-water case](2026-12-05-mpi-tr1-build-audit.md) | #288 |
| 2026-12-05 | [MPI BT4 build and case-input audit](2026-12-05-mpi-bt4-build-audit.md) | #290 |
| 2026-12-05 | [Per-part execution evidence in MPI matrix rows](2026-12-05-mpi-part-execution-evidence.md) | #334, MPI-41 |
| 2026-12-05 | [W3XYP3 static league scheduling, unmeasured on CUDA](2026-12-05-xyp3-static-schedule.md) | #348, PR #354 |
| 2026-12-05 | [W3XYP3 copies and clears with one team barrier, CUDA timing pending](2026-12-05-xyp3-copy-clear-fusion.md) | #348 |
| 2026-12-05 | [W3XYP3 fuses three same-range zero fills, CUDA timing pending](2026-12-05-xyp3-zero-fill-fusion.md) | #348 |
| 2026-12-05 | [MPI case coverage manifest](2026-12-05-mpi-coverage-manifest.md) | #339 |
| 2026-12-05 | [CUDA architecture preset outcomes](2026-12-05-cuda-architecture-presets.md) | #341, MPI-48 |
| 2026-12-05 | [H100 preset: current-pin configure and compile handoff](2026-12-05-h100-preset-handoff.md) | #301, MPI-26 |
| 2026-12-05 | [Structured MPI CPU and CUDA executable build evidence](2026-12-05-structured-mpi-executables.md) | #277 |
| 2026-12-05 | [CUDA W3SRCE team-size tuning hook and device libm sweep](2026-12-05-cuda-srce-team-size.md) | #347, #350 |
| 2026-12-05 | [CUDA W3SRCE parity discrepancy: static diagnosis stopped at the output boundary](2026-12-05-cuda-srce-parity-static-diagnosis.md) | #350 |
| 2026-12-05 | [CUDA W3SDS4 team scratch: overlap traced, stride-safe on main, now guarded](2026-12-05-cuda-srce-scratch-guard.md) | #350 |
| 2026-12-05 | [MPI matrix summary metadata](2026-12-05-mpi-summary-metadata.md) | #330, MPI-42 |
| 2026-12-05 | [Current interpretation of matrix execution evidence](2026-12-05-current-kokkos-execution-evidence.md) | #295, #334 |
| 2026-12-05 | [Team-parallel CUDA W3SRCE and register/stack reduction](2026-12-05-cuda-srce-team-parallel.md) | #367 |
| 2026-12-05 | [MPI REF1 build and resident-source audit](2026-12-05-mpi-ref1-build-audit.md) | #287 |
| 2026-12-05 | [Multi-grid point output binds and syncs the resident grid only when needed](2026-12-05-mpi37-resident-va-read-fix.md) | #328, #278 |
| 2026-12-05 | [IC1/IS1 MPI build evidence and source gates](2026-12-05-mpi-ic1-is1-build-audit.md) | #291 |
| 2026-12-04 | [Arithmetic flags in the OpenMP and CUDA MPI builds](2026-12-04-mpi-arithmetic-compiler-flags.md) | #303 |
| 2026-12-05 | [Arithmetic flags in the OpenMP and CUDA MPI builds: current-pin refresh](2026-12-05-mpi-arithmetic-compiler-flags-refresh.md) | #303 |
| 2026-12-05 | [Forcing and propagation writes to the resident VA: no missing call-site sync](2026-12-05-mpi36-resident-va-write-audit.md) | #332 |
| 2026-12-05 | [Strict CUDA serial replay for ST4 and NL1](2026-12-05-strict-cuda-serial-replay.md) | #350 |
| 2026-12-05 | [CUDA W3SIN1 wind-direction parity](2026-12-05-cuda-w3sin1-parity.md) | #350, #400 |
| 2026-12-05 | [Strict CUDA replay of the remaining ST1 failures](2026-12-05-cuda-st1-postmerge-replay.md) | #350, #400 |
| 2026-12-06 | [Serial OpenMP replay, CUDA progress and five resident batches](2026-12-06-serial-matrix-and-cuda-resident-batches.md) | #350, WFIP-0003 |
| 2026-12-06 | [Resident CUDA matrix validation](2026-12-06-resident-cuda-validation.md) | WFIP-0003, #416 |
| 2026-12-06 | [Strict resident propagation parity](2026-12-06-resident-propagation-parity.md) | WFIP-0003, #400 |
| 2026-12-06 | [Six-hour quarter-degree runtime comparison](2026-12-06-quarter-degree-runtime-comparison.md) | #429, #430 |
| 2026-12-21 | [Software binary64 in the resident SYCL forecast](2026-12-21-resident-sycl-softfloat.md) | WFIP-0010, PR #510 |
