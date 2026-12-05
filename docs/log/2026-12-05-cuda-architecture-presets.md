# CUDA architecture preset outcomes

2026-12-05, agent, #341 (MPI-48). Baseline: `f5bcf364`, `WW3@30cd0999` (v, `git rev-parse HEAD` and `git -C WW3 rev-parse HEAD`).

## Ada preset

In the pinned `picasso/labs/pratico#cuda` shell, configure and build with:

```bash
nix develop /home/hoffmann/Documents/ChatGPT/ww3-gpu/picasso/labs/pratico#cuda --command cmake -S kokkos --preset cuda-release -DWW_W3KOKKOSMD=/home/hoffmann/Documents/ChatGPT/ww3-gpu/WW3/model/src/w3kokkosmd.F90
nix develop /home/hoffmann/Documents/ChatGPT/ww3-gpu/picasso/labs/pratico#cuda --command cmake --build kokkos/build/cuda-release -j8
```

Both commands passed (v, command exit statuses). The configure reported `OPENMP;SERIAL;CUDA`; the cache records `CMAKE_CUDA_ARCHITECTURES=89` and the generated package config records Kokkos architecture `ADA89`. The generated compile commands carry `-arch=sm_89` (v, `grep -E 'CMAKE_CUDA_ARCHITECTURES:|WW_KOKKOS_ARCH:' kokkos/build/cuda-release/CMakeCache.txt` and `grep 'ww_kokkos_Kokkos_ARCH' kokkos/build/cuda-release/ww_kokkosConfig.cmake`). To inspect the generated compile command, run `nix develop /home/hoffmann/Documents/ChatGPT/ww3-gpu/picasso/labs/pratico#cuda --command ninja -C kokkos/build/cuda-release -t commands | rg -- '--generate-code|arch=sm_'`. This confirms that `cuda-release` builds for the package's Ada architecture. No GPU execution or regtest was run; runtime validation remains pending (⚠).

The explicit `WW_W3KOKKOSMD` path points to the read-only, pinned WW3 source in the primary checkout because this dedicated worktree has an uninitialized `WW3/` submodule (v, `test -f /home/hoffmann/Documents/ChatGPT/ww3-gpu/WW3/model/src/w3kokkosmd.F90` and `git -C /home/hoffmann/Documents/ChatGPT/ww3-gpu/WW3 rev-parse HEAD`). No WW3 file was changed (v, `git -C /home/hoffmann/Documents/ChatGPT/ww3-gpu/WW3 status --short`).

## H100 preset against the Ada package

The H100 preset configure used the same shell and read-only WW3 source:

```bash
nix develop /home/hoffmann/Documents/ChatGPT/ww3-gpu/picasso/labs/pratico#cuda --command cmake -S kokkos --preset cuda-h100-release -DWW_W3KOKKOSMD=/home/hoffmann/Documents/ChatGPT/ww3-gpu/WW3/model/src/w3kokkosmd.F90
```

It exited 1 at `kokkos_check(ARCH HOPPER90)`. CMake reported `Could NOT find Kokkos_ARCH (missing: HOPPER90)` before its fatal message (v, command output). The generated cache records `CMAKE_CUDA_ARCHITECTURES=90` and `WW_KOKKOS_ARCH=HOPPER90` (v, `grep -E 'CMAKE_CUDA_ARCHITECTURES:|WW_KOKKOS_ARCH:' kokkos/build/cuda-h100-release/CMakeCache.txt`). The configure rejects the mismatched package and names the missing architecture, so no diagnostic or fixture change was needed (v, command output and diff). The preset and package defaults remain unchanged (v, diff). H100 runtime remains unverified (⚠).
