# MPI unit M3: CPRT, UPDV and IOPE under DIST MPI

2026-12-04. Owner's session instruction ("go to main and keep importing Fortran logic to Kokkos,
to allow FULL GPU run; dont improve code, just translate fortran correctly") took the M3 gate of
[the MPI plan](../plans/2026-11-01-002-mpi-kokkos-plan.md) off; the M2 timing (its item 5) stays
unrecorded ⚠. Plan of this unit:
[2026-12-04-001-mpi-m3-cprt-updv-iope-plan.md](../plans/2026-12-04-001-mpi-m3-cprt-updv-iope-plan.md).

## What

The three parts of the `resident` preset that stopped under `DIST MPI` in `KOKKOS_PART` now accept
it: `CPRT` and `UPDV` run on the resident `VA` at the local `JSEA` columns with the global `ISEA`
from the same `INIT_GET_ISEA` / `INIT_GET_JSEA_ISPROC` maps the wrapped Fortran calls
(w3parall.F90:1236-1237, :1487 at `WW3@9ef41ada`), and `IOPE` is accepted where its column readers
are not compiled (under MPI the spectra arrive through the `W3MPIO` requests, w3initmd.F90:5677,
:5740, on the host `VA` the output-time read of w3wavemd.F90:2671-2674 keeps current). The
partition-point exchange stays in `W3IOSF` and the Fortran; `W3_PDLIB` (unit M6) and `W3_T` stay
refused. `ww_cprt_va`'s packet grows `IAPROC`, `NAPROC`; `ww_kokkos` goes to `0.14.0` and still
accepts the 13-key `SHRD` packet. `WW3/` moves to fork commit `9ef41ada`
(`ww3-gpu/mpi-m3-42`, one commit on the pin `9601dc1e`).

## What was run

- `just kokkos-test serial-debug`: 11/11 pass (v).
- `just kokkos-test openmp-release`: 11/11 pass (v).
- `WW3GPU_SWITCH=switch_lab_mpi bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only`:
  `ww_kokkos` 0.14 installed in `kokkos/build/openmp-release/install` and WW3 built in
  `build/ww3-gpu-openmp/ww3` against the fork branch (v).

## What was not run

- No `WW3` regtest, no `--ww3-gpu` run of M3 on any ranks, no device (ADR-0016; the GPU rule;
  ADR-0020 decision 5 keeps the matrix for the workstation with the owner) ⚠.
- No pair-to-pair byte comparison of `CPRT`/`UPDV` under MPI yet: the static argument of
  [PATCH.md §34](../../kokkos/src/fortran_iface/PATCH.md#34-cprt-updv-and-iope-under-mpi-ww3-gpumpi-m3-42)
  is an identity map under `SHRD` and the Fortran's own integer map under `MPI`; the first run is
  on the workstation list.
