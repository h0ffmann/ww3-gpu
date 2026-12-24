# WFIP index

Wave Forecaster Improvement Proposals: the design docs of this lab's non-trivial changes, written
before they are built, each tied to a deliverable the project proposal promised
(`pubs/proposal/pt/06-objective.md`, `08-schedule.md`). The shape is [`TEMPLATE.md`](TEMPLATE.md);
the process is the [`wfip` skill](../../.agents/skills/wfip/SKILL.md); `scripts/wfip.py` generates
every table below from the WFIP files and CI fails when they are stale (`just wfip check`).

Statuses: Draft → Accepted → Implemented (or Rejected / Superseded). Postponed stops the work
without rejecting it; the Status row names the date and the reason, and the WFIP returns to Draft
when the reason no longer holds. A WFIP built in stages
carries `Partially implemented (tasks a–b of N — #PR)` in its own Status row. The **DoD** column is
the ticked share of the checklist in each WFIP's §7, so "Implemented" and "6/6" say the same
thing from two sources.

This index is the project's progress report: each tagged release archives it on Zenodo with the
source, and `just wfip status --since <tag>` prints what changed for the release notes
(`.agents/skills/release/SKILL.md`).

## Proposal deliverables

The six specific objectives of the proposal and the schedule rows that deliver them
`(v)` [`06-objective.md`](../../pubs/proposal/pt/06-objective.md),
[`08-schedule.md`](../../pubs/proposal/pt/08-schedule.md), read 2026-10-08. A WFIP's
**Deliverable** row names one or more of these ids; `wfip.py check` rejects any other.

| ID | Deliverable | Objective | Due |
|---|---|---|---|
| D1 | Frozen operational configuration of each case and a reproducible benchmark with the metric (run time per forecast hour) | 1 | 10–11/2026 |
| D2 | Performance profile of the reference run per routine and per phase, with one and several MPI ranks | 2 | 11/2026 |
| D3 | Measured gain of the compile, configuration and modern-Fortran steps, each with its parity check, and the best build documented for the lab | 3 | 12/2026–02/2027 |
| D4 | The validation infrastructure WW3 lacks: a field-by-field comparator with versioned tolerances and per-routine unit tests with captured inputs | 4 | 11/2026–01/2027 |
| D5 | C++/Kokkos kernels in profile order, validated on CPU against the Fortran, measured on the H100, and the operation decision | 5 | 03–04/2027 |
| D6 | Tools, results and recommendations published so the lab can repeat the measurements; the final report | 6 | 04–05/2027 |

## Proposals

<!-- wfip-index:start -->
| WFIP | Title | Status | Created | Deliverable | Effort | Verdict | DoD |
|---|---|---|---|---|---|---|---|
| [WFIP-0001](WFIP-0001-weathernext3-wind-rtx4090.md) | WW3 samples driven by WeatherNext 3 wind on an RTX 4090 box | Postponed (2026-10-15, ADR-0011) | 2026-10-08 | D1, D6 | M | do next | 0/6 |
| [WFIP-0002](WFIP-0002-lab-as-a-book.md) | The lab as a book: compiled from the repository, built in CI, released with each version | Superseded by [ADR-0023](../ADRs.md#adr-0023), 2026-11-11: the course and the book were removed (partially implemented before, item 1 of 7, 2026-10-09) | 2026-10-08 | D6 | L | do next, in slices | 1/7 |
| [WFIP-0003](WFIP-0003-kokkos-regtest-matrix.md) | The Kokkos DIA through WW3's own regtest harness, on the h0ffmann/WW3 fork | Implemented (2026-10-15) | 2026-10-14 | D4, D5 | M | do next | 7/7 |
| [WFIP-0005](WFIP-0005-device-resident-step.md) | The device-resident time step: `VA` lives on the GPU, only forcing in and output out | Draft | 2026-10-17 | D5 | L | do when the batched `W3SRCE` shim lands | 0/8 |
| [WFIP-0006](WFIP-0006-device-libm-bits.md) | The device computes glibc's libm bits: routing the port's per-point math through `ww::libm` | Partially implemented (units 1–4 of 5, #178, on `main` with #179; 2026-10-17) | 2026-10-17 | D5 | M | do when WFIP-0005's units have merged | 0/8 |
| [WFIP-0007](WFIP-0007-openrig-port-factory.md) | The port runs 24/7 on an OpenRig of omp seats, with claims so no routine is worked twice | Draft | 2026-11-11 | D5 | L | do next | 0/8 |
| [WFIP-0008](WFIP-0008-python-runtime-distribution.md) | Python distribution for prebuilt WW3-GPU runtimes | Draft | 2026-12-15 | D6 | M | do next | 4/7 |
| [WFIP-0009](WFIP-0009-native-cuda-full-case.md) | Standalone CUDA WW3 on one RTX 4090 | Draft | 2026-12-21 | D1, D6 | L, a new executable and a port of the remaining model operations | do next in slices, starting with the computation still on the host | 5/6 |
| [WFIP-0010](WFIP-0010-intel-sycl.md) | Run WAVEWATCH III on Intel GPUs with Kokkos SYCL | Accepted | 2026-12-21 | D1, D6 | L | do next | 1/5 |
<!-- wfip-index:end -->

## Coverage

Which deliverable has a WFIP behind it, and which has none yet. A deliverable with no WFIP is not
late; it means its work has not been designed here yet.

<!-- wfip-coverage:start -->
| Deliverable | WFIPs | Implemented |
|---|---|---|
| D1 | [WFIP-0001](WFIP-0001-weathernext3-wind-rtx4090.md), [WFIP-0009](WFIP-0009-native-cuda-full-case.md), [WFIP-0010](WFIP-0010-intel-sycl.md) | 0/3 |
| D2 | none yet | 0/0 |
| D3 | none yet | 0/0 |
| D4 | [WFIP-0003](WFIP-0003-kokkos-regtest-matrix.md) | 1/1 |
| D5 | [WFIP-0003](WFIP-0003-kokkos-regtest-matrix.md), [WFIP-0005](WFIP-0005-device-resident-step.md), [WFIP-0006](WFIP-0006-device-libm-bits.md), [WFIP-0007](WFIP-0007-openrig-port-factory.md) | 1/4 |
| D6 | [WFIP-0001](WFIP-0001-weathernext3-wind-rtx4090.md), [WFIP-0002](WFIP-0002-lab-as-a-book.md), [WFIP-0008](WFIP-0008-python-runtime-distribution.md), [WFIP-0009](WFIP-0009-native-cuda-full-case.md), [WFIP-0010](WFIP-0010-intel-sycl.md) | 0/5 |
<!-- wfip-coverage:end -->

## Dependency graph

Drawn from the **Blocked by** rows only; **Depends on** is prose and is never parsed.

<!-- wfip-graph:start -->
_No WFIP declares a **Blocked by** relationship yet._
<!-- wfip-graph:end -->
