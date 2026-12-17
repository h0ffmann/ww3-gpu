# What the RTX 4090 accelerated in WAVEWATCH III

17 December 2026. Matheus Hoffmann, Pedro Veras Guimarães (UFSC) and Pedro
Cruz (UFRJ) describe the original member in [Wave models on GPUs](https://aixiv.online/abs/2611.01104).
The [project bibliography](../../README.md) connects this work to
[Ikuyajolu et al.](https://doi.org/10.5194/gmd-16-1445-2023) and the
[Fortran porting study](https://arxiv.org/abs/2606.11356).

## What was timed

(v) One 241 × 41 quarter-degree member ran on an Intel Core i9-14900
(24 physical cores, 32 logical CPUs) and one GeForce RTX 4090 on Ubuntu.
The timer covers the single-grid executable `ww3_shel`. Grid preparation,
compilation, NetCDF conversion and plotting fall outside it. The CPU runs
the Fortran driver, host routines and file I/O. The GPU executes ported
C++ kernels through Kokkos. Resident refers to the wave spectrum.
The [24-hour notebook](../../notebooks/24h-quarter-degree-benchmark.ipynb)
and [seven-day notebook](../../notebooks/7d-quarter-degree-benchmark.ipynb)
record configuration and the checks to run before launching. The
[custom-grid example](../../notebooks/custom-grid-forecast.ipynb) covers
other inputs. These measurements apply to this uniform-wind case only.

Recompute the medians and ratios from the repository root (v).

```sh
uv run --locked --project notebooks --python 3.12 papermill notebooks/speedups.ipynb /tmp/speedups.ipynb -k python3
uv run --locked --project notebooks --python 3.12 papermill notebooks/runtime-comparison.ipynb /tmp/comparison.ipynb -k python3
```

## Comparing the same forecast

Divide each named Fortran median by the hybrid CUDA median for the same
member. Round the ratio once to two decimal places. The
[speedups notebook](../../notebooks/speedups.ipynb) records full source pins.

- (v) The [original 8 m/s member](2026-12-06-quarter-degree-24h-cuda-spot.md)
  gives 75.020 / 6.020 = 12.46× for NOAA and 136.990 / 6.020 = 22.76× for
  MetOcean. The later four-efficiency-core run restricted NOAA to four
  threads. Its 80.64× ratio cannot represent all 32 logical CPUs.
- (v) The [new 10 m/s member](../../notebooks/executed/local-24h-32vcpu/summary.tsv)
  used three repeats each. NOAA OpenMP took 65.151 s, MetOcean MPI 108.730 s,
  Kokkos OpenMP 31.180 s and Kokkos CUDA 5.560 s. The same-CPU comparison
  gives 2.09× versus NOAA. CUDA gives 11.72× versus NOAA and 19.56× versus
  MetOcean. The two Fortran builds use different parallel decompositions.
- (v) The [seven-day run](../../notebooks/executed/local-seven-day/summary.tsv)
  used ten repeats per runtime. MetOcean 7.14, 32 MPI ranks, took 219.885 s
  against 25.085 s for CUDA, giving 8.77×. The earlier restricted case selected
  MetOcean. NOAA won the later 24-hour comparison. ⚠ A seven-day NOAA speedup
  remains unknown.

(v) The two new input directories differed only in the forecast and output
stop dates. The [day boundaries](../../notebooks/executed/local-seven-day/day-boundaries.txt)
illustrate why linear extrapolation fails. In one MetOcean run, day one
took about 103 s and the next six together took 112 s. One CUDA run took
about 5 s and 19 s respectively. These are whole-second progress timestamps.
⚠ A causal explanation needs per-step profiling. The two benchmark drivers
also ran at different revisions and system loads.

## Correctness and operational cost

(v) Compare the [24-hour grid files](../../notebooks/executed/local-24h-32vcpu/grid-validation.tsv)
and [seven-day grid files](../../notebooks/executed/local-seven-day/grid-validation.tsv).
CUDA matched the Fortran path in the same executable byte for byte on
`out_grd.ww3` at both horizons. NOAA also matched CUDA in the 24-hour run.
MetOcean differed at both horizons. ⚠ The field-level cause remains open.
Regtest pending ⚠ for these timings.

(v) The [discussion with Ricardo Campos](2026-12-16-seven-day-benchmark-discussion.md)
motivated repeated runs and mean lines. The [schedule](../../notebooks/executed/local-seven-day/forecast-schedule.csv)
uses mean elapsed seconds for four cycles daily. It counts 124 launches in
the selected month and 1,460 in the year. The [BRL rental projection](../../notebooks/executed/local-seven-day/gpu-rental-projection-brl.csv)
applies dated quotes and billing increments. ⚠ Provisioning, storage, data
transfer, power at the wall and an available purchase quote are needed for
a complete cost comparison.

## Engineering implications

(v) The [port ledger](../../kokkos/PORT_STATUS.md) distinguishes 344 translated
routines, 91 wired and 28 with regression evidence. A profile share from
another grid cannot establish GPU residency here. The [comparison notebook](../../notebooks/runtime-comparison.ipynb)
gives effort ranges as planning assumptions. Kokkos shares numerical source
across CPU and GPU. Reduction order, device math, MPI and host writes to
resident data still require separate review. The [generated CUDA files](../../CUDA.md)
cover one boundary loop with CPU and GPU entry points. ⚠ Neither a standalone
CUDA forecast nor a CPU-free runtime has been measured.

## Independent review

GPT-6.3 Astra assembled the analysis. GPT-6.2 Astra independently recomputed
the median ratios and reviewed the two grid comparison records. Both reached
the same ratios and file-level conclusions. The models reviewed the same
archived measurements. Independent experimental replication remains open ⚠.

## Where the GPU spent time

(v) Three Nsight Systems 2025.3.2 replays of the seven-day resident member
matched the same-executable Fortran native grid by SHA-256. Each trace
contained 2,191 kernel launches. The median sum of kernel durations was
22.460 s. The largest spatial propagation kernel accounted for 58.3–58.6%
of summed kernel durations. The source-term kernel accounted for 28.3–28.6%
and the leading spectral propagation kernel for 12.5–12.6%. See the
[per-trace totals](2026-12-17-kernel-times.tsv). These percentages use summed
kernel durations as their denominator. Concurrent kernels can overlap.

To reproduce the grouping, use the prepared seven-day member in a fresh
working directory for each replay. Set WW3_SHEL to the absolute CUDA
executable path. Use the pinned toolchain and driver libraries. The
input directory needs the matching mod_def.ww3, ST4TABUHF2.bin and namelists.

```sh
export CUDA_VISIBLE_DEVICES=0 OMP_NUM_THREADS=32 OMP_DYNAMIC=FALSE OMP_PROC_BIND=false
export WW_KOKKOS_ALL=0 WW_KOKKOS_VA_POISON=1 WW_KOKKOS_VA_COUNT=1
export WW_KOKKOS_SRCE=1 WW_KOKKOS_XYP3=1 WW_KOKKOS_KTP3=1 WW_KOKKOS_OUTG=1
export WW_KOKKOS_IOPE=1 WW_KOKKOS_UPDV=1 WW_KOKKOS_CPRT=1
nsys profile --trace=cuda,nvtx --sample=none --cpuctxsw=none -o trace "$WW3_SHEL"
nsys stats --report cuda_gpu_kern_sum,cuda_api_sum,cuda_gpu_mem_time_sum --format csv trace.nsys-rep
```

(v) Nsight Compute 2025.3.1 returned ERR_NVGPUCTRPERM for both the basic
set and LaunchStats. The driver restricts performance counters to
administrators. ⚠ Occupancy, memory bandwidth and instruction bottlenecks
remain unknown. The spatial kernel is the first candidate to investigate.
The trace cannot predict the speedup of a rewrite.

(v) The [24-hour samples](../../notebooks/executed/local-24h-32vcpu/cuda-telemetry-peaks.csv)
and [seven-day samples](../../notebooks/executed/local-seven-day/cuda-telemetry-peaks.csv)
both recorded 1,576 MiB of model VRAM. Device-wide memory includes other
applications. The short runs produced 26–27 samples each at about 200 ms
intervals. These are sampled peaks. A resident spectrum can coexist with
output field transfers. Device sync requests alone do not measure wait time.

## Wall-time diagnostics and thermal stops

(v) The CPU package reached the 90 °C cutoff on the first diagnostic and
91 °C on a second attempt with passive waiting. Both were stopped. The
six completed diagnostic runs used affinity 16–31 on the efficiency cores,
`OMP_WAIT_POLICY=PASSIVE` and `GOMP_SPINCOUNT=0`. Each produced a native grid
identical to its same-executable reference. These diagnostics have different
affinity from the headline 32-vCPU timings.

(v) Median GPU-active fractions were 78.06% for [24 hours](../../notebooks/executed/local-24h-32vcpu/wall-shares.csv)
and 78.69% for [seven days](../../notebooks/executed/local-seven-day/wall-shares.csv).
A host range marked launch through exit. Overlapping kernels, copies and
memory sets counted once inside that interval. The remainder includes waits
and I/O. Linux wait4 accounting gives CPU seconds across threads, equivalent
to about one logical CPU during each replay. The scheduler trace was
unavailable. ⚠ Exact CPU-only and simultaneous fractions are unknown.

```sh
python3 - <<'PY'
from pathlib import Path
from statistics import median
import csv
for path in Path("notebooks/executed").glob("local-*/wall-shares.csv"):
    with path.open() as stream:
        rows = list(csv.DictReader(stream))
    for name in ("gpu_active_pct", "no_traced_gpu_pct", "cpu_one_core_pct"):
        print(path.parent.name, name, round(median(float(r[name]) for r in rows), 2))
PY
```

## RTX 4090 roadmap

The target is a complete numerical time step on one GPU for the measured
case. Define the interval from initialized device state through the last
step. Count every enabled numerical operation, including forcing updates
and boundary work. A passing run has zero CPU numerical fallbacks and zero
whole-spectrum transfers for coherence. Record initial uploads and requested
output and restart reads separately. The host still launches work and
handles files. This definition does not require continuous GPU utilization.
Expand the claim to additional grids and switches only after recording their
own evidence.

### Open issues and dependencies

(v) Issue titles and states checked 17 December 2026. Recheck with
`gh issue list --state open --limit 500 --json number,title`. The
agent-ready marker describes scope. Prerequisites still apply.

| Stage | Agent-ready issues | Other issues and decisions | Evidence to advance |
| --- | --- | --- | --- |
| Establish the baseline | [#486](https://github.com/h0ffmann/ww3-gpu/issues/486) sync counters, [#487](https://github.com/h0ffmann/ww3-gpu/issues/487) output traffic, [#489](https://github.com/h0ffmann/ww3-gpu/issues/489) timing provenance | [#282](https://github.com/h0ffmann/ww3-gpu/issues/282) blocked MPI diagnostic | Same member, compiler, switches, device, affinity and revision recorded for both paths |
| Protect numerical parity | [#350](https://github.com/h0ffmann/ww3-gpu/issues/350) check the source-term discrepancy at current pins | [#400](https://github.com/h0ffmann/ww3-gpu/issues/400) broader validation campaign | Reproduce or resolve the old discrepancy before tuning. Keep validation findings separate from timing |
| Finish Kokkos residency | [#279](https://github.com/h0ffmann/ww3-gpu/issues/279) and [#332](https://github.com/h0ffmann/ww3-gpu/issues/332) audit host writes | [#285](https://github.com/h0ffmann/ww3-gpu/issues/285) blocked placement work for MPI extensions | Trace state ownership, fallback counts, poison checks, transfer bytes and restart consistency |
| Tune one kernel at a time | [#347](https://github.com/h0ffmann/ww3-gpu/issues/347) source terms, then [#348](https://github.com/h0ffmann/ww3-gpu/issues/348) spatial propagation, under [#367](https://github.com/h0ffmann/ww3-gpu/issues/367) | Reconcile the earlier full-case profile with the new member before changing priorities | Repeat uninstrumented runs and keep a change only with parity and a reproducible elapsed-time gain |
| Build the native CUDA path | [#488](https://github.com/h0ffmann/ww3-gpu/issues/488) check generated source drift | ⚠ A standalone solver and driver still need design and implementation | Build without Kokkos, select the native implementation explicitly, prove each required kernel ran and produce the same outputs |
| Extend coverage | [#337](https://github.com/h0ffmann/ww3-gpu/issues/337) CUDA-aware MPI path | [#405](https://github.com/h0ffmann/ww3-gpu/issues/405), [#406](https://github.com/h0ffmann/ww3-gpu/issues/406), [#407](https://github.com/h0ffmann/ww3-gpu/issues/407) validation tracks, [#408](https://github.com/h0ffmann/ww3-gpu/issues/408) outliers | Keep the single-card verdict separate from MPI and unstructured-grid coverage |

### Native CUDA milestones and optimization constraints

1. Inventory kernels actually called on the structured member. The existing
   PDLIB boundary flag export alone cannot drive it. Start with one active
   loop, preserving one-based indexing, strides, precision and dependency order.
2. Share device buffers and streams across propagation, source terms and
   output packing. Preserve host-write ownership and synchronize the subset
   written. Instrument CPU fallbacks by routine and record bytes by direction.
3. Sweep block sizes and test coalesced access across independent sea points.
   Evaluate graph capture for stable launch sequences only after measuring
   CPU launch gaps. Remove a fence only with a producer-consumer ordering proof.
   Keep `-ffp-contract=off`, `--fmad=false`, matching transcendental functions
   and the original per-point reduction sequence. Reject fast math, reassociated
   sums, reordered atomics and widened tolerances.
4. Compare Fortran and each accelerator path in a matched executable before
   removing dependencies. Require byte-identical gridded output and applicable
   point and restart files. Investigate the first differing step. For an
   independent native build, archive the exact reference executable and
   inputs and repeat the file comparisons. Report any remaining Fortran
   linkage separately from GPU residency.
5. Time the same 24-hour and seven-day workload with the same workers and
   output cadence. Report all repeats, median speedup by named baseline,
   device activity, temperature, and memory. A sixth row is justified only
   when a distinct runnable implementation passes the same checks.
