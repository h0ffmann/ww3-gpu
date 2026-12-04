# The matrix excuses the port's own banner lines (`port_banner`)

2026-12-04, asked for by the CPU validation phase
([entry](2026-12-04-cpu-validation-phase.md)). Every MPI entry that failed `WW3GPU_STRICT`
failed on one to three diagnostic text units (`fort.20` in `ww3_shel`, `fort.50-52` in
`ww3_multi`) whose only differing lines are the wiring's own announcements: the enabled
lines of `W3INIT` (`w3initmd.F90:785, :792, :800, :806, :812, :819, :826, :837, :844` at
`WW3@1ae76318`) and the parts line of `W3KOKKOS_REPORT` (`w3initmd.F90:871`), all written
to `NDSO` and all starting with two spaces and `Kokkos `. Two Fortran runs agree on those
files (both print `(0 of 19 on Kokkos)`), so the `ww3_self` excuse cannot apply, yet no
model value differs and `nccmp-tol` passes: the strict verdict punished the port for
saying it ran.

## The rule

In `regtests/cmake/run_entry.cmake`, after the `ww3_self` removal: a `fort.<n>` text unit
still listed as different is re-read with `diff` between the F and the K work directories;
if every differing line matches `^  Kokkos ` it is recorded as `port_banner`, leaves the
`test.comp` count, and is listed in `<log>.test_comp.banner.log`; the entry line gained
`port_banner=<n>`. Nothing else changed: a model field, a NetCDF, a restart, or any other
line still fails the entry, and the pair diff logs keep every banner line. The prefix
audit above is why a line match is enough: WW3's own output never starts `  Kokkos `, and
neither do values - only the wiring writes that prefix, to that unit.

A change to a comparison gate (AGENTS.md, "Never cheat a regtest tool"): human review
before merge. AGENTS.md, "Bit for bit", "What is excused" states the exception.

## What was run

- `just ww3-gpu-matrix-selftest`: ok (v) - the selection, argument lists and row verdicts
  on fixtures; the banner rule lives in the entry script, so its proof is the reruns below.
- `just ww3-gpu-matrix 6 mpi` on this machine (i9, 32 threads): rebuilding at the pin,
  the 43 MPI entries rerun with the new driver; results appended to this entry ⚠.
