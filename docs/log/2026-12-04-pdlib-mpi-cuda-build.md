# PDLIB MPI callback wiring compiles and links on OpenMP and CUDA

(v, checked 2026-12-04) This build-only audit answers #342 from `origin/main` at `3a708028847924d5ff7411d7aa1cbab5152083be`; the WW3 fork submodule is pinned at `30cd099928291f671ce137b561971e7768ce763a` (`git rev-parse HEAD`, `git -C WW3 rev-parse HEAD`). The checked source includes WW3's Fortran callback bodies in `WW3/model/src/w3kokkos_pdlibmd.F90:233-291` and the PDLIB solver call in `:635-657`; the C ABI declarations are `kokkos/src/fortran_iface/pdlib_c.hpp:33-37,78-81`, implemented in `pdlib_shim.cpp:727-767`.

The callback signature table and static contract review are already recorded in the PDLIB callback report carried by open PR #310. This entry adds compile, link, and symbol evidence for the guarded MPI path. No source or arithmetic changes were needed.

## Build setup

(v) The PDLIB MPI fixture switch is `WW3/regtests/ww3_tp2.17/input/switch_PDLIB`. Its words include `MPI` and `PDLIB`; appending `KOKKOS` makes WW3 compile the existing Kokkos wiring unit as well. I generated that combined switch under the ignored `build/` tree, leaving `WW3/` read-only:

```sh
mkdir -p build/issue-342-input
sed 's/$/ KOKKOS/' WW3/regtests/ww3_tp2.17/input/switch_PDLIB > build/issue-342-input/switch
```

(v) The CPU and CUDA Kokkos installs came from the already-built packages in the issue #303 worktree. They were built from source matching this `origin/main` for `kokkos/` (`git diff --exit-code origin/main...goal/303-compiler-flags-audit -- kokkos` returned zero with no output). The CPU package is Kokkos OpenMP 5.2.2; the CUDA package is Kokkos CUDA 5.2.2 with Ada 8.9. The install paths below and the configure output identify the exact packages used.

## CPU MPI build

(v) CMake found MPI C and Fortran, SCOTCH 7.0.12, and the OpenMP Kokkos package. The generated Fortran compile command included `-DW3_KOKKOS -DW3_MPI -DW3_PDLIB`; the PDLIB guarded module compiled and the `ww3_shel` link completed. Command:

```sh
nix develop "$PWD/picasso/labs/pratico#ww3" --command cmake \
  -S WW3 -B build/issue-342-cpu -G Ninja \
  -DSWITCH="$PWD/build/issue-342-input/switch" \
  -DWW_KOKKOS=ON -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/home/hoffmann/.codex/worktrees/issue-303-compiler-flags/ww3-gpu/kokkos/build/openmp-release/install
nix develop "$PWD/picasso/labs/pratico#ww3" --command cmake \
  --build build/issue-342-cpu --target ww3_shel -j8 --verbose
```

## CUDA MPI build

(v) CMake found MPI C and Fortran, SCOTCH 7.0.12, the CUDA toolkit 12.9.86, and the CUDA Kokkos package. The generated Fortran compile command again included `-DW3_KOKKOS -DW3_MPI -DW3_PDLIB`; the CUDA build linked `ww3_shel` through `nvcc_wrapper` with Kokkos' `-arch=sm_89` and MPI libraries. This is compile and link evidence only. No CUDA executable was run.

```sh
nix develop "$PWD/picasso/labs/pratico#cuda" --command cmake \
  -S WW3 -B build/issue-342-cuda -G Ninja \
  -DSWITCH="$PWD/build/issue-342-input/switch" \
  -DWW_KOKKOS=ON -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/home/hoffmann/.codex/worktrees/issue-303-compiler-flags/ww3-gpu/kokkos/build/cuda-release/install \
  -DCMAKE_CXX_COMPILER=nvcc_wrapper
nix develop "$PWD/picasso/labs/pratico#cuda" --command cmake \
  --build build/issue-342-cuda --target ww3_shel -j8 --verbose
```

## Symbol check

(v) On each backend, `nm -g` on `w3kokkos_pdlibmd.F90.o` found the five callback definitions `hk_exchange_va_zero`, `hk_exchange_u_jac`, `hk_allreduce_int`, `hk_allreduce_norm`, and `hk_report`; `nm -u` showed references to the five PDLIB C entry points. `nm -g` on the linked `ww3_shel` found those entry points defined, so the Fortran-to-C references resolved at link time. The installed `libww_kokkos.a` on both backends also defines `ww_pdlib_jgs_solve` and the explicit-path entries.

```sh
for backend in cpu cuda; do
  nm -g "build/issue-342-$backend/model/src/CMakeFiles/ww3_lib.dir/w3kokkos_pdlibmd.F90.o" \
    | rg -i 'hk_(exchange_va_zero|exchange_u_jac|allreduce_int|allreduce_norm|report)'
  nm -u "build/issue-342-$backend/model/src/CMakeFiles/ww3_lib.dir/w3kokkos_pdlibmd.F90.o" \
    | rg 'ww_pdlib_(jgs|explicit|xypug|expl_block)'
  nm -g "build/issue-342-$backend/bin/ww3_shel" \
    | rg 'ww_pdlib_(jgs|explicit|xypug|expl_block)'
done
nm -A -g --defined-only /home/hoffmann/.codex/worktrees/issue-303-compiler-flags/ww3-gpu/kokkos/build/openmp-release/install/lib64/libww_kokkos.a \
  | rg 'ww_pdlib_(jgs|explicit|xypug|expl_block)'
nm -A -g --defined-only /home/hoffmann/.codex/worktrees/issue-303-compiler-flags/ww3-gpu/kokkos/build/cuda-release/install/lib64/libww_kokkos.a \
  | rg 'ww_pdlib_(jgs|explicit|xypug|expl_block)'
```

(v) Both executables list OpenMPI libraries in `readelf -d`; the CUDA executable also lists `libcudart.so.12` and the driver interface. These are expected dynamic dependencies for the selected build variants, not evidence of runtime execution.

⚠ No WW3 regtest or MPI run was performed. PDLIB's callbacks are shown to compile and link, but their behavior and parity in a running multi-rank PDLIB case remain for the owner's validation phase.

## Validation

(v) Both configure commands and both `ww3_shel` build commands above exited zero. `git diff --check` and Vale are the documentation gates for this entry.

## Callback interface table (2026-12-05)

(v, checked 2026-12-05) The table below records the complete solver callback contract in this branch, so this compile/link report does not depend on the callback report in open PR #310. At the pinned WW3 fork commit `30cd099928291f671ce137b561971e7768ce763a`, the callback definitions are `WW3/model/src/w3kokkos_pdlibmd.F90:233-291`, the abstract interfaces are `:74-94`, and the solver call passes all five procedures at `:653-655`. The matching C function-pointer types and solver declaration are `kokkos/src/fortran_iface/pdlib_c.hpp:31-37,63-81`; the null check is in `pdlib_shim.cpp:727-736`.

| Hook passed to `ww_pdlib_jgs_solve` | Fortran `BIND(C)` arguments | C++ callback type | Operation and null contract |
|---|---|---|---|
| `HK_EXCHANGE_VA_ZERO` | no arguments | `WwPdlibVoidFn` (`void (*)(void)`) | Calls the Fortran halo exchange on `VA`; required non-null. |
| `HK_EXCHANGE_U_JAC` | no arguments | `WwPdlibVoidFn` (`void (*)(void)`) | Calls the Fortran halo exchange on `U_JAC` in the Jacobi branch. The Fortran call supplies it; the C++ shim also permits null only for block Gauss-Seidel. |
| `HK_ALLREDUCE_INT(V)` | `INTEGER(C_INT) :: V(*)`, passed by reference | `WwPdlibIntFn` (`void (*)(int *)`) | Sums the convergence flag with `MPI_INT` and `MPI_SUM`; required non-null. |
| `HK_ALLREDUCE_NORM(V)` | `REAL(C_DOUBLE) :: V(*)`, passed by reference | `WwPdlibR8Fn` (`void (*)(double *)`) | Sums the norm using WW3's `rtype` and `MPI_SUM`; required non-null. |
| `HK_REPORT(NB, IC, PC)` | `INTEGER(C_INT), VALUE` for `NB`, `IC`; `REAL(C_DOUBLE), VALUE` for `PC` | `WwPdlibReportFn` (`void (*)(int, int, double)`) | Queries the Fortran MPI communicator and writes the iteration line on rank zero; required non-null. |

(v) The callback bodies perform the MPI calls in Fortran. The C++ solver requires the first, integer-reduction, norm-reduction, and report hooks; it requires the `U_JAC` exchange hook unless the block Gauss-Seidel flag is set (`pdlib_shim.cpp:734-736`). This matches the Fortran interface declarations and call site above. The CPU/CUDA compile and link evidence remains compile-only; callback behavior under a running MPI case is still pending (⚠).
