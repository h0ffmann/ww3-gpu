# Full WW3 regtest coverage on OpenMP and CUDA

Expand coverage to every translated routine in the pinned port ledger on both
runtimes. Reuse WW3's own regtests through the existing strict CTest driver.
Use a standard-library Python launcher to schedule independent jobs based on
measured temperature and available resources.

## Inventory and target

The [README](../../README.md) counts routines. On the checked `origin/main` (`c84b4799`)
snapshot, 344 routines were translated, 91 were wired and 28 counted as
regtested (v). The 28 are an aggregate ledger count and need a backend-specific
evidence audit before they can be credited to either backend. The target is
344 routines × 2 runtimes = 688 routine/backend obligations. The 253 translated
but unwired routines require wiring before a run can validate their C++ path.

Reproduce the baseline with these commands. Retain the returned commits in the
campaign record.

~~~sh
git rev-parse origin/main
git ls-tree origin/main WW3
git show origin/main:kokkos/PORT_STATUS.md | awk -F'|' '
  $2 ~ /^ (translated|ported|regtested) $/ && $3 ~ /%/ {print $2, $5}
'
~~~

The test matrix counts configurations. For example, a selector-only check of
the WW3 pin `cd057c92bee0775f176203b4edec5b35be400f58` with physics `ANY`
and no extra switch words returned 363 serial, 50 OpenMP and 344 MPI entries
(v). The 344 MPI configurations are a separate count. This selector excludes
unsupported combinations such as ST4 with FLX5. A configuration may exercise
several translated routines. A routine may need several configurations to
cover the supported paths through it.

~~~sh
# Use a checkout with WW3 at cd057c92bee0775f176203b4edec5b35be400f58.
cat > /tmp/ww3-coverage-count.cmake <<'CMAKE'
cmake_minimum_required(VERSION 3.22)
include("${ROOT}/regtests/cmake/ww3gpu_common.cmake")
set(reg "${ROOT}/WW3/regtests")
foreach(kind serial omp mpi all)
  ww3gpu_select_entries(E "${reg}/bin/matrix.base" "${reg}" "${kind}" ANY)
  list(LENGTH E_TESTS n)
  message("${kind} ${n}")
endforeach()
CMAKE
cmake -DROOT="$PWD" -P /tmp/ww3-coverage-count.cmake
~~~

## 1. Build the coverage manifest

- [ ] Freeze the WW3 and ww3-gpu commits, regtest data revision and toolchain.
  Read the translated and wired rows from [the port ledger](../../kokkos/ports.tsv).
  Create one record per routine and backend with the required switch variants,
  WW3 matrix IDs, proof of execution and strict result artifact. Reconcile
  the manifest to 344 unique routine IDs and 688 unique pairs.
- [ ] Import historical results only where the pins, backend, executed path
  and strict verdict can be verified. Keep stale evidence for context.
  Mark rows as unwired, missing a WW3 case, unsupported configuration, ready,
  failed or passed. Report those counts separately for OpenMP and CUDA.
- [ ] Rank the ready configurations by uncovered obligations and expected
  wall time, using measured durations as they become available. Include
  serial, OpenMP and MPI deployments, structured and unstructured grids,
  restart and multigrid where the routine depends on them. Use identical
  input, physics, precision, ranks and threads for the Fortran and C++ paths.

## 2. Start the ready batch and schedule by temperature

- [ ] Start with a previously passing resident serial entry on each backend.
  Measure build time, run time, process memory, GPU memory and temperatures.
  Use the existing CTest commands and entry artifacts in
  [the matrix driver](../../regtests/CMakeLists.txt). Verify that each case
  has an isolated run directory and that shared build setup completes before
  launching entries. Share a build only for the same backend, effective
  switches, source, toolchain and compile flags.
- [ ] Add a Python launcher using only the standard library. Use
  `subprocess.Popen` for each existing CTest shard and poll it from the
  scheduler. Assign explicit CPU affinities, OpenMP threads and MPI ranks.
  Read CPU package sensors from Linux sysfs and query NVIDIA GPU temperature
  and memory in one `nvidia-smi` call per sampling interval. Use the smallest
  independent shard that leaves enough time for builds, logs and resume.
- [ ] Increase concurrency one slot at a time while temperatures remain
  below configured launch limits and RAM and device memory have headroom.
  Stop admitting work when a launch limit is crossed. Resume below a lower
  threshold after a cooldown. At a configured hard ceiling, terminate only
  the relevant launched process groups and record the interrupted jobs.
  Hold admissions if a required sensor stops reporting. Start at one job per
  GPU and increase only if measured throughput improves. Account for build
  threads and MPI ranks in the CPU budget.
- [ ] Save every completed verdict atomically. Resume interrupted shards
  and skip completed rows for the same pinned configuration. Print new
  coverage, throughput and estimated remaining wall time after the pilot.
  Keep the 24-hour timing benchmark isolated from the validation jobs.
  Wall time for the full campaign is unmeasured (⚠).

## 3. Close gaps in reviewable batches

- [ ] Keep the ready matrix running on its allocated host while wiring
  unwired routines in dependency order and using the committed profile to
  prioritize batches. Keep WW3 Fortran physics read-only. Confirm that
  CUDA reaches the intended device code for device routines. For host-only
  helpers, record that they ran on the host within the CUDA configuration.
- [ ] Require a nonzero routine counter or equivalent per-routine trace in
  a compatible case. A case that silently falls back to Fortran gives no
  C++ coverage. Where a WW3 case or deployment is missing, document the gap
  and identify an existing WW3 regtest that can exercise the path. Keep the
  row open until that evidence exists.
- [ ] Require `WW3GPU_STRICT=ON` and the same-executable Fortran comparison.
  Preserve `test.comp` results and the driver's documented Fortran
  self-variation and port-banner classifications. Use `nccmp-tol` for
  diagnosis. A Kokkos-only byte difference blocks the affected row.
  See [the comparison driver](../../regtests/cmake/run_entry.cmake).

## Completion

Both backend ledgers contain 344 passing routine IDs with execution evidence
and the required strict WW3 comparisons. Publish the case counts separately,
including each exclusion and its reason. Update the generated port score and
README counts from verified evidence. The 24-hour performance notebooks
remain a separate measurement.
