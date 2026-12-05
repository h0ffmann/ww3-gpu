# CUDA W3SRCE parity discrepancy: static diagnosis stopped at the output boundary

Date, author, issue: 2026-12-05, Codex, #350.

## Question

Can the CUDA W3SRCE mismatch reported in issue #350 be assigned to a specific arithmetic operation or data path from source inspection alone, without running GPU or WW3 validation?

## What was done

- Read the current `origin/main` source at `dd45f2ee9f1e477fc91badf11f4d3e586c2bb433` in isolated branch `goal/350-cuda-srce-parity`. The read-only `WW3/` reference is pinned at `cd057c92bee0775f176203b4edec5b35be400f58` (v, `git rev-parse HEAD` and `git -C WW3 rev-parse HEAD`, 2026-12-05).
- Traced WW3's W3WAVE source-term branch: `WW3/model/src/w3wavemd.F90:2540-2559` selects `W3KOKKOS_SRCE` when `W3KOKKOS_SRCE_ON(IT)` is true and otherwise calls `W3SRCE` (v, source at the pin). The Kokkos Fortran wrapper initializes outputs, packs the point arguments, and calls `WW_SRCE` inside its OpenMP critical section (`WW3/model/src/w3kokkosmd.F90:2226-2285`, v, source at the pin). The C ABI `ww_srce` delegates to `ww_srce_ref1` (`kokkos/src/fortran_iface/srce_shim.cpp:1178-1190`, v, current `origin/main`).
- Traced the unified source kernel's sequence: `w3srce_team` runs `init`, repeated `step_a`, `dia`, `step_c`, then `finish` in that order (`kokkos/src/ww_kokkos/srce_kernel.hpp:730-752`, v, current `origin/main`). The WW3 caller also contains independently selectable Kokkos paths for `W3SPR4`, `W3SIN4`, `W3SNL1`, and `W3SDS4` (`WW3/model/src/w3srcemd.F90:1210-1220`, `1243-1254`, `1534-1541`, and `1622-1628`, v, source at the pin).
- Checked the production device math dispatch. `kokkos/src/ww_kokkos/libm_device.hpp:33-52` maps CUDA math calls to `ww::libm` when `WW_KOKKOS_LIBM` is enabled; `kokkos/src/ww_kokkos/st4_libmvec.hpp:37-64` routes the ST4 vector math operations through device `mvec_*` functions (v, current `origin/main`). The existing log records an owner-run `bash scripts/libm_bits.sh --device` sweep on an RTX 4090 and its standalone results, but that sweep does not identify which production operation produced the model-level mismatch (v, [2026-12-05 CUDA W3SRCE team-size tuning hook and device libm sweep](2026-12-05-cuda-srce-team-size.md)).
- Reviewed the open optimization PR #374's scope as reported in the parent task: it changes the SRCE/ST4 kernel and shim files. This diagnosis therefore makes no changes to those production files (v, parent-provided live PR scan, 2026-12-05).
- No GPU command, WW3 executable, or regtest was run in this investigation (v, command history for this worktree, 2026-12-05).

## Result

The owner-provided issue evidence reports a same-executable CUDA/Fortran `hs` maximum absolute difference of `2.384e-7`, with tolerance comparison passing, and bytewise differences in `out_grd.ww3` and `ww3.field.nc`; a resident CUDA run is also reported to show the discrepancy (v, owner-provided issue #350 run output, 2026-12-05). Those outputs establish a parity discrepancy but do not isolate a source-term subroutine, intermediate value, or arithmetic expression (v, evidence reviewed here).

Static source inspection confirms the production call and math-dispatch paths described above, but does not establish a particular incorrect operation. The standalone device math sweep is not a model-level call trace. No numerical correction is justified by the available static evidence (v, source review and the cited owner-provided evidence). The root cause and current-pin reproduction remain unresolved (⚠).

## What it changes

Keep #350 open as a validation blocker. In the owner's validation phase, first repeat the reported full `--kokkos SRCE` CUDA case against the same-executable Fortran path on the current source and WW3 pins. Then isolate the independently selectable source routines using the same input and build, beginning with `SNL1`, `SDS4`, `SIN4`, and `SPR4`; compare their output files and per-part execution counters. These runs require the owner-controlled GPU/WW3 validation phase and were not performed here (⚠). If a part alone reproduces the mismatch, inspect that part's optimized device code and matching Fortran routine; if the isolated parts pass while unified W3SRCE fails, capture intermediate state across the unified call before proposing a numerical change. Do not alter tolerances or arithmetic based on the present evidence.
