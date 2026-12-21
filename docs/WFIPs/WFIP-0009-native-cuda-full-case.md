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
Time the standalone forecast process from invocation through the final raw grid
write using `/usr/bin/time`. Prepare inputs and export NetCDF outside that interval.
(v) The baseline runner brackets `ww3_shel` with timestamps and runs `ww3_ounf`
afterward. For rental scenarios that include NetCDF delivery, record the export
time separately and include it in the billed duration. Use fresh run directories
and profile separately.

### Full-case port inventory

(v) The runner loads [bench_small](../../kokkos/tests/fixtures/bench_small),
enables hourly significant wave height output, and selects
[`switch_lab_ompg`](../../switches/switch_lab_ompg) for the archived timed build.
The fixture uses homogeneous wind and the timed runner has no `ww3_strt` namelist
for this case. The following entry points were checked in WW3 at
`cd057c92bee0775f176203b4edec5b35be400f58`. They bound the implementation work.
A standalone execution trace is pending ⚠.

| Operation | Pinned source | Standalone work |
|---|---|---|
| Grid and initial model state | `model/src/ww3_shel.F90:1946`, `model/src/w3initmd.F90:750,1115` | Read the prepared grid on the host. Reproduce initial model arithmetic on the device. |
| Time advancement | `model/src/ww3_shel.F90:2584`, `model/src/w3wavemd.F90:1164` | Reproduce time and step selection on the device. |
| Homogeneous wind and wind update | `model/src/ww3_shel.F90:2134`, `model/src/w3wavemd.F90:1255–1269` | Port homogeneous forcing setup. Reuse [the wind update arithmetic](../../kokkos/src/ww_kokkos/updt_uwnd.hpp) for the applicable branch. |
| Spectral and spatial propagation | `model/src/w3wavemd.F90:1895,2107,2324` | Reuse [the CUDA propagation arithmetic](../../kokkos/cuda/generated/K_prop3.cu) and supply the coefficient and index state it currently receives through the shims. |
| Source integration | `model/src/w3wavemd.F90:2466,2559` | Reuse [the CUDA source integration arithmetic](../../kokkos/cuda/generated/K_srce.cu) after reproducing its input and scratch state. |
| Significant wave height and output | `model/src/w3wavemd.F90:2763,2767,2962` | Reuse [the CUDA field calculation](../../kokkos/cuda/generated/K_outg.cu), then serialize the raw grid records on the host. |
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
  `cmake --build build/ww3-cuda --target ww3_cuda`. This box requires forecast execution through final raw grid output.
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

### Existing output comparisons

(v) On 2026-12-21, file comparisons against the saved OpenMP Fortran run gave
the following results. The OpenMP archive's `perf.tsv` identifies a dirty tree
at `7a993e3` with WW3 at `5123f40d`. The CUDA diagnostic is a separate archive.
These are comparisons of saved files, and the original timing series and
standalone output still need separate comparisons ⚠.

| Saved output | Raw grid | NetCDF |
|---|---|---|
| OpenMP Kokkos, all three repeats | identical | identical |
| NOAA | identical | different bytes |
| CUDA diagnostic with host-spectrum poisoning, Fortran path | identical | identical |
| CUDA diagnostic with host-spectrum poisoning, Kokkos path | different bytes | different bytes |

Set `WW3GPU_RUNS` to the parent directory of the saved runs to repeat these checks.

```bash
ref="$WW3GPU_RUNS/ww3-gpu-full-openmp/fortran"
diagnostic="$WW3GPU_RUNS/cuda-diagnostic-full-current-poison-on/ww3-gpu-full-cuda"
for run in "$WW3GPU_RUNS"/ww3-gpu-full-openmp/{kokkos,kokkos-2,kokkos-3} \
  "$WW3GPU_RUNS/ww3-noaa-full" "$diagnostic"/{fortran,kokkos}; do
  for file in out_grd.ww3 ww3.field.nc; do
    if [ -s "$ref/$file" ] && [ -s "$run/$file" ]; then
      cmp "$ref/$file" "$run/$file"
      printf 'cmp exit=%s %s/%s\n' "$?" "$run" "$file"
    else
      printf 'missing or empty %s/%s\n' "$run" "$file"
    fi
  done
done
```

### Standalone initialization

(v) The `ww3_cuda` target builds from CUDA and does not link the WW3 Fortran
runtime. Its first implementation reads the prepared full-case grid header
and allocates the calm spectrum on one device. Forecast time stepping is
pending ⚠. In the lab CUDA shell:

```bash
cmake -S kokkos/cuda -B build/wfip-0009-pinned -DCMAKE_CUDA_ARCHITECTURES=89
cmake --build build/wfip-0009-pinned --target ww3_cuda
build/wfip-0009-pinned/ww3_cuda --inspect-grid "$CASE_DIR"
```

(v) The saved full-case grid passes inspection. A truncated header and a calm
initialization request with a restart file both fail before CUDA setup.
(v) On 2026-12-21 the owner supervised the RTX 4090 initialization and
clock check. The device computed the schedule for the pinned hourly output
case. The final step number and time agree with the saved Fortran log.
The serializer constructs the initial field from the calm-start condition.
The calculation of subsequent wave spectra is pending ⚠.

```bash
export CUDA_VISIBLE_DEVICES=0
exe=build/wfip-0009-pinned/ww3_cuda
"$exe" --inspect-clock "$CASE_DIR"
tail -24 "$CASE_DIR/log.ww3"
out=$(mktemp -d)
"$exe" --initialize-only "$CASE_DIR" "$out/initial"
cmp -n "$(stat -c %s "$out/initial")" "$out/initial" "$CASE_DIR/out_grd.ww3"
```

### Initial raw grid output

(v) The standalone raw grid serializer writes the model header, time, output
flags, map and significant wave height. A host-side round trip passed `cmp`
for the complete saved OpenMP Fortran file when the serializer received its
archived height values. This checks serialization. The forecast must compute
its own fields before comparison against the archived reference.

The optional `INITIAL_GRID` argument to `--initialize-only` requests the calm
start frame. This mode requires the same owner-supervised CUDA execution as
device initialization. Later forecast frames and standalone parity are pending ⚠.

### Build checked

(v) In the lab CUDA shell, the existing target built with CUDA 12.9.86 for
the RTX 4090. It produces a static boundary-loop library. The forecast computation in §7 still has to be implemented.

```bash
cmake -S kokkos/cuda -B build/wfip-0009-pinned -DCMAKE_CUDA_ARCHITECTURES=89
cmake --build build/wfip-0009-pinned
```

### Not checked

- Standalone execution, parity, wall time and rental quote ⚠.
