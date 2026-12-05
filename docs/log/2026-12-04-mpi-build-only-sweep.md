# Build-only MPI sweep driver and initial CPU evidence

(v, checked 2026-12-04) This issue adds a sequential build-only sweep for the seven MPI switch variants in #333: base, REF1, TR1, IC4, BT4, IC1/IS1, and PDLIB. It records the main commit, WW3 gitlink and checkout, switch, build command, exit code, build directory, executable path and SHA-256, and the executable's MPI/CUDA dynamic dependencies. The driver removes a prior `ww3_shel` before each build so a failed build cannot be credited with a stale executable. It never starts WW3.

The inspected source was `3a708028847924d5ff7411d7aa1cbab5152083be`; the WW3 submodule was `30cd099928291f671ce137b561971e7768ce763a` (`git rev-parse HEAD`, `git -C WW3 rev-parse HEAD`).

## Driver and self-test

(v) Run the complete CPU and CUDA sweep with:

```sh
just mpi-build-sweep
```

The default stores `meta.tsv`, `summary.tsv`, one build log, and one `ldd` capture per backend and switch under `build/mpi-build-sweep/<UTC timestamp>/`. Select one backend and an explicit output directory with:

```sh
bash scripts/mpi-build-sweep.sh --backend cpu --output build/mpi-build-sweep/issue-335-cpu
```

The fake-runner self-test exercises all 14 backend/variant combinations, injects one CPU/TR1 build failure, verifies that later variants still run, and checks captured link evidence. Reproduce it with:

```sh
bash scripts/mpi-build-sweep.sh --self-test
```

It passed: `mpi-build-sweep.sh --self-test: ok (14 builds recorded; later variants continued after injected failure)` (v).

## Build evidence captured so far

(v) Command:

```sh
bash scripts/mpi-build-sweep.sh --backend cpu --output build/mpi-build-sweep/issue-335-cpu
```

The base CPU MPI switch (`switch_lab_mpi`) built with exit 0. Its executable was
`build/ww3-gpu-openmp/ww3/bin/ww3_shel`, SHA-256
`9cdaeffd92b68756064207be6eada28447b0a1d3bb4991c670e284290a0ccb8b`; `ldd` resolved Open MPI
5.0.11 libraries, including `libmpi.so.40`, in the pinned Nix store. The command output and full dependency capture are in `build/mpi-build-sweep/issue-335-cpu/cpu/base/`.

⚠ The sweep was stopped during the next CPU build at the request of the coordinating task, so the remaining six CPU variants and seven CUDA variants have not been built. No WW3 executable was run, no regtest was run, and no CUDA device execution occurred. Run `bash scripts/mpi-build-sweep.sh --output build/mpi-build-sweep/issue-335-complete` to capture the remaining results and a complete summary.

## Validation

(v) These gates passed:

```sh
bash -n scripts/mpi-build-sweep.sh
bash scripts/mpi-build-sweep.sh --self-test
nix develop "$PWD/picasso/labs/pratico#pratico" --command shellcheck scripts/mpi-build-sweep.sh
git diff --check
```
