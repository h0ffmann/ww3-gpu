# `ww3_multi` under MPI: the point-output `VA` read is by column

Date, author, MPI plan M7, 2026-12-04. Session: `goal/42-m7-multi-mpi`.

## Question

Does the `resident` `VA` survive `ww3_multi` on `DIST MPI`: do the `WMIO*` exchanges sync only
the columns they read or write, and is any whole-spectrum copy left that the MPI geometry shows
is not needed?

## What was done

Read at the pin `WW3@35f5dbf9` (v): section 26's column syncs are complete for `MPI` there. Each
sync list in `wminiomd.F90` (`:382`, `:1657`, `:2324`, `:2778`, `:3362`, `:3460`) names exactly the
`JSEA` of the Fortran loop it wraps, and `WMREGI` stored those lists owner-filtered under
`W3_DIST`: `ISEND`/`NSND` count `ISPRO2 .EQ. IMPROC` (`wmgridmd.F90:3304`, `:3394`), `LJSEA`
follows `FLGREC` (`:3368`, `:3380`) and the `EQSTGE` lists cycle on `MAP3D(IY,IX,-4) .NE.
IMPROC` (`:4768`, `:4788`). The per-grid `IAPROC`/`NAPROC` the mapping uses are the split
communicator's, pointed by `W3SETO` (`w3odatmd.F90:1660-1662`).

The one whole read `WMWAVE` still made under `MPI` was before `MPI_STARTALL` of the `IRQPO1`
requests of `W3MPIP` (`wmwavemd.F90:1365-1370`). Those requests send `VA(1,JSEA)` only at the
corners this rank owns (`w3initmd.F90:5653-5688`), and under `MPI` `W3IOPE` reads no host `VA`
(the spectra arrive through `SPPNT`, `w3iopomd.F90:1223-1226`). At the fork branch
`ww3-gpu/m7-multi-mpi`, commit `9c2a5060`, `W3KOKKOS_IOPE_READ` builds that same column list
under `W3_MPI` (`w3kokkos_pntmd.F90:94-112`) and `WMWAVE` calls it instead of the whole read,
keeping the whole read with `WW_KOKKOS_IOPE` off and under PDLIB. The repository side raises the
shim's per-grid column-list cache `kMaxColSets` from 8 to 16, the count of distinct lists a
`DIST MPI` nesting run holds (`4(G-1)+2`); eviction only re-allocates buffers (v, the LRU of
`col_set`).

## Result

- (v) `gfortran -E -P` of `wmwavemd.F90` with `switch_lab_mpi` and no `KOKKOS` is the base
  `03adda91` text modulo blank lines: without the switch nothing changes.
- (v) `just kokkos-test serial-debug`: 11/11. `just kokkos-test openmp-release`: 11/11.
- (v) `WW3GPU_SWITCH=switch_lab_mpi bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only`
  built `ww3_multi` and `ww3_shel` against the fork branch at `9c2a5060` with `DIST MPI KOKKOS`;
  the default `switch_lab_shrd` pair built too (this PR).
- No ABI change: the fork still asks `ww_kokkos 0.14`, the repository installs `0.15.0`, and no
  entry point or packet moved.

## Not run

⚠ No `ww3_multi` MPI run. The `mww3_test_08` six-file `hs` difference of 2026-10-17 stays
open: explaining it needs the owner's runs (items 4 and 5 of the plan's workstation list), and
this change is static. The regtest matrix waits for the validation phase (ADR-0016,
ADR-0020 decision 5). Whether the section 26 syncs plus this column list hold byte-for-byte at
the exchanges under `MPI` is an argument read from the pin, not a measured verdict.
