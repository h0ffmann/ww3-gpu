# MPI unit M3: CPRT, UPDV and IOPE under `DIST MPI` - Plan

2026-12-04. Asked by the owner in a session ("go to main and keep importing Fortran logic to
Kokkos, to allow FULL GPU run; do not improve code, just translate Fortran correctly"). It works
unit M3 of [the MPI plan](2026-11-01-002-mpi-kokkos-plan.md), which says M3 to M5 "make it a whole
run". The plan gates M3 onward on the workstation timing M2 (its item 5); the owner's instruction
of this session takes the gate off. The M2 timing is still unrecorded ⚠.

## Goal

`--kokkos` parts CPRT, UPDV and IOPE run, or are truthfully accepted, under `DIST MPI` at
`WW3@9601dc1e`, so a `switch_lab_mpi` build with the resident preset no longer stops in
`KOKKOS_PART` (w3kokkosmd.F90:1237-1251). No statement of the translated arithmetic changes: what
moves is the sea-point index mapping of the wiring, and it is the same integer arithmetic the
Fortran of the same build uses.

## The facts at the pin (all (v), read 2026-12-04)

- **The MPI column map.** `INIT_GET_JSEA_ISPROC` (w3parall.F90:1236-1237): `JSEA = 1+(ISEA-1)/NAPROC`,
  `ISPROC = ISEA-(JSEA-1)*NAPROC`, compiled unconditionally (the W3_PDLIB branch is inside
  `IF (.NOT. LPDLIB)`), and under W3_SHRD `NAPROC = 1`, so it is the identity there.
  `INIT_GET_ISEA` (w3parall.F90:1483-1488): SHRD `ISEA = JSEA`; DIST `ISEA = IAPROC+(JSEA-1)*NAPROC`.
  Every switch file of the fork's regtests that names MPI also names DIST (v, the grep of
  `WW3/regtests`: only `manual/impl/switch.tex` matched without DIST).
- **UPDV (W3UICE, w3updtmd.F90:1806-2052).** One loop `DO ISEA=1, NSEA` over the global map
  (:1944, `IX/IY = MAPSF(ISEA,1/2)`); the only VA writes are `VA(:,JSEA) = 0.` at :1965 and :2001,
  each inside `IF (LOCAL .AND. (IAPROC .EQ. ISPROC))` with `JSEA/ISPROC` from
  `INIT_GET_JSEA_ISPROC`. `MAPST2`/`MAPICE` are full-grid `(NY,NX)` replicas, identical on every
  rank; `LOCAL = IAPROC <= NAPROC` (:1921). A rank with `IAPROC > NAPROC` has `ISPROC <= NAPROC`
  for every point, so the ownership test alone reproduces `LOCAL .AND. IAPROC.EQ.ISPROC`.
  The wrapper (w3kokkos_updvmd.F90:99-110) today feeds column `ISEA` under `JSEA = ISEA`; under
  MPI it feeds the owned `JSEA`, which is what the device `VA` columns mean (§33, §26).
- **CPRT (W3CPRT, w3iosfmd.F90:109-344).** `DO JSEA=1, NSEAL` (:243), `ISEA` by `INIT_GET_ISEA`
  (:248), global arrays (`MAPSF`, `MAPSTA`, `U10`, `U10D`, `DW`, `CG`, `WN`) indexed by `ISEA`,
  `VA` by `JSEA` (:265), `ICPRT`/`DTPRT`/`FINSIZ` all local (rows 1..NSEAL+1, `FINSIZ =
  ICPRT(NSEAL+1,2)-1` at :312). The partition-point exchange is not in W3CPRT: it is in W3IOSF
  (:575-637 `MPI_SEND/RECV` of ICPRT/DTPRT, `#ifdef W3_MPI`), so it stays Fortran, as M3 says.
  The kernel already loops `jsea` and reads VA by `jsea` (iosf_w3cprt.hpp:104); the only line
  assuming the SHRD map is `const int isea = jsea;` (:90).
- **IOPE (w3iopomd.F90:873-1293).** Under MPI it reads no host VA at all: the SHRD copy loop
  :1210-1218 is `#ifdef W3_SHRD`, and the spectra arrive through W3MPIO - `MPI_SEND_INIT` of
  `VA(1,JSEA)` (w3initmd.F90:5677, IRQPO1 started at w3wavemd.F90:2788-2790) into `SPPNT`
  (w3initmd.F90:5740, IRQPO2, waited at :1222-1225). The host VA it sends is made current by the
  whole read of every output time under MPI (w3wavemd.F90:2671-2674), which the resident rule
  allows before an output. Every call of the IOPE column readers is compiled only without MPI
  (w3wavemd.F90:2933, :2959, :2976; w3iotrmd.F90:719; wmwavemd.F90:1381), so under MPI the flag
  governs nothing and accepting it is a promise the port keeps by not needing to act.
- **Fallbacks.** CPRT's two Fortran fallbacks (NaN depth, PTMEAN's out-of-bounds read) call
  `W3KOKKOS_VA_HOST_READ` and the Fortran W3CPRT whole, which handles MPI itself; unchanged here.
  KOKKOS_CPRT stays refused under W3_T, and CPRT/UPDV stay refused under W3_PDLIB (`INIT_GET_ISEA`
  takes the YOW map under LPDLIB, w3parall.F90:1490-1499); PDLIB is unit M6.

## The change

| Piece | Where | What |
|---|---|---|
| Fork | new `ww3-gpu/mpi-m3-42` off `9601dc1` | `W3KOKKOS_UPDV_SETUP`/`W3KOKKOS_CPRT_SETUP`/`W3KOKKOS_PNT_SETUP` accept W3_MPI+W3_DIST (CPRT still not under W3_T, none under W3_PDLIB); `W3KOKKOS_UICE` lists the owned `JSEA` columns through `INIT_GET_JSEA_ISPROC`; `W3KOKKOS_CPRT` maps `ISEA` through `INIT_GET_ISEA` in its NaN scan and passes `IAPROC`, `NAPROC` as `IPAR(14)`, `IPAR(15)` (NIPAR 13 to 15); `find_package(ww_kokkos 0.14)` |
| Shim | `kokkos/src` | `cprt_c.hpp` names `WW_CPRT_IAPROC`/`WW_CPRT_NAPROC`; `cprt_shim.cpp` accepts `nipar` 13 (legacy: the SHRD map, as an install must satisfy 0.13 forks) or 15, relaxes `nseal /= nsea` to the DIST identity `iaproc+(nseal-1)*naproc <= nsea`; `iosf_w3cprt.hpp` computes `isea = iaproc+(jsea-1)*naproc` (identity under SHRD) |
| ABI | `kokkos/CMakeLists.txt` | 0.13.0 to 0.14.0: the `ww_cprt_va` key list grows two entries, no entry point removed or changed (a 0.13 fork keeps working, verified by the check below) |
| Ledger | `kokkos/ports.tsv`, `PATCH.md` §34, `docs/log/` | the MPI note on the rows, the caller-side section, the dated record |

## Static parity argument (ADR-0016)

No arithmetic statement is translated here. The mapping is integer division and multiplication
(`JSEA`, `ISPROC`, `ISEA`), computed on the host in Fortran by the same subroutines the wrapped
Fortran calls (w3parall.F90:1236-1237, :1483-1488), and on the device in `iosf_w3cprt.hpp` by the
identical expression; `ww_cprt_point` reads the same global array elements at the same `isea` the
Fortran's `INIT_GET_ISEA` gives, and the same VA column at the same `jsea`. Under SHRD the passed
`NAPROC=1`, `IAPROC=1` make every new expression the identity, so the wired SHRD path computes
exactly what it computed before, by construction, not by re-tuning. Contraction settings are
untouched (AGENTS.md, "Porting").

## Gates run now

1. `just kokkos-test serial-debug` and `just kokkos-test openmp-release`.
2. The fork branch configures and builds against the 0.14 install at `switch_lab_mpi`
   (`scripts/ww3-gpu.sh --build-only` form), and a 0.13-asking tree still configures against it
   (the compatibility rule of PATCH.md).
3. `python3 scripts/port_score.py --write` then `--check`; `just vale` on the pages touched.
4. No WW3 regtest runs, no `--gpu` run: the validation phase stays the owner's call (ADR-0016,
   the GPU rule).

## What this does not do

No timing, no `--gpu`, no PDLIB, no restart-split, no OUTG (M4) or reader sync (M5) change, and
the whole read at w3wavemd.F90:2671-2674 stays. `ww3_multi` grids keep their own story (§26). The
regtested rows of the ledger do not move.
