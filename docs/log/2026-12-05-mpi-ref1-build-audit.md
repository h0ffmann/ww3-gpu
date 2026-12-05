# MPI REF1 build and resident-source audit

2026-12-05, issue #287. Source checkout: `origin/main` at `c23b0240`; WW3 gitlink and initialized checkout `30cd099928291f671ce137b561971e7768ce763a` (v, `git ls-tree HEAD WW3`, `git -C WW3 rev-parse HEAD`). The completed CPU/CUDA builds are recorded in [the #335 sweep](2026-12-04-mpi-build-only-sweep.md) and [the CUDA build sweep](2026-12-04-cuda-build-sweep.md).

## Question

Does `switch_lab_mpi_ref1` replace `REF0` with `REF1`, does the resident source step execute reflection, and which relevant branches remain on Fortran?

## What was done

Read `docs/ww3-manual/source-terms.md` for the manual map, `switches/switch_lab_mpi` and `switches/switch_lab_mpi_ref1`, the pinned WW3 source around the REF1 and source-batch call sites, `kokkos/src/fortran_iface/PATCH.md` sections 37 and 40, and the two completed build records. `just src-st` could not resolve the remote branch `develop` in this checkout; the gitlink and initialized submodule both independently report the same pin shown above.

The REF1 build evidence was carried forward from #335, not rerun. Its recorded commands were:

```sh
bash scripts/mpi-build-sweep.sh --backend cpu --output build/mpi-build-sweep/issue-335-complete/cpu
bash scripts/mpi-build-sweep.sh --backend cuda --output build/mpi-build-sweep/issue-335-complete/cuda
```

That completed sweep recorded all seven variants on each backend with exit code 0 and a fresh `ww3_shel` per row; the REF1 row used `switch_lab_mpi_ref1`. Machine, toolchain, executable hashes and dependency evidence are in the linked #335 record. Those were build-only commands: no WW3 run, regtest, or GPU execution is claimed.

## Result

- (v) `switch_lab_mpi` ends in `REF0`; `switch_lab_mpi_ref1` has the same MPI lab switch words and ends in `REF1` (`switches/switch_lab_mpi`, `switches/switch_lab_mpi_ref1`). The switch index describes it as the MPI lab switch with shoreline and iceberg reflection (`switches/README.md:41`). The completed #335 CPU and CUDA sweep built both variants and recorded REF1 executable SHA-256 values `d7a3e44b2ce115d0c566ccf63034bd227a3f4909c54f10ec00b90059287fe8c8` (CPU) and `bb53ac66df59be0a58c87769d687adc3a0292f8b3366e2cdcb5daf2ec8e63719` (CUDA), reproduced by the two commands above.
- (v) REF1 is in the resident source batch. `W3WAVE` calls `W3KOKKOS_SRCE_BATCH` for its resident source step when the supported `ST4` + `NL1` path is active and `W3_PDLIB` is absent (`WW3/model/src/w3wavemd.F90:2454-2467`). `W3KOKKOS_SRCE_BATCH` packs REF1 inputs and calls `WW_SRCE_BATCH_REF1_VA` under `W3_REF1` (`WW3/model/src/w3kokkosmd.F90:2336-2344`, `:2442-2450`, `:2509-2515`). The routine's REF1 operation remains after FLD2 and before restore/clipping (`WW3/model/src/w3srcemd.F90:2769-2787`; `PATCH.md` §40). Thus reflection is included for resident non-PDLIB source work, including MPI's local sea-point packing.
- (v) IG1 is not supported by the resident `W3SRCE` kernel switch gate: `W3KOKKOS_SRCE_SETUP` sets its lab-switch eligibility only when `W3_IG1` is absent (`WW3/model/src/w3kokkosmd.F90:2050-2058`). PDLIB is also excluded from the resident batch at the caller's `#if ... !defined(W3_PDLIB)` (`WW3/model/src/w3wavemd.F90:2454-2463`). The PDLIB per-point source call remains on `W3SRCE` in the Fortran branch (`WW3/model/src/w3wavemd.F90:2512-2515`); REF1's PDLIB path therefore remains Fortran as stated in `PATCH.md` §37.
- ⚠ These are compile and static source-path findings. Runtime REF1 parity and GPU execution remain unverified.

## What it changes

Nothing in the implementation. This records that the existing CPU/CUDA build evidence covers the REF1 MPI switch, that the resident batch includes reflection on non-PDLIB paths, and that IG1 and PDLIB source branches still use Fortran. No build or runtime evidence is duplicated.
