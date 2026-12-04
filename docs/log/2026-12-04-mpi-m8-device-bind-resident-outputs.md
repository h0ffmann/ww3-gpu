# Per-output `VA` sync under `MPI` without blanket whole-spectrum reads

Date, author, issue #42 / PR #269, 2026-12-04. Session: `goal/42-m8-resident-mpi-outputs`.

## Question

At `WW3@0d80ab20`, `W3WAVE` still calls `W3KOKKOS_VA_HOST_READ` unconditionally at the top of its
output block under `W3_MPI` (`w3wavemd.F90:2711`), copying the entire spectrum `VA` from device
to host on every gridded, partition, point, track, or boundary output step. Can `W3_MPI` match
`W3_SHRD` and sync only what each output reader actually reads?

## What was done

Fork branch `ww3-gpu/m8-resident-mpi-outputs` (merged with `0d80ab20`, `PATCH.md` section 45; no
C ABI change, `ww_kokkos` stays `0.22.0`). The M8 node-local rank binding originally drafted on
this branch landed in PR #267 (`PATCH.md` section 43) and was dropped during the merge onto
`origin/main` (`f65e89c`).

What stays on this branch:

- Removed the blanket `W3KOKKOS_VA_HOST_READ` at the top of `W3WAVE`'s output block under
  `W3_MPI` (`w3wavemd.F90:2710-2714`).
- `W3CPRT` (`FLPART`) and `W3IOSF` (`J=6`) copy no `VA` when `KOKKOS_CPRT` is on.
- `W3OUTG` (`FLOUTG` / `FLOUTG2`) copies no `VA` when `KOKKOS_OUTG` is on; `IRQGO`/`IRQGO2`
  send gridded fields, not `VA`.
- Point output (`FLOUT(2)`, `IRQPO1` `MPI_STARTALL`) calls `W3KOKKOS_IOPE_READ` when
  `KOKKOS_IOPE .AND. .NOT. LPDLIB`, syncing only this rank's interpolation corners
  (`w3initmd.F90:5652-5688`).
- Boundary output (`FLOUT(5)`, `IRQBP1` `MPI_STARTALL`) calls `W3KOKKOS_IOBC_READ`, whose new
  `W3_MPI` branch syncs only this rank's `ISBPO` columns (`w3initmd.F90:5290-5305`).
- Track output (`J=3`, `W3IOTR`) enables `W3KOKKOS_IOTR_READ` under `W3_MPI` (`w3iotrmd.F90:253`,
  `:718`), syncing every masked `MAPFS(IY,IX) /= 0` column owned by this rank before section 4
  sends or reads `A(1,1,JSEA)` (`w3iotrmd.F90:790-819`).
- Restarts (`FLOUT(4)` / `FLOUT(8)` `IRQRS` and `J=4` `W3IORS`) keep `W3KOKKOS_VA_HOST_READ`.

## Result

- (v) `just kokkos-test serial-debug`: 11/11.
- (v) `just kokkos-test openmp-release`: 11/11.
- (v) `bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only` on `switch_lab_shrd`,
  `WW3GPU_SWITCH=switch_lab_mpi`, and `WW3GPU_SWITCH=switch_lab_mpi_ref1`: all built `ww3_shel`
  against `ww_kokkos 0.22.0`.
- (v) `python3 scripts/port_score.py --check`, `git diff --check`, and `vale` clean (0 errors).

## Not run

⚠ No `DIST MPI` runtime parity replay, no `WW_KOKKOS_VA_COUNT=1` measurement before and after,
no CUDA build or GPU run, and no WW3 regtest matrix run (postponed to the owner's validation
phase per ADR-0016 and ADR-0020).
