# Arithmetic flags in the OpenMP and CUDA MPI builds: current-pin refresh

Date: 2026-12-05. Addendum to [the original compiler-flag audit](2026-12-04-mpi-arithmetic-compiler-flags.md), issue #303. Checked repository commit `45e25c52968dad0d543081133b5cc62393c60206` and WW3 gitlink/checkout `cd057c92bee0775f176203b4edec5b35be400f58` before this refresh (`git rev-parse HEAD`, `git ls-tree HEAD WW3`, `git -C WW3 rev-parse HEAD`). The source runner built the MPI `smoke` executable for both backends with `--build-only`; neither WW3 nor a GPU was run. (v, commands and exit codes below.)

## Build commands and compiler versions

The `WW3GPU_IN_SHELL=1` commands enter the pinned shell before the runner's MPI preflight. `picasso` was initialized at its pinned sparse checkout with `just submodule-init`. Both commands exited 0:

```sh
nix develop path:./picasso/labs/pratico#ww3 --command env WW3GPU_IN_SHELL=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 bash scripts/ww3-gpu.sh --ww3-gpu smoke --cpu --build-only
nix develop path:./picasso/labs/pratico#cuda --command env WW3GPU_IN_SHELL=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --build-only
```

The pinned shell reported GNU Fortran/GCC 16.2.0 and Open MPI 5.0.11; the CUDA shell reported `nvcc` 12.9.86 and Ada `sm_89`. The build commands installed OpenMP and CUDA Kokkos packages and built `ww3_shel`. (v, command output.)

## Observed compiler commands

The shim commands below come from `ninja -C kokkos/build/<backend>-release -t commands`. For CUDA, `nvcc_wrapper --show` expands the device command, and `nvcc_wrapper --show --host-only` isolates the host C++ command. The WW3 Fortran compile rule comes from `make -C build/ww3-gpu-<backend>/ww3 -f model/src/CMakeFiles/ww3_lib.dir/build.make -B -n model/src/CMakeFiles/ww3_lib.dir/w3wavemd.F90.o`; its working directory is `build/ww3-gpu-<backend>/ww3/model/src`. The dry-run prints the existing build rule. (v, commands run on the build checkout and `WW3@cd057c92`.)

| Translation unit | Backend | Host compiler flags | Device compiler flags | Finding |
|---|---|---|---|---|
| `prop3_shim.cpp`, `srce_shim.cpp` | OpenMP | `g++ -O3 -march=x86-64-v3 -std=c++20 -ffp-contract=off -fno-math-errno -fopenmp` | none | The actual compile commands disable contraction; no later conflicting contraction flag appears. (v, `ninja -t commands`.) |
| `prop3_shim.cpp`, `srce_shim.cpp` | CUDA | `g++ -O3 -DNDEBUG -std=c++20 -ffp-contract=off -fopenmp` | `nvcc -O3 --fmad=false -arch=sm_89` | The wrapper expansion places `-ffp-contract=off` in host options and `--fmad=false` in device options; no later conflicting option appears. (v, `nvcc_wrapper --show` and `--host-only`.) |
| `w3wavemd.F90` | OpenMP and CUDA | `gfortran -O3 -Jmod -fallow-argument-mismatch -g -fno-second-underscore -ffree-line-length-none -O3` | none | Neither command has an explicit `-ffp-contract=off` or another contraction setting. Effective Fortran contraction is therefore ⚠ uncertain from this command audit. (v, generated `build.make` rules.) |

The CUDA shim's wrapped command also carries ordinary warnings and include flags; they do not set contraction. The Fortran command is otherwise the same across the two backends. These commands do not establish bit-for-bit parity. (v, command output.)

## Reproduction

```sh
# Build-only MPI executables; no model run.
nix develop path:./picasso/labs/pratico#ww3 --command env WW3GPU_IN_SHELL=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 bash scripts/ww3-gpu.sh --ww3-gpu smoke --cpu --build-only
nix develop path:./picasso/labs/pratico#cuda --command env WW3GPU_IN_SHELL=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --build-only

# Show actual Kokkos shim commands and WW3's w3wavemd.F90 compile rule.
nix develop path:./picasso/labs/pratico#ww3 --command bash -c 'ninja -C kokkos/build/openmp-release -t commands'
nix develop path:./picasso/labs/pratico#cuda --command bash -c 'ninja -C kokkos/build/cuda-release -t commands'
nix develop path:./picasso/labs/pratico#ww3 --command bash -c 'make -C build/ww3-gpu-openmp/ww3 -f model/src/CMakeFiles/ww3_lib.dir/build.make -B -n model/src/CMakeFiles/ww3_lib.dir/w3wavemd.F90.o'
nix develop path:./picasso/labs/pratico#cuda --command bash -c 'make -C build/ww3-gpu-cuda/ww3 -f model/src/CMakeFiles/ww3_lib.dir/build.make -B -n model/src/CMakeFiles/ww3_lib.dir/w3wavemd.F90.o'
```

The CUDA host-only expansion used the exact `prop3_shim.cpp` and `srce_shim.cpp` command lines from `ninja -t commands`, adding `--show --host-only` to the `nvcc_wrapper` invocation. The Fortran rule is a dry-run, not a second compile. Runtime parity and GPU execution remain pending ⚠.
