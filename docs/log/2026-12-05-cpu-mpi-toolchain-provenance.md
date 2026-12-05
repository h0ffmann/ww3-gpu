# CPU MPI compilers, launcher and linked libraries resolve to pinned Open MPI

(v, checked 2026-12-05) This build-only check answers #336 from origin/main at 3a708028847924d5ff7411d7aa1cbab5152083be; the WW3 fork submodule was 30cd099928291f671ce137b561971e7768ce763a (git -C WW3 rev-parse HEAD). The build used the pinned picasso/labs/pratico#ww3 shell.

## Build and tool provenance

(v) The command below built the NOAA-base WW3 executable with the MPI switch and two ranks configured. --build-only stopped after compilation; it did not start WW3. The script recorded the resolved MPI commands, their underlying C and Fortran compiler commands, Open MPI version and wrapper library directories in build/ww3-noaa/toolchain. The same record is now part of the cache stamp, so a changed MPI prefix, resolved tool, compiler command, library directory, version or MPI wrapper/launcher hash invalidates that build directory.

    nix develop "$PWD/picasso/labs/pratico#ww3" --command bash -c 'WW3GPU_IN_SHELL=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 bash scripts/ww3-gpu.sh --ww3-noaa smoke --cpu --build-only'

(v) In this pinned shell mpicc and mpifort are wrapper-name symlinks to Open MPI's opal_wrapper in the openmpi-5.0.11-dev output, while mpirun comes from its openmpi-5.0.11 runtime output. The mpicc and mpifort names must be preserved when invoked because the shared wrapper chooses its language from argv[0]. The script passes the selected wrapper and launcher paths explicitly to CMake, and launches through that same mpirun.

Commands to reproduce the tool lookup and identity:

    nix develop "$PWD/picasso/labs/pratico#ww3" --command bash -c 'for x in mpicc mpifort mpirun ompi_info; do echo "$x=$(command -v "$x") -> $(readlink -f "$(command -v "$x")")"; done; mpirun --version | head -1; ompi_info --version | head -1; mpicc --showme:command; mpifort --showme:command; mpicc --showme:libdirs; mpifort --showme:libdirs'
    rg -n 'MPI_C_COMPILER:|MPI_Fortran_COMPILER:|MPIEXEC_EXECUTABLE:' build/ww3-noaa/ww3/CMakeCache.txt
    cat build/ww3-noaa/toolchain

(v) The observed resolution was:

| Tool | Command path | Resolved target or output |
|---|---|---|
| mpicc | /nix/store/8z8in98dlffsk4mwa7nn5dbdgl9ss642-openmpi-5.0.11-dev/bin/mpicc | opal_wrapper; compiler: /nix/store/j1938gsbvbhkyz4kbmvjk56r479mkw3s-gcc-wrapper-16.2.0/bin/gcc |
| mpifort | /nix/store/8z8in98dlffsk4mwa7nn5dbdgl9ss642-openmpi-5.0.11-dev/bin/mpifort | opal_wrapper; compiler: /nix/store/ivzfr36mlf3yk3ilcg3q92dzjfh81r50-gfortran-wrapper-16.2.0/bin/gfortran |
| mpirun | /nix/store/7n7gym7y92i268q8p1vj69jfi27jiz3r-openmpi-5.0.11/bin/mpirun | Open MPI 5.0.11 |
| ompi_info | /nix/store/8z8in98dlffsk4mwa7nn5dbdgl9ss642-openmpi-5.0.11-dev/bin/ompi_info | Open MPI v5.0.11 |

(v) CMake cached MPI_C_COMPILER, MPI_Fortran_COMPILER and MPIEXEC_EXECUTABLE from those paths. mpirun --version and ompi_info --version both report Open MPI 5.0.11; the C and Fortran wrappers both report the same Open MPI library directory. ldd on the built executable resolves libmpi.so.40, libmpi_usempif08.so.40, libmpi_usempi_ignore_tkr.so.40, and libmpi_mpifh.so.40 from the pinned openmpi-5.0.11 runtime output. The complete dynamic dependency list is reproduced by:

    nix develop "$PWD/picasso/labs/pratico#ww3" --command ldd build/ww3-noaa/ww3/bin/ww3_shel

## Validation

(v) The runner self-test uses fake MPI prefixes to verify an early failure when the prefix lacks its tools, and when the launcher/runtime version does not match the compiler wrappers' library directory. bash scripts/ww3-gpu.sh --self-test passed. The self-test does not launch WW3.

⚠ A successful build and matching dynamic dependencies establish toolchain provenance only. No MPI run or WW3 regtest was performed.
