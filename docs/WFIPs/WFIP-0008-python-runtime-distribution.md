# WFIP-0008: Python distribution for prebuilt WW3-GPU runtimes

| | |
|---|---|
| **Status** | Draft |
| **Author** | Matheus Hoffmann |
| **Created** | 2026-12-15 |
| **Deliverable** | D6 |
| **Related** | [PR #452](https://github.com/h0ffmann/ww3-gpu/pull/452), [hosted Python runtime plan](../plans/2026-12-15-002-hosted-python-runtime-plan.md) |
| **Effort** | M: package the binding and verify a model runtime separately |
| **Gain** | proposal: let the lab reuse the runner from Python and reproduce the runtime build |
| **Effort vs Gain** | do next: validate the interface and archive on Linux before selecting a hosted target |
| **Depends on** | A matching Linux runtime and access to the target GPU for device validation |
| **Blocked by** | none |
| **Risk** | A wheel can import even when a native binary cannot load on the notebook host. |

### Readiness

| | |
|---|---|
| **Manually reviewed** | no |
| **Written by** | Matheus Hoffmann, with an agent |
| **Tasks** | none needed: the verification checklist records the remaining work |
| **Tests** | Python invocation tests and Linux archive fixture in §7 |
| **Spec-kit** | [specs/008-python-runtime-distribution/spec.md](../../specs/008-python-runtime-distribution/spec.md) |
| **Issues** | not filed: Draft |

## 1. Summary

Expose the WW3-GPU runner to CPython through PyO3. Distribute the binding
and the prebuilt model runtime separately so the laboratory can run cases
from Python. This proposal records the implementation in PR #452 and the
checks required before distributing a hosted GPU runtime.

## 2. Motivation

The existing CUDA image stages its prebuilt programs under
`/opt/ww3-gpu/prebuilt` and enters the Bash runner (v,
[`Dockerfile.cuda`](../../docker/Dockerfile.cuda)). A notebook needs a Python
entry point and a runtime compatible with its Linux host and GPU. A
working model bundle for a managed notebook remains unverified (⚠).

## 3. What changes for the reader

The shell invocation `bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --kokkos resident`
has this Python counterpart for a compatible prebuilt runtime:

```python
from ww3_gpu import run

run("/opt/ww3-gpu", case="smoke", gpu=True, kokkos="resident")
```

## 4. Sources and dependencies reviewed

### Python packaging

The binding depends on PyO3 and builds with Maturin (v,
[`Cargo.toml`](../../python/Cargo.toml) and
[`pyproject.toml`](../../python/pyproject.toml)). Choose the stable CPython
application binary interface so wheels can serve multiple Python versions
on each tested platform.

### Native runtime

Use the existing CUDA image and prebuilt branch of the runner (v,
[`Dockerfile.cuda`](../../docker/Dockerfile.cuda) and
[`ww3-gpu.sh`](../../scripts/ww3-gpu.sh)). Treat the Linux library baseline,
GPU architecture, CUDA driver and redistribution terms as properties of
each native build.

## 5. Design

`run()` exposes case options. `run_cli()` passes a sequence of tokens to
the runner. Prebuilt mode supplies a binary prefix in the child environment.
The exporter copies the prepared model tree and resolved libraries while
keeping the Linux loader, glibc and NVIDIA driver on the host.

CI uses a digest-pinned Maturin image on hosted Linux. It builds a source
archive, rebuilds and audits the wheel, imports it for tests, and checks
the archive fixture with standard Linux executables. CI outputs are
temporary. Model execution, GPU validation and distribution require a
separate decision.

## 6. Parity and physics impact

None. This proposal uses the existing model executable, switches and
comparisons. The interface and archive checks exercise packaging and
argument forwarding.

## 7. Verification plan and definition of done

- [x] Built a macOS wheel and source archive with `maturin build --release --locked` and `maturin sdist` from `python/`.
- [x] Passed the Python invocation suite with `python -m unittest discover -s python/tests -v`, using the extracted wheel on `PYTHONPATH`.
- [x] Checked archive relocation and rejection cases with `docker run --rm --pull=never -v "$PWD/python:/project:ro" ubuntu:24.04 bash /project/tests/test_bundle_runtime.sh`.
- [x] Passed the [Python distribution workflow](../../.github/workflows/python-distribution.yml) on Linux x86-64. The [PR #452 CI run](https://github.com/h0ffmann/ww3-gpu/actions/runs/49586940965) audited the wheel built from the source archive, passed the Python invocation suite, and passed the runtime archive fixture (v, 2026-12-15).
- [ ] Export a candidate from the target CUDA image and pass `bash bundle-runtime.sh check <runtime>` on the target notebook.
- [ ] In an owner-authorized validation phase, run the Python smoke case and record the existing runner's comparison verdict.
- [ ] Record the release compatibility matrix, archive checksums, and licence and corresponding-source review before distributing artifacts.

## 8. Risks, limitations, and honest caveats

The archive check covers discoverable executable dependencies and driver
visibility. Libraries loaded during execution and kernel coverage for
the assigned GPU still need validation. The Linux wheel tag describes
the binding. The model bundle has its own compatibility limits.

## 9. Alternatives considered

A single wheel carrying the CUDA model would couple Python builds to the
model's driver, redistribution and runtime matrix. A container-only
interface would leave managed notebooks without a direct Python import.
Keeping the shell runner alone would leave each Python user to reproduce
its argument and environment handling.

## 11. Open questions

- Which hosted GPU and Linux image should receive the first native
  validation? **Default:** The owner selects a concrete notebook target
  before the first runtime release.

## Appendix

### Checked live

- [Maturin registry image](https://github.com/orgs/PyO3/packages/container/package/maturin),
  2026-12-15 (v). `docker buildx imagetools inspect ghcr.io/pyo3/maturin:v1.16.0`
  returned the image index and its Linux x86-64 manifest.

### Not checked

- Loading the actual CUDA bundle and running a case on a hosted GPU (⚠).
- Redistribution review of the native archive (⚠).
