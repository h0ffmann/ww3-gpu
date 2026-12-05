# Build-only MPI sweep driver and initial CPU evidence

(v, checked 2026-12-04) This issue adds a sequential build-only sweep for the seven MPI switch variants in #333: base, REF1, TR1, IC4, BT4, IC1/IS1, and PDLIB. It records the main commit, WW3 gitlink and checkout, switch, build command, exit code, build directory, executable path and SHA-256, and the executable's MPI/CUDA dynamic dependencies. The driver removes a prior `ww3_shel` before each build so a failed build cannot be credited with a stale executable. It never starts WW3.

The inspected source was `3a708028847924d5ff7411d7aa1cbab5152083be`; the WW3 submodule was `30cd099928291f671ce137b561971e7768ce763a` (`git rev-parse HEAD`, `git -C WW3 rev-parse HEAD`).

## Driver and self-test

(v) Run the complete CPU and CUDA sweep with:

```sh
bash scripts/mpi-build-sweep.sh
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


## Completion update (2026-12-05)

(v, checked 2026-12-05) The full build-only sweep completed successfully on both backends. Commands:

```sh
bash scripts/mpi-build-sweep.sh --backend cpu --output build/mpi-build-sweep/issue-335-complete/cpu
bash scripts/mpi-build-sweep.sh --backend cuda --output build/mpi-build-sweep/issue-335-complete/cuda
```

Both commands recorded seven variants with exit code 0 and a fresh `ww3_shel` executable per row. The CPU executables resolve Open MPI 5.0.11 (`libmpi.so.40`). The CUDA executables resolve Open MPI 5.0.11, CUDA runtime `libcudart.so.12`, and `libcuda.so.1` from the CUDA toolkit's `lib/stubs/` directory. The latter is link-time evidence only; it is not an installed GPU driver. Each exact executable SHA-256 and dynamic-library evidence is in the per-backend `summary.tsv`; `ldd.txt` and build logs are beside each row under `build/mpi-build-sweep/issue-335-complete/`.

The worktree was based on `origin/main` at `3a708028` (`git merge-base HEAD origin/main`); the sweep metadata records source commit `eeba0151076ffdf141082e4bcabdc0a4a0aea539` (`git rev-parse HEAD`) and WW3 gitlink/checkout `30cd099928291f671ce137b561971e7768ce763a` (`git ls-tree HEAD WW3`, `git -C WW3 rev-parse HEAD`). The driver used `WW3GPU_MPI_RANKS=1` and `--build-only`; WW3 was not run, no regtest was run, and no GPU executable was launched.

| Variant | CPU exit | CPU `ww3_shel` SHA-256 | CUDA exit | CUDA `ww3_shel` SHA-256 |
|---|---:|---|---:|---|
| base (`switch_lab_mpi`) | 0 | `9cdaeffd92b68756064207be6eada28447b0a1d3bb4991c670e284290a0ccb8b` | 0 | `7a5da0de9b01a1d81bb2298fe163fcf27f82d19c61bc925636d7a47667476d7e` |
| REF1 (`switch_lab_mpi_ref1`) | 0 | `d7a3e44b2ce115d0c566ccf63034bd227a3f4909c54f10ec00b90059287fe8c8` | 0 | `bb53ac66df59be0a58c87769d687adc3a0292f8b3366e2cdcb5daf2ec8e63719` |
| TR1 (`switch_lab_mpi_tr1`) | 0 | `48a2c9b43f7420df1e50758daeffe915c54337ca94256d380aa4f585f72a6692` | 0 | `963908244d70bdc20c689656db8e7a50993a312777af2a1fb5df987aa2a0bcfc` |
| IC4 (`switch_lab_mpi_ic4`) | 0 | `354ed34f7d4137fbc33373ceed4a62c5a1dc45a2e9d71f459dbe5cd90dc7d12f` | 0 | `787804179f5a14c8c106f5cec7709cbdc687ec1f10e34a8ec1767154fc83711a` |
| BT4 (`switch_lab_mpi_bt4`) | 0 | `9eebff4ab4ef65758e9b80eda8a85626319b095981059341b3b5bbab17ff190e` | 0 | `3e5f5b8d7c45ddabfa40a6bfbcae30831ae128a976447ad14e32eed76114188b` |
| IC1/IS1 (`switch_lab_mpi_ic1_is1`) | 0 | `e854bc68e91e073327e159171b0e39894d0e553971d9b8becc795e2cf1548aea` | 0 | `adcaa052c6eeba2fb78a2144d97397a16002d656a91b1a14554a990cd78b48d3` |
| PDLIB (`switch_lab_pdlib`) | 0 | `f4975fa2ac8fa5a4291eee021594403e2dc2f38d793cd6f1aecc617395265bc0` | 0 | `7493e25d05884ce43ca0d9614d475886f395461f3eaf25801a748dcbfe4d7a67` |

The completion sweep supersedes the pending status above. Reproduce all fourteen builds with the two commands at the start of this update; the commands write detailed output to the listed directories.
