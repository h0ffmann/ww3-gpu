# Python wheel and native runtime bundle fixture

15 December 2026, Codex, [hosted Python runtime plan](../plans/2026-12-15-002-hosted-python-runtime-plan.md).

## Question

Can the binding and the native runtime be tested as separate artifacts on
the available host?

## What was done

Apple Silicon macOS, main base `0e26b0ed731e016e2322369f8a3dbf4f9bda3285`
with the local Python changes. Built the wheel and source archive with
`maturin build --release --locked` and `maturin sdist` from `python/`.
Extracted the wheel and ran `python -m unittest discover -s python/tests -v`
from the repository root with the extraction directory on `PYTHONPATH`,
`WW3_GPU_TEST_ROOT=$PWD`, and GNU `sed` on `PATH`.

Ran the archive fixture in the cached Ubuntu 24.04 image on Linux arm64.

```sh
docker run --rm --pull=never -v "$PWD/python:/project:ro" ubuntu:24.04 \
  bash /project/tests/test_bundle_runtime.sh
```

## Result

(v) The macOS wheel imported and the Python suite passed. The runner help
test fails with BSD `sed` and passes with GNU `sed`. The archive fixture
relocated a bundle of Linux test programs, checked dependencies, and
rejected an existing output archive, a mismatched architecture and an
incomplete runtime.

## What it changes

A Linux wheel build and an export from the actual CUDA runtime image remain
unverified (⚠). No wave case was executed.
