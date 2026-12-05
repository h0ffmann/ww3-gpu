# CUDA W3SRCE reused overlapping W3SDS4 scratch

Date, author, issue/PR: 2026-12-05, Codex, #350; follow-up to #367.

## Question

Why did CUDA W3SRCE cease to match Fortran after the shared-memory reduction in #367?

## What was done

Inspected origin/main at `7d0ac66` and ran the owner-supervised top-10 CUDA regtest matrix on
an NVIDIA GeForce RTX 4090. The command was `just regtest-top10-cuda`; its CTest invocation
selected serial entries with `WW3GPU_KOKKOS=all`, `WW3GPU_SWITCH_WORDS="ST4;NL1"`, and
`WW3GPU_LAB_SWITCH=ON`. Entry 004 (`ww3_tp2.15`, default) completed with 5/23 Kokkos/Fortran
files different and 0/23 differences in the Fortran self-comparison (`rows/4.tsv`). The
unchanged `nccmp-tol` check failed for `hs`, `fp`, `dir`, and `dp`
(`logs/4.nccmp.ww3.201403.nc.out`).

Compared `w3srce_team_device`'s W3SDS4 scratch layout with the W3SDS4 accesses in
`st4_sds4.hpp`. The allocation reserves `NSPEC + 4*NK` floats. `sh_brlambda` is indexed through
`NSPEC`, while `sh_bth0`, `sh_c1`, `sh_sdi`, and `sh_c2` each use `NK`. The call had placed the
five arrays at offsets `0, NK, 2*NK, 3*NK, 4*NK`, causing their storage to overlap.

Ran `just kokkos-test serial-debug` and `just kokkos-test openmp-release`; each built successfully
and passed 11/11 tests. Configured and built the Ada CUDA preset with
`nix develop "$PWD/picasso/labs/pratico#cuda" --command cmake -S kokkos --preset cuda-release`
and `nix develop "$PWD/picasso/labs/pratico#cuda" --command cmake --build kokkos/build/cuda-release`;
the build completed successfully (compile-only; no CUDA model execution). `just vale docs/log/README.md
docs/log/2026-12-05-cuda-srce-shared-scratch-overlap.md` could not find Vale on the host or in
the repo's default development shell. The same files passed with 0 errors, warnings, or
suggestions using `nix shell nixpkgs#vale --command vale docs/log/README.md
docs/log/2026-12-05-cuda-srce-shared-scratch-overlap.md`.

## Result

(v) The source layout and indices establish the overlapping slices, and the matrix artifacts
establish a deterministic CUDA/Fortran mismatch on an SRCE-active entry. The Serial debug and
OpenMP release suites pass 11/11 each; the Vale documentation check passes with 0 findings. The
mismatch was observed before this fix; the CUDA code compiles, but removal of the mismatch still
needs the owner's supervised CUDA validation phase ⚠.

## What it changes

The W3SDS4 slices now start at offsets `0, NSPEC, NSPEC+NK, NSPEC+2*NK, NSPEC+3*NK`, matching
the allocated `NSPEC + 4*NK` length. No W3SDS4 arithmetic changed. Re-run entry 004 with
`just regtest-top10-cuda` after the fix is built; the full owner validation phase remains
required before parity can be marked complete.
