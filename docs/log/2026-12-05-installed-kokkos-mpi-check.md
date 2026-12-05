# A reusable check for MPI dependencies in installed Kokkos packages

Date, agent, issue #340 (MPI-49), 2026-12-05. Source repository pin: `3a708028847924d5ff7411d7aa1cbab5152083be` (`origin/main`); WW3 gitlink: `30cd099928291f671ce137b561971e7768ce763a` (v, commands below).

## Question

Can a small repeatable check establish that the installed CPU and CUDA `ww_kokkos` packages and their Kokkos CMake dependency metadata do not introduce MPI link dependencies or unresolved MPI API symbols, while leaving WW3's Fortran-side MPI integration intact?

## What was done

Added `scripts/check-kokkos-package.sh`. It checks the installed `ww_kokkos` package's CMake config and target exports, the supplied Kokkos CMake package directory, and undefined symbols in `libww_kokkos.a`. It detects CMake `find_package`/`find_dependency` calls for MPI, imported MPI targets, and undefined symbols with the `MPI_`, `PMPI_`, `mpi_` or `pmpi_` prefixes. Its `--self-test` builds a temporary fake package and archive, proves the clean fixture passes, and proves four injected MPI dependencies fail (v, script and commands below).

The package evidence came from the OpenMP and CUDA install prefixes in the issue #303 worktree. That worktree was at `65d42f20e134269f605f72e277cdd276c59a8e0c`; its only paths changed since this baseline were an issue #303 log entry and its log index row, so the source code matched (v, commands below). Inspection used installed exports and archives, not the WW3 executable. The main commit and WW3 gitlink at pickup were verified with:

```sh
git rev-parse HEAD
git submodule status WW3
uname -s -m
B=/home/hoffmann/.codex/worktrees/issue-303-compiler-flags/ww3-gpu
git -C "$B" rev-parse HEAD
git -C "$B" diff --name-only 3a708028847924d5ff7411d7aa1cbab5152083be HEAD
```

The check and validation commands were:

```sh
B=/home/hoffmann/.codex/worktrees/issue-303-compiler-flags/ww3-gpu
scripts/check-kokkos-package.sh --self-test
scripts/check-kokkos-package.sh "$B/kokkos/build/openmp-release/install" /nix/store/g2md5s876p93h5wh88szqmafd7fzbkbj-kokkos-openmp-5.2.2/lib/cmake/Kokkos
scripts/check-kokkos-package.sh "$B/kokkos/build/cuda-release/install" /nix/store/0c01yhlj4xisgxlqsdf46qmsip8ry3a2-kokkos-cuda-5.2.2/lib/cmake/Kokkos
grep -E '^set\(ww_kokkos_Kokkos_(VERSION|DEVICES|ARCH)' "$B/kokkos/build/openmp-release/ww_kokkosConfig.cmake" "$B/kokkos/build/cuda-release/ww_kokkosConfig.cmake"
grep 'INTERFACE_LINK_LIBRARIES' "$B/kokkos/build/openmp-release/install/lib64/cmake/ww_kokkos/ww_kokkosTargets.cmake" "$B/kokkos/build/cuda-release/install/lib64/cmake/ww_kokkos/ww_kokkosTargets.cmake" /nix/store/g2md5s876p93h5wh88szqmafd7fzbkbj-kokkos-openmp-5.2.2/lib/cmake/Kokkos/KokkosTargets.cmake /nix/store/0c01yhlj4xisgxlqsdf46qmsip8ry3a2-kokkos-cuda-5.2.2/lib/cmake/Kokkos/KokkosTargets.cmake
bash -n scripts/check-kokkos-package.sh
nix shell github:NixOS/nixpkgs/6510408d147d8c5e6d76043e899e9251756f6a75#shellcheck -c shellcheck scripts/check-kokkos-package.sh
nix shell github:NixOS/nixpkgs/6510408d147d8c5e6d76043e899e9251756f6a75#vale -c just vale scripts/check-kokkos-package.sh docs/log/2026-12-05-installed-kokkos-mpi-check.md docs/log/README.md
git diff --check
```

## Result

The self-test printed `clean fixture: passed`, `MPI target fixture: rejected`, `MPI package config fixture: rejected`, `MPI Kokkos dependency fixture: rejected`, and `MPI archive fixture: rejected` (v, `scripts/check-kokkos-package.sh --self-test`). These cases cover both sides of the check: CMake metadata and undefined archive symbols.

The OpenMP and CUDA package runs each printed `No MPI dependency in package/Kokkos CMake exports` and `No MPI API undefined symbols in archive` for their respective install prefixes (v, commands above). The packages declare Kokkos `5.2.2`; the OpenMP config records `OPENMP;SERIAL` with an empty architecture, and the CUDA config records `OPENMP;SERIAL;CUDA` with `ADA89` (v, configs at `$B/kokkos/build/{openmp-release,cuda-release}/ww_kokkosConfig.cmake`). The installed `ww_kokkos` target exports `Kokkos::kokkos;mvec`. The matching OpenMP Kokkos target exports `OpenMP::OpenMP_CXX;dl`; CUDA exports `CUDA::cuda_driver;CUDA::cudart` through its CUDA target and `OpenMP::OpenMP_CXX;dl` through its core target (v, installed target files under the supplied Kokkos CMake directories).

The check is a static inspection of installed CMake package metadata and the `ww_kokkos` static archive. It does not prove behavior of an MPI-enabled WW3 executable or a runtime launch, which were not run here (⚠). No package ABI, package dependency, or Fortran source was changed (v, `git diff --stat` and `git diff --check`).

## What it changes

The script makes the package inspection repeatable for an installed prefix and the Kokkos CMake directory used to satisfy its dependency. The four fake MPI fixtures provide a local regression check without a WW3 build, regtest, or GPU run (v, `--self-test`).

## Follow-up (2026-12-05)

(v, checked 2026-12-05) Review found that CMake metadata can name MPI through raw linker entries such as `-lmpi` or `/path/libmpi.so.40`, without an imported `MPI::` target. The scanner now rejects those forms too. The fake-package self-test includes both raw names in one target export, which must fail, in addition to the four earlier fixtures. Reproduce this check with:

```sh
bash scripts/check-kokkos-package.sh --self-test
```

(v) The output includes `MPI raw library fixture: rejected`; the installed OpenMP and CUDA package checks and their results are unchanged.
