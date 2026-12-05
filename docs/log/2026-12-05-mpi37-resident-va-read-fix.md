# Multi-grid point output binds and syncs the resident grid only when needed

Date: 2026-12-05. Issue #328 (MPI-37). Main pin: `45d86a50`; WW3 pin at pickup:
`30cd099928291f671ce137b561971e7768ce763a` (v, `git rev-parse HEAD`, `git ls-tree HEAD WW3`, and
`git -C WW3 rev-parse HEAD`). The source edit is fork commit `cd057c92` on
`ww3-gpu/m37-resident-mpi-outputs`.

## Finding

(v) Read the pinned WW3 output map and callers with `nl -ba WW3/model/src/wmwavemd.F90 | sed -n
'1358,1393p'`, `nl -ba WW3/model/src/w3wavemd.F90 | sed -n '2825,2840p'`, and the audit map in
`docs/log/2026-12-04-mpi-audit-spectrum-reads.md`. Multi-grid unified point output selects grid
`I`'s `VA` and point arrays (`wmwavemd.F90:1359-1362`), but the Kokkos sync called `W3SETG(I)` only
for `KOKKOS_IOPE`; with IOPE disabled or PDLIB, `IGRID` could still name the preceding grid when
the field-output phase had not run (`FLG_O1` false). The sync also ran before checking `NRQPO`,
so a rank with no `IRQPO1` sends could trigger an unnecessary whole-grid device-to-host read.

The surrounding paths remain consistent with the pinned source map: restart streams intentionally
read all local spectrum columns (`w3wavemd.F90:3029,3137`; `w3iorsmd.F90:685,755`); track, point,
and boundary MPI sends read owned columns (`w3iotrmd.F90:790-829`, `w3initmd.F90:5321,5695`); and
multi-grid exchange readers use their per-grid column lists (`wminiomd.F90:382,1657,2778,3362`).
The shim already supports the required grid binding and column lists. No shim, output kernel, or
restart sync change was indicated by this audit.

## Change and evidence

The fork caller patch guards synchronization with `NRQPO /= 0` and calls `W3SETG(I)` before choosing
between the existing owned-column `W3KOKKOS_IOPE_READ` and whole-grid fallback. Thus zero requests
sync zero columns; active requests bind the `VA` owner grid, and preserve the existing read extent.
The block remains inside `W3_KOKKOS && W3_MPI`. See `kokkos/src/fortran_iface/PATCH.md` section 50.

(v) The scoped CPU build passed with exit 0, without running WW3:
`nix develop path:./picasso/labs/pratico#ww3 --command env WW3GPU_IN_SHELL=1
WW3GPU_SWITCH=switch_lab_mpi WW3GPU_KOKKOS=resident WW3GPU_MPI_RANKS=2 bash
scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only`. (v) Vale passed on the report, this index,
and `PATCH.md`: `nix shell nixpkgs#vale --command vale
docs/log/2026-12-05-mpi37-resident-va-read-fix.md docs/log/README.md
kokkos/src/fortran_iface/PATCH.md` (0 errors, warnings, suggestions). (v) `git diff --check` and
`git -C WW3 diff --check` pass. No regtest, MPI model run, or GPU execution was performed. Runtime
parity and transfer counts remain pending the owner's validation phase (ADR-0016 / ADR-0020).
