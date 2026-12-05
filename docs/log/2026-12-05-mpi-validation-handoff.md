# MPI CPU and CUDA validation handoff

Date, author, issue #331. Root pin and WW3 gitlink checked on 2026-12-05 with
`git rev-parse HEAD` and `git ls-tree HEAD WW3`: `f5bcf364b8ea5100d692df98c0684f3524c9dd53`
and `30cd099928291f671ce137b561971e7768ce763a` (v). The `WW3/` checkout was
not initialized in this worktree, so the gitlink is the pinned reference used
by this record.

## Question

What sequence lets the owner use the existing MPI build, case, launch, transfer,
and transport evidence to validate CPU and CUDA runs without treating a build
or static audit as runtime proof?

## What was done

Added an ordered handoff to [`RUN_COMMAND_202611.md`](../RUN_COMMAND_202611.md#mpi-validation-handoff-2026-12-05).
It starts with build-only and evidence review, then CPU MPI at one and two
ranks, the strict MPI matrix, and owner-supervised CUDA MPI with one device
per local rank. The proposed commands and evidence to capture are in that
section. No WW3 regtest or GPU command was run for this documentation task (v,
task activity).

The handoff links to these records, checked in the current `main` tree (v,
`git ls-files` and file reads, 2026-12-05):

- Case-to-part map: [`2026-12-04-mpi-cases-kokkos-parts.md`](2026-12-04-mpi-cases-kokkos-parts.md).
- Launch flags and device placement: [`2026-12-04-map-mpi-part-flags.md`](2026-12-04-map-mpi-part-flags.md), [`2026-12-04-trace-gpu-device-ids.md`](2026-12-04-trace-gpu-device-ids.md), and [`2026-12-04-verify-cpu-threads-mpi.md`](2026-12-04-verify-cpu-threads-mpi.md).
- Resident spectrum writes and reads: [`2026-12-04-mpi-audit-spectrum-writes.md`](2026-12-04-mpi-audit-spectrum-writes.md) and [`2026-12-04-mpi-audit-spectrum-reads.md`](2026-12-04-mpi-audit-spectrum-reads.md).
- CUDA-aware transport option: [`2026-12-04-check-cuda-aware-flag.md`](2026-12-04-check-cuda-aware-flag.md) and [`2026-12-04-m8-local-rank.md`](2026-12-04-m8-local-rank.md).

Build evidence is now in `main` after PRs #343 to #346 merged on 2026-12-05
(v, `git log origin/main --grep='pull request #34[3-6]'`): the [14-row CPU/CUDA
build sweep](2026-12-04-mpi-build-only-sweep.md), [CPU MPI toolchain
provenance](2026-12-05-cpu-mpi-toolchain-provenance.md), [installed Kokkos MPI
check](2026-12-05-installed-kokkos-mpi-check.md), and [PDLIB MPI callback
build](2026-12-04-pdlib-mpi-cuda-build.md). The generated case coverage
manifest is in draft [PR #351](https://github.com/h0ffmann/ww3-gpu/pull/351),
pending integration ⚠. Its report records 342 MPI command templates, 181 with
unknown guards (`python3 scripts/mpi_case_coverage.py`, at that PR's commit).
These are source-template inventory rows; the manifest does not claim that
each row is selected by the runtime matrix or proves a Kokkos part executed
(v, report and script scope). Per-part execution evidence is in open draft
[PR #349](https://github.com/h0ffmann/ww3-gpu/pull/349), pending integration
(v, PR state checked 2026-12-05).

## Result

The handoff provides build-only CPU and CUDA commands, same-case CPU commands
at one and two ranks, strict MPI matrix commands, and supervised CUDA commands
with one visible device per local rank (v, reviewed against `scripts/mpi-build-sweep.sh`,
`scripts/ww3-gpu.sh`, `justfile`, and `docs/WFIPs/WFIP-0003-kokkos-regtest-matrix.md`).
The build sweep runs with one rank and `--build-only`; the 14 successful build
results are recorded in its linked report, not reproduced in this documentation commit.
No model run, strict matrix pass, CUDA-aware transport run, or transfer-count
result is claimed here (⚠).

## What it changes

The owner can follow the sequence in `RUN_COMMAND_202611.md` after opening the
validation phase. Review the merged per-part execution evidence and case
coverage manifest before runtime work. Keep `WW3/` read-only, retain strict
byte comparison, and record each runtime result at its actual commit and
machine.

## Update (2026-12-05)

PR #349, which added per-part build, selection, banner, and count evidence, has
merged to `main` (v, `git log origin/main --grep='pull request #349'`, checked
2026-12-05). That report is now available at
[`2026-12-05-mpi-part-execution-evidence.md`](2026-12-05-mpi-part-execution-evidence.md).
Its runtime evidence still requires the owner validation phase ⚠. The coverage
manifest in draft PR #351 remains pending integration ⚠.

## Update (2026-12-05)

PR #351, which adds the generated case coverage manifest, also merged to
`main` (v, `git log origin/main --grep='pull request #351'`, checked
2026-12-05). The manifest is now available in the tree. Its rows still describe
source command templates; runtime matrix selection remains unverified until
the owner validation phase ⚠.
