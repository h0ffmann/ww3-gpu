# H100 preset: current-pin configure and compile handoff

2026-12-05, agent, issue #301. Baseline: repository `d892316ae5f115c6de376a613f9d345446e0a5ee`, WW3 gitlink `cd057c92bee0775f176203b4edec5b35be400f58`, and `picasso` submodule `5da5237ba6f3fc51de0a10bc746a1ce0ad89e33e` (v, commands below).

## Current pinned CUDA package

The pinned `#cuda` shell provides Kokkos 5.2.2 with `OPENMP;SERIAL;CUDA` and architecture `ADA89`; its generated CUDA commands target `sm_89` (v, commands below). The configure and build used the current WW3 source at the repository's `WW3` gitlink, and did not run an executable or a test (v, command exit status and build output).

```bash
git rev-parse HEAD
git ls-tree HEAD WW3
git -C picasso rev-parse HEAD
nix develop path:./picasso/labs/pratico#cuda --command cmake --preset cuda-release -S kokkos
nix develop path:./picasso/labs/pratico#cuda --command cmake --build kokkos/build/cuda-release --parallel 8
grep -E '^(CMAKE_CUDA_ARCHITECTURES|WW_KOKKOS_ARCH|Kokkos_DIR):' kokkos/build/cuda-release/CMakeCache.txt
grep -E '^set\(ww_kokkos_Kokkos_(VERSION|DEVICES|ARCH)' kokkos/build/cuda-release/ww_kokkosConfig.cmake
nix develop path:./picasso/labs/pratico#cuda --command bash -c 'ninja -C kokkos/build/cuda-release -t commands | rg -- "--generate-code|arch=sm_"'
```

The commands reported `CMAKE_CUDA_ARCHITECTURES=89`, `WW_KOKKOS_ARCH` empty, `Kokkos_DIR` under the pinned `kokkos-cuda-5.2.2` package, package architecture `ADA89`, and a successful `ww_kokkos` build whose generated commands contain `-arch=sm_89` (v, command output and inspected cache/config files). This is the Ada reference configuration, not an H100 build.

## H100 preset refusal at the current pin

The same pinned shell rejects the H100 configure because its Kokkos package does not provide `HOPPER90` (v, command output below). The cache asks for CUDA architecture 90 and `WW_KOKKOS_ARCH=HOPPER90`; the failed configure generated no `build.ninja` (v, cache inspection and `test -f`). Thus a cache value of 90 alone does not mean that H100 code was compiled.

```bash
nix develop path:./picasso/labs/pratico#cuda --command cmake --preset cuda-h100-release -S kokkos
grep -E '^(CMAKE_CUDA_ARCHITECTURES|WW_KOKKOS_ARCH|Kokkos_DIR):' kokkos/build/cuda-h100-release/CMakeCache.txt
test -f kokkos/build/cuda-h100-release/build.ninja
```

The configure exits 1 after `Could NOT find Kokkos_ARCH (missing: HOPPER90)` and before generating build files; the `test -f` command therefore exits 1 (v, command outputs). Do not treat this refusal as compile evidence.

## Package input and compile-only handoff

At the pinned `picasso` source, `kokkosCuda` enables CUDA and sets `Kokkos_ARCH_ADA89=ON`; its comment says to rebuild with `Kokkos_ARCH_HOPPER90=ON` for an H100 (`picasso/labs/pratico/flake.nix:92-104`, v, `git -C picasso rev-parse HEAD` and source inspection). The `#cuda` shell includes that `kokkosCuda` derivation (`picasso/labs/pratico/flake.nix:317-325`, v, same inspection). The pinned flake exports only `cuda`, `default`, `pratico` and `ww3` development shells, and no HOPPER90 package output; therefore this checkout cannot run a real H100 compile command without an externally supplied Kokkos package built for `HOPPER90` (v, commands below).

```bash
nix eval path:./picasso/labs/pratico#devShells.x86_64-linux --apply builtins.attrNames
nix eval path:./picasso/labs/pratico#packages.x86_64-linux --apply builtins.attrNames
```

Once a Nix shell has `nvcc_wrapper`, the CUDA toolkit, and a Kokkos 5.2.2 package built with `Kokkos_ARCH_HOPPER90=ON`, set `KOKKOS_HOPPER90_PREFIX` to that installed package prefix and run the following configure and build. The prefix is an explicit input; do not substitute the current Ada `Kokkos_DIR`.

```bash
nix develop path:./picasso/labs/pratico#cuda --command cmake -S kokkos -B kokkos/build/cuda-h100-release-hopper -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=nvcc_wrapper \
  -DCMAKE_CUDA_ARCHITECTURES=90 \
  -DWW_KOKKOS_ARCH=HOPPER90 \
  -DKokkos_DIR="$KOKKOS_HOPPER90_PREFIX/lib/cmake/Kokkos"
nix develop path:./picasso/labs/pratico#cuda --command cmake --build kokkos/build/cuda-h100-release-hopper --target ww_kokkos --parallel 8
nix develop path:./picasso/labs/pratico#cuda --command bash -c 'ninja -C kokkos/build/cuda-h100-release-hopper -t commands | rg -- "--generate-code|arch=sm_"'
```

This command is a handoff template, not a tested build: the pinned flake does not currently provide `KOKKOS_HOPPER90_PREFIX` or an H100 shell, so the required package input remains unavailable here (⚠). Evidence of a real H100-target compile requires all three results: configure succeeds against the HOPPER90 package; the generated `ww_kokkosConfig.cmake` reports `HOPPER90` and the cache asks for architecture 90; and `cmake --build ... --target ww_kokkos` exits 0 with generated NVCC commands carrying `-arch=sm_90` or the equivalent `compute_90`/`sm_90` code-generation pair (v, the H100 preset checks `kokkos_check(ARCH HOPPER90)` in `kokkos/CMakeLists.txt:54-59` and its preset requests architecture 90 in `kokkos/CMakePresets.json:42-50`). A GPU run and WW3 regtests remain unperformed and require the owner's validation phase (⚠).

## Reproduction pins

```bash
git rev-parse HEAD
git ls-tree HEAD WW3
git -C picasso rev-parse HEAD
nix eval path:./picasso/labs/pratico#devShells.x86_64-linux --apply builtins.attrNames
nix eval path:./picasso/labs/pratico#packages.x86_64-linux --apply builtins.attrNames
```
