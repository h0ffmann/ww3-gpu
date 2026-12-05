# Structured MPI executables: CPU and CUDA build evidence

2026-12-05, agent, #277. Repository pin: `6c55203ca8ac82d28aa891ed23248bf6962eb5a9`; WW3 gitlink and checkout: `30cd099928291f671ce137b561971e7768ce763a` (v, `git rev-parse HEAD`, `git ls-tree HEAD WW3`, and `git -C WW3 rev-parse HEAD`). The WW3 submodule was clean after the builds (v, `git -C WW3 status --short`).

## Commands and result

The bare commands in the issue body first stopped at the runner's MPI preflight because the host PATH did not contain one matching `mpicc`, `mpifort`, `mpirun`, and `ompi_info` installation (v, exact command below and `/tmp/issue-277-mpi-builds/cpu.log`). No compilation started in that attempt. I ran the same build-only steps inside the repository's pinned Nix shells, with WW3 runtime disabled by `--build-only`:

```bash
nix develop /home/hoffmann/.codex/worktrees/issue-277-structured-mpi-builds/ww3-gpu/picasso/labs/pratico#ww3 --command env WW3GPU_IN_SHELL=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only
nix develop /home/hoffmann/.codex/worktrees/issue-277-structured-mpi-builds/ww3-gpu/picasso/labs/pratico#cuda --command env WW3GPU_IN_SHELL=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --build-only
```

The first command exited 0 and reported `WW3 --ww3-gpu built in .../build/ww3-gpu-openmp/ww3`; the second exited 0 and reported `WW3 --ww3-gpu built in .../build/ww3-gpu-cuda/ww3` (v, captured outputs `/tmp/issue-277-mpi-builds/cpu-nix.log` and `cuda-nix.log`). Both builds ran sequentially in this checkout. `WW3GPU_MPI_RANKS=2` was set for each requested build; `--build-only` did not launch either executable (v, commands and runner output).

Both executables exist at the same time. Their SHA-256 values are `d5d76b940056ccdc2dbb24ffcd66799ec99924c5c2e5cc79972f2e79325532fa` (CPU) and `a57fc0f168bbb024da7b78e0956322fa271085b56ae4b2c2f7e694ce29febad9` (CUDA) (v, `sha256sum build/ww3-gpu-openmp/ww3/bin/ww3_shel build/ww3-gpu-cuda/ww3/bin/ww3_shel`). The two generated `switch` files compare equal and contain `DIST`, `MPI`, and `KOKKOS`; each is the repository's `switch_lab_mpi` plus the runner-added `KOKKOS` word (v, `cmp build/ww3-gpu-openmp/ww3/switch build/ww3-gpu-cuda/ww3/switch`, `grep -w`, and `diff -u switches/switch_lab_mpi build/ww3-gpu-openmp/ww3/switch`).

## Toolchain and link evidence

The build logs report GNU Fortran/GCC 16.2.0, Open MPI 5.0.11, netCDF-C 4.10.1, and netCDF-Fortran 4.4.6-development (v, the first toolchain line in each captured log). The OpenMP link line uses Kokkos 5.2.2 OpenMP and Open MPI; `ldd` resolves `libmpi.so.40` from the same Nix Open MPI package (v, `build/ww3-gpu-openmp/ww3/model/src/CMakeFiles/ww3_shel.dir/link.txt` and `ldd build/ww3-gpu-openmp/ww3/bin/ww3_shel`). The CPU CMake cache resolves `mpirun`, `mpicc`, and `mpifort` under Open MPI 5.0.11 (v, the `MPIEXEC_EXECUTABLE`, `MPI_C_COMPILER`, and `MPI_Fortran_COMPILER` entries in `build/ww3-gpu-openmp/ww3/CMakeCache.txt`).

The CUDA CMake cache resolves `nvcc_wrapper`, `mpicc`, `mpifort`, and `mpirun` from the CUDA/Kokkos and Open MPI Nix packages (v, the `CMAKE_CXX_COMPILER`, `MPIEXEC_EXECUTABLE`, `MPI_C_COMPILER`, and `MPI_Fortran_COMPILER` entries in `build/ww3-gpu-cuda/ww3/CMakeCache.txt`). The CUDA link line uses `nvcc_wrapper`, `-arch=sm_89`, Kokkos 5.2.2 CUDA, Open MPI 5.0.11, CUDA 12.9's `libcudart.so`, and its `libcuda.so` linker stub (v, `build/ww3-gpu-cuda/ww3/model/src/CMakeFiles/ww3_shel.dir/link.txt`). `ldd` resolves `libmpi.so.40`, `libcudart.so.12`, and `libcuda.so.1` from those packages (v, `ldd build/ww3-gpu-cuda/ww3/bin/ww3_shel`). The stub is link-time evidence only; it is not a CUDA driver and does not establish GPU execution or device availability ⚠.

The runner compiled the full pinned WW3 fork source in `WW3/`; no fake runner or WW3 source stub was used (v, CMake configure path in the captured log and `git -C WW3 status --short`). No WW3 run, MPI launch, regtest, or GPU kernel execution was performed. Runtime behavior and parity remain pending owner validation ⚠.
