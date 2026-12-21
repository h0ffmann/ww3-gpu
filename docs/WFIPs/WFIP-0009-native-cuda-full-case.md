# WFIP-0009: Standalone CUDA WW3 on one RTX 4090

| | |
|---|---|
| **Status** | Draft |
| **Author** | h0ffmann |
| **Created** | 2026-12-21 |
| **Deliverable** | D1, D6 |
| **Related** | [Full-model timing](../WW3_FULL_MODEL_TIMING_202612.md), [WFIP-0005](WFIP-0005-device-resident-step.md) |
| **Effort** | L, a new executable and a port of the remaining model operations |
| **Gain** | proposal, reproducible timing and per-run pricing for a single GPU |
| **Effort vs Gain** | do next in slices, starting with the computation still on the host |
| **Depends on** | Pinned full-case inputs and references, CUDA toolchain, one RTX 4090 |
| **Blocked by** | none |
| **Risk** | A change in operation order or device math can break byte parity. |

### Readiness

| | |
|---|---|
| **Manually reviewed** | no |
| **Written by** | h0ffmann, with an agent |
| **Tasks** | pending design review |
| **Tests** | WW3 regtests and full-case byte comparisons in §7 |
| **Spec-kit** | none |
| **Issues** | not filed: Draft |

## 1. Summary

Build a standalone CUDA executable for the existing `full` case. Run all model
arithmetic on a single RTX 4090 and use verified end-to-end wall time for a
per-run rental projection.

## 2. Motivation

(v) The [full-model benchmark](../WW3_FULL_MODEL_TIMING_202612.md) includes a host
Fortran driver. The [native forecast replay](../../CUDA.md#native-forecast-replay)
uses generated CUDA kernels within that driver and measures separate workloads.
The standalone `full` runtime is unmeasured ⚠.

## 3. What changes for the reader

The full-case timing data gains a standalone CUDA row with the three raw wall
times and their median. Each figure that compares the full-case runtimes, and
both README renderings, use that same measurement. Timing figures for other
workloads require separate measurements of those workloads.

## 4. Sources and dependencies reviewed

- (v) [Full-case reproduction commands and revisions](../WW3_FULL_MODEL_TIMING_202612.md)
  define the input, workload and output checks. Treat each compiler and source
  revision as part of its benchmark.
- (v) The [generated CUDA build](../../kokkos/cuda/CMakeLists.txt) builds a static
  library. The [native replay](../../notebooks/profiling/native_forecast.py)
  launches a hybrid executable. Reuse its device arithmetic where equivalent.
- (v) `nvidia-smi -L` on 2026-12-21 identified one RTX 4090. The new runtime's
  thermal behavior and wall time on that device are pending ⚠.

## 5. Design

Add a standalone CMake executable under `kokkos/cuda/`. Use CUDA translation
units for the runtime and device code. Keep WW3 source read-only. Start with an
inventory of each operation reached by the pinned `full` case, including model
initialization, forcing interpolation, update and time-step control, propagation,
source integration and output-field calculations. Identify each operation by its
pinned Fortran call site and mark where it executes.

The host handles file parsing and serialization, CUDA setup, launches and
synchronization. Move model arithmetic and model-dependent time-step decisions
to the device. Reject unsupported switches and requested output fields at startup.
Keep the spectrum resident through the time loop. Transfer forcing inputs and
the results required for output.

Use the original case inputs, simulation clock, output schedule and file formats.
Time the standalone process from invocation through the final output write using
`/usr/bin/time`. Prepare inputs outside the timed interval, matching the baseline
timing boundary. Use a fresh run directory each time and profile separately.
Archive device identity, revisions, compile options, raw times and output hashes.

## 6. Parity and physics impact

Preserve Fortran operation order, use `--fmad=false`, and reuse device math that
reproduces the reference implementation where available. Compare every output
of each standalone replay with the pinned Fortran reference. Apply the existing
`test.comp` rules for files the reference itself writes differently on repeat runs.
Compare the same grid and NetCDF outputs against the archived benchmark series
where the configurations and artifacts match. Report each reference and file
independently. In particular, the MetOcean pin is a separate implementation
reference. Inspect a byte difference before using any tolerance as a diagnostic.

## 7. Verification plan and definition of done

- [ ] Built the standalone target for the RTX 4090 with
  `cmake -S kokkos/cuda -B build/ww3-cuda -DCMAKE_CUDA_ARCHITECTURES=89` and
  `cmake --build build/ww3-cuda --target ww3_cuda`. The target is proposed here.
- [ ] Saved a separate Nsight Systems CUDA and CPU profile and checked each
  model operation in the call-site inventory against the runtime trace.
- [ ] Saved three completed wall times under `CUDA_VISIBLE_DEVICES=0` using
  `/usr/bin/time` and the original full-case inputs. Recorded their median.
- [ ] Ran WW3's `test.comp` against the matched Fortran reference for each replay
  and used `cmp` on `out_grd.ww3` and `ww3.field.nc` against each available benchmark
  reference. Saved a per-file comparison, including any unavailable references.
- [ ] Published the median in the timing data and regenerated all full-case
  timing figures. Linked the raw runs, parity verdicts and reproduction commands.
- [ ] Calculated single-GPU rental cost per run as median wall seconds divided
  by 3600 times the hourly RTX 4090 rate, with the rate and billing assumptions
  recorded. Applied full billing increments where required.

## 8. Risks, limitations, and honest caveats

A standalone entry point still uses a host process for CUDA and file access.
Its host overhead counts toward wall time. A measurement for `full` describes
that case and its output configuration. Archive files from different revisions
may vary in format or metadata even when individual fields agree.

## 9. Alternatives considered

The hybrid executable supports the current workload and provides a baseline.
Its Fortran time loop makes it unsuitable for the standalone row. A kernel-only
timer measures selected device work and cannot provide billable process time.

## 11. Open questions

- How broadly should the executable accept WW3 configurations?
  **Default:** support the pinned `full` case first and fail on unsupported inputs.
- Which rental rate applies?
  **Default:** publish cost as a function of the hourly rate until a quote and
  its billing increment are identified.

## Appendix

### Checked live

- 2026-12-21, local `nvidia-smi -L` and repository sources at `197a063`.

### Not checked

- Standalone execution, parity, wall time and rental quote ⚠.
