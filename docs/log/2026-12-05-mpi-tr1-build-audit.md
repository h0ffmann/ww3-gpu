# TR1 MPI build audit and shallow-water case

(v, checked 2026-12-05) This audit records the TR1 build result and checks the resident source-term integration against the pinned WW3 source. It does not run WW3 or a regtest. The main checkout is `c23b0240eff4c83d236dcdced775117e103c0db8`; its `WW3` gitlink is `30cd099928291f671ce137b561971e7768ce763a` (`git ls-tree HEAD WW3`). The source was read in the completed #335 checkout at that exact WW3 commit (`git -C /home/hoffmann/.codex/worktrees/issue-335-mpi-build-sweep/ww3-gpu/WW3 rev-parse HEAD`).

## Build evidence

(v) The completed #335 CPU/CUDA build-only sweep already built all seven switch variants on both backends. Its TR1 row reports exit code 0 for `switch_lab_mpi_tr1` on CPU and CUDA, with fresh `ww3_shel` hashes `48a2c9b43f7420df1e50758daeffe915c54337ca94256d380aa4f585f72a6692` and `963908244d70bdc20c689656db8e7a50993a312777af2a1fb5df987aa2a0bcfc`, respectively. The reproducible commands and per-build logs are recorded in [the #335 completion report](2026-12-04-mpi-build-only-sweep.md#completion-update-2026-12-05):

```sh
bash scripts/mpi-build-sweep.sh --backend cpu --output build/mpi-build-sweep/issue-335-complete/cpu
bash scripts/mpi-build-sweep.sh --backend cuda --output build/mpi-build-sweep/issue-335-complete/cuda
```

Those commands use the build-only path; no model executable, regtest or GPU was run. The CUDA link to `libcuda.so.1` is link-time evidence from the toolkit stubs, not evidence of a GPU driver or runtime execution.

## TR1 source and switch path

(v) The WW3 manual map identifies `TR1` as the Lumped Triad Approximation and maps it to `w3str1md.F90` ([source-terms.md](../ww3-manual/source-terms.md)). At the pinned fork, `model/src/w3srcemd.F90:479-480` documents `TR0` and `TR1` as mutually exclusive alternatives (“Choose one”); `switch_lab_mpi_tr1` selects `TR1` where `switch_lab_mpi` selects `TR0`. The `W3_TR1` compile guard imports `W3STR1MD` at `model/src/w3srcemd.F90:688-690`, allocates and initializes the triad arrays at `:854-856` and `:956-959`, then calls `W3STR1` at `:1574-1576`. Thus this build replaces the no-triad `TR0` choice with the `TR1` routine.

(v) Fork patch record section 47 says the supported non-PDLIB `TR1` build can use the resident `SRCE` path: it calls `W3STR1` after nonlinear interaction and before ST4, applies its `VSTR`/`VDTR` contributions in the source/diagonal sum, then applies the triad increment after DB1 ([PATCH.md §47](../../kokkos/src/fortran_iface/PATCH.md#47-tr1-in-the-resident-w3srce-batch)). The source confirms these locations at `model/src/w3srcemd.F90:1574-1576`, `:1834-1855`, and `:2126-2130`. `W3_TR1` is the triad compile-time guard; the MPI switch line is [switch_lab_mpi_tr1](../../switches/switch_lab_mpi_tr1). Runtime parity remains pending ⚠.

## Existing shallow-water case and depth input

(v) WW3's `regtests/ww3_tp1.9` is an existing one-dimensional nonlinear shoaling case for triad interactions, documented as the Beji and Battjes (1993) barred flume in `regtests/ww3_tp1.9/info`. Its grid namelist sets `DEPTH%FILENAME = '../input/NONLINEAR.depth'` in `regtests/ww3_tp1.9/input/ww3_grid.nml:61-64`; `DEPTH%SF = -1.` supplies the sign convention. The case is a candidate for later validation, not evidence that this build passed a runtime check. No WW3 runtime, regtest, or GPU work was performed for this audit.
