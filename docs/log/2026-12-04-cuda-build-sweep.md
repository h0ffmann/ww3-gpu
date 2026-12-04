# CUDA build sweep: what compiles for CUDA after resident, MPI and REF1

Date, agent, goal #42 (cuda-build-sweep), 2026-12-04. Session: `42-cuda-build-sweep`.
Machine: the owner's workstation (x86-64 Linux), `picasso/labs/pratico#cuda` shell:
nvcc CUDA 12.9.86 (`cuda_12.9.r12.9`), Kokkos 5.2.2 CUDA/ADA89, CMake 4.4.3, gfortran 16.2.0 (v).
Builds only (`--build-only`); no model run, no `--gpu` execution (AGENTS.md, "Running on the GPU").

## Question

`kokkos/PORT_STATUS.md` says "The CUDA build links". That claim predates the resident, MPI,
PDLIB and REF1 work. Does the whole port still compile for the CUDA backend at `main` (db650c4)
with the WW3 fork at pin `43a85b08`: the `ww_kokkos` library and `fortran_iface`, then WW3
`--ww3-gpu --gpu --build-only` with the default lab switch and with `switch_lab_mpi`?

## What was done

1. `cmake -S kokkos --preset cuda-release` inside `nix develop picasso/labs/pratico#cuda`:
   configures, "Enabled Kokkos devices: OPENMP;SERIAL;CUDA" (v).
2. `cmake --build kokkos/build/cuda-release`: one failure, `src/fortran_iface/prop3_shim.cpp:910`
   and `:917`: "An extended `__host__` `__device__` lambda cannot be defined inside a generic
   lambda expression (\"operator()\")." The two `KOKKOS_LAMBDA`s sit inside the generic lambda
   `[&](const auto& e, ...)` of `run_va`, which nvcc rejects. `prop3_shim.cpp` is one of the three
   files PR #261 is fixing, so it was not repaired here. Every other file of the library, including
   the other two #261 files (`srce_shim.cpp` with `srce_kernel.hpp` and `srce_ref1.hpp`, so all of
   REF1) and `fortran_iface`, compiles with nvcc (v, `cmake --build ... -- -k0`, one FAILED node).
3. Probe for what the one failure hides: `prop3_shim.cpp` was temporarily replaced by a stub of its
   seven `extern "C"` entries (probe only, reverted before the commit; the tree is clean on the
   branch), and the whole `cuda-release` preset built and linked: `ww_kokkos`, `ww_kokkos_f`,
   intro, tools, tests, 38/38 targets (v).
4. `bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --build-only` (stub still in place): exit 0 (v).
   Switch `F90 ... OMPG ... KOKKOS` (the default `switch_lab_ompg`), all programs in
   `build/ww3-gpu-cuda/ww3/bin`, `ww3_shel` links `libcudart.so.12` (v, `ldd`).
5. `WW3GPU_SWITCH=switch_lab_mpi bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --build-only`:
   exit 0, full rebuild with the `MPI` switch word, all programs linked (v).
6. `WW3GPU_GPU_CONFIRMED=1 cmake -S regtests -B build/ww3-gpu-matrix-cuda-serial
   -DWW3GPU_BACKEND=cuda -DWW3GPU_SELECTION=serial`: configures, "99 serial entries ... Kokkos
   SNL1 on cuda" (v). The variable guards the driver's own stop; only the CMake configure ran,
   no entry was executed (AGENTS.md).
7. After restoring `prop3_shim.cpp`: `just kokkos-test serial-debug` 11/11 passed,
   `just kokkos-test openmp-release` 11/11 passed (v).

There is no `REF1` switch file under `switches/` (all `switch_lab_*` carry `REF0`, v); the REF1
port is compiled into the library and selected at run time, and its translation units compiled for
CUDA in step 2.

## Result

Outside the three files PR #261 owns, the CUDA backend needs no fix at db650c4 + pin 43a85b08: no
nvcc lambda rejection, missing `KOKKOS_INLINE_FUNCTION`, libm_device mismatch or scratch problem
appeared in any other translation unit (v). The resident, MPI and REF1 work kept the CUDA build
green, with one exception owned by #261: `prop3_shim.cpp` does not compile with nvcc (error text
above, `:910`, `:917`), so a CUDA build of `main` stops there until #261 lands. "The CUDA build
links" is therefore true again for everything #261 does not touch, and unproven end to end until
#261 merges ⚠. No CPU fix was needed and none was made; both CPU gates stayed 11/11.

## What it changes

`kokkos/PORT_STATUS.md` regenerates unchanged (`scripts/port_score.py --write`, `--check`): no row
moved, so the sentence stays as generated. When #261 lands, re-run steps 2, 4 and 5 without the
stub to confirm the chain end to end before any `--gpu` run is claimed.
