# Arithmetic flags in the OpenMP and CUDA MPI builds

The builds used current `origin/main` at `3a708028` and its WW3 pin `30cd0999` (`git rev-parse origin/main`; `git ls-tree origin/main WW3`). The script compiled the OpenMP and CUDA variants with `--build-only`; neither WW3 nor a GPU run was started. (v, commands below, 2026-12-04)

## Commands and compiler versions

| Backend | Build command | Compiler versions |
|---|---|---|
| OpenMP | `bash scripts/ww3-gpu.sh --ww3-gpu smoke --cpu --build-only` | GNU C++ and Fortran 16.2.0 |
| CUDA | `bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --build-only` | `nvcc` 12.9.86; `nvcc_wrapper` host C++ and GNU Fortran 16.2.0 |

Both commands exited zero and reported the Kokkos package installed and WW3 built. The Kokkos shim commands came from `ninja -C kokkos/build/<backend>-release -t commands`; their working directories are those build directories. The `w3wavemd.F90` compiler commands came from the generated WW3 `build.make` rules with `make -B -n`; their working directories are `build/ww3-gpu-<backend>/ww3/model/src`. The dry run prints the rule and does not rebuild or edit WW3. (v, build output and generated build rules, 2026-12-04)

## Observed flags

| Translation unit | Backend | Host compiler flags | Device compiler flags | Finding |
|---|---|---|---|---|
| `prop3_shim.cpp`, `srce_shim.cpp` | OpenMP | `g++ -O3 -march=x86-64-v3 -std=c++20 -ffp-contract=off -fno-math-errno -fopenmp` | none | Both commands have contraction disabled; no later conflicting contraction flag appears. (v, `ninja -t commands`, OpenMP build, 2026-12-04) |
| `prop3_shim.cpp`, `srce_shim.cpp` | CUDA | `nvcc_wrapper` expands host flags through `-Xcompiler`, including `-O3`, `-ffp-contract=off`, and `-fopenmp` | `nvcc` gets `-O3`, `--fmad=false`, and `-arch=sm_89` | The wrapper dry run separates `--fmad=false` for nvcc from `-ffp-contract=off` for the host; no later conflicting option appears. (v, `ninja -t commands` and `nvcc_wrapper --show`, CUDA build, 2026-12-04) |
| `w3wavemd.F90` | OpenMP and CUDA | `gfortran -O3 -Jmod -fallow-argument-mismatch -g -fno-second-underscore -ffree-line-length-none -O3 -fopenmp` | none | Neither build has an explicit `-ffp-contract=off` or another contraction setting in this Fortran command. The effective contraction behavior is therefore ⚠ uncertain from this command audit. (v, generated `build.make` rules, 2026-12-04) |

The WW3 Fortran command is otherwise the same in both backends; the CUDA build adds CUDA/Kokkos include directories. The C++ and Fortran commands do not establish bit-for-bit parity. (v, the two generated `flags.make` files and `build.make` rules, 2026-12-04)

## Reproduction

- `bash scripts/ww3-gpu.sh --ww3-gpu smoke --cpu --build-only`
- `bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --build-only`
- `nix develop "$PWD/picasso/labs/pratico#ww3" --command bash -c 'ninja -C kokkos/build/openmp-release -t commands'`
- `nix develop "$PWD/picasso/labs/pratico#cuda" --command bash -c 'ninja -C kokkos/build/cuda-release -t commands'`
- The WW3 Fortran rule: `make -C build/ww3-gpu-openmp/ww3 -f model/src/CMakeFiles/ww3_lib.dir/build.make -B -n model/src/CMakeFiles/ww3_lib.dir/w3wavemd.F90.o` (repeat with `ww3-gpu-cuda` for CUDA).
- `nix develop "$PWD/picasso/labs/pratico#pratico" --command just vale docs/log/2026-12-04-mpi-arithmetic-compiler-flags.md docs/log/README.md`: passed with no findings. (v, command output, 2026-12-04)
