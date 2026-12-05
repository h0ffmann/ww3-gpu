# MPI-07 audit: forcing and propagation writes to the resident spectrum

2026-12-04, agent, issue #279 (continues [MPI plan](../plans/2026-11-01-002-mpi-kokkos-plan.md) and #42).

## Question

At repo commit `f783275` with `WW3@30cd0999` (`git ls-tree origin/main WW3`), which forcing and
structured-propagation writes to `VA` in `model/src/w3wavemd.F90` trigger whole-spectrum
host-device syncs under the base lab MPI switch (`switches/switch_lab_mpi`) and the coastal case
(`kokkos/tests/fixtures/coast/`), how does the staged MPI propagation transport keep `VA` resident,
and what one-call-site fixes and part overrides remain?

## What was done

Static source inspection only (v, 2026-12-04, repo `f783275`, submodule `WW3@30cd0999`, no build or
runtime execution; WW3 regtests and GPU runs wait for the owner's validation phase per ADR-0016 and
ADR-0020):

- Target switch and case: `switches/switch_lab_mpi` (`DIST MPI PR3 UQ FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0 XX0 WNT1 WNX1 RWND CRT1 CRX1`), `kokkos/tests/fixtures/coast/ww3_grid.nml` (`RECT`, `CART`, `CLOS = NONE`, `FLCX = T`, `FLCY = T`, `FLCTH = T`, `FLCK = T`, `FLSOU = T`), and `kokkos/tests/fixtures/coast/ww3_shel.nml` (`WATER_LEVELS = 'T'`, `CURRENTS = 'T'`, `WINDS = 'H'`, `ICE_CONC = 'T'`, hourly forcing, no `ww3_strt` cold start).
- Fork call sites and wrappers at `WW3@30cd0999`: `model/src/w3wavemd.F90` (`:1301-1306`, `:1373-1404`, `:1468-1503`, `:1611`, `:2076-2220`), `model/src/w3initmd.F90` (`:1108-1185`), `model/src/w3updtmd.F90` (`W3UINI` `:1063-1318`, `W3UBPT` `:1329-1545`, `W3UICE` `:1806-2052`, `W3ULEV` `:2066-2614`), `model/src/w3kokkos_residentmd.F90`, `model/src/w3kokkos_updvmd.F90`, `model/src/w3kokkos_ulevmd.F90`, `model/src/w3kokkos_prop3md.F90`, `model/src/w3kokkos_exchmd.F90`, and `model/src/w3kokkos_cuda_mpi.c`.
- Repo shims, presets, and driver at `f783275`: `kokkos/src/fortran_iface/PATCH.md` sections 33, 34, 41, and 48, `kokkos/src/fortran_iface/resident_shim.cpp`, `kokkos/src/fortran_iface/ulev_shim.cpp`, `kokkos/src/fortran_iface/prop3_shim.cpp`, `kokkos/src/fortran_iface/part_flags.cpp`, `kokkos/src/fortran_iface/presets.txt`, `kokkos/src/ww_kokkos/updt_w3ulev.hpp`, and `scripts/ww3-gpu.sh`.

## Result

### 1. Audit of forcing and propagation `VA` writes

Other `VA` writes between `w3wavemd.F90:1250` and `:2230` (`W3_DEBUGRUN` `:1274-1288`, `W3_PDLIB`
`:1356-1360` and `:1614-1761`, `W3_SMC` `ARCTC` `:2215-2220`) are not compiled under
`switches/switch_lab_mpi` (v). `W3UBPT` (`w3wavemd.F90:1344`, `w3updtmd.F90:1329-1545`) updates
boundary buffers (`BBPI0`, `BBPIN`) and never reads or writes `VA` (v). `W3KTP3` (`:1892`, `:2321`)
stays resident when `KTP3` is active (in `PRESET resident`).

#### `W3UINI` (`model/src/w3wavemd.F90:1301-1306`)

- **Switch and runtime guard** (v): Always compiled; guarded by `IF ( FLIWND .AND. LOCAL )`
  (`w3wavemd.F90:1303, 1305`), where `LOCAL` is `IAPROC .LE. NAPROC` and `FLIWND` is set once in
  `W3INIT` (`w3initmd.F90:1170`, `FLIWND = RSTYPE.EQ.1` for a cold wind start with no `restart.ww3`,
  as in `coast`). Under `#ifdef W3_KOKKOS`, `W3KOKKOS_VA_HOST_WRITE` runs immediately before
  `W3UINI ( VA )`.
- **Indices read or written** (v): Writes only; reads no `VA`. Zeroes `A(1:NTH, 1:NK, 0:NSEAL)`
  (`w3updtmd.F90:1190`), then writes `A(1:NTH, 1:NK, 1:NSEAL)` (`:1235, :1261`), which aliases
  `VA(1:NSPEC, 0:NSEAL)`.
- **Ownership and sync** (v): `Ctx::side` starts as `Side::Host` (`resident_shim.cpp:49`) after
  `W3INIT` zeroes `VA` on the host (`w3initmd.F90:1108`). `W3KOKKOS_VA_HOST_WRITE` calls
  `host_sync(..., true)` (`resident_shim.cpp:240-258`), which binds `VA`, sees `Side::Host`, copies
  nothing (unless `WW_KOKKOS_VA_RESIDENT=1`), and keeps `Side::Host`.
- **First step vs. recurring (resolution)** (v): `FLIWND = .FALSE.` executes unconditionally inside
  the first `DO IT` iteration (`w3wavemd.F90:1611`), before any propagation or source kernel runs,
  and no other assignment sets `FLIWND` to `.TRUE.` anywhere in `model/src/`. Therefore `W3UINI`
  runs at most once per grid on the initial host-owned step and **never** reaches a recurring
  full-spectrum sync in `switch_lab_mpi` or `coast`. No violation.

#### `W3UICE` (`model/src/w3wavemd.F90:1373-1404`)

- **Switch and runtime guard** (v): Called when `FLICE .AND. DTI0.NE.0.` and `IDACT(13:13).NE.' '`
  (`w3wavemd.F90:1373, 1386`; active hourly on `coast` with `ICE_CONC = 'T'`). Inside `W3UICE`,
  `VA` writes compile only under `#ifdef W3_IC0` (`w3updtmd.F90:1955-2028`; `IC0` is in
  `switch_lab_mpi`). Under `#ifdef W3_KOKKOS` (`w3wavemd.F90:1391-1396`), `KOKKOS_UPDV` routes to
  `W3KOKKOS_UICE ( VA )`; otherwise `W3KOKKOS_VA_HOST_WRITE` runs before `W3UICE ( VA )`.
- **Indices read or written** (v): Writes only; reads no `VA`. Under `W3_IC0`, zeroes
  `VA(1:NSPEC, JSEA)` for owned sea points (`LOCAL .AND. IAPROC.EQ.ISPROC` via
  `INIT_GET_JSEA_ISPROC`) that transition from sea to ice (`w3updtmd.F90:1965`) or from ice to
  active non-dry sea (`:2001`).
- **Ownership and sync** (v):
  - With `KOKKOS_UPDV = .TRUE.` (`w3kokkos_updvmd.F90:85-138`, `PATCH.md` section 34): calls
    `ww_va_host_update` (binds and checks only, no `VA` copy, `resident_shim.cpp:550-562`), runs
    Fortran `W3UICE ( VA )` on the host, collects owned `JSEA` columns whose `MAPST2` ice bit
    changed to odd or zero, and calls `ww_va_device_zero_cols` (`resident_shim.cpp:406-459`) to
    zero those columns on `d_va` via `ww_va.zero_cols`. `Ctx::side` stays unchanged (`Side::Device`
    remains `Side::Device`). Because `W3UICE` never reads `VA`, `WW_KOKKOS_VA_POISON=1` on host `VA`
    cannot leak NaNs.
  - With `KOKKOS_UPDV = .FALSE.`: `W3KOKKOS_VA_HOST_WRITE` at `w3wavemd.F90:1394` forces a full D2H
    copy when `Side::Device` and flips ownership to `Side::Host`, causing a full H2D copy at the
    next device kernel.
- **First step vs. recurring** (v): On step 0 (`TICE(1) < 0`, `IDACT(13:13) = 'I'`), `VA` is
  `Side::Host` and `ww_va_device_zero_cols` returns early (`resident_shim.cpp:416`). On recurring
  ice updates (`IDACT(13:13) = 'U'`), `VA` is `Side::Device`; with `KOKKOS_UPDV = .TRUE.`, zero
  whole-spectrum copies occur.

#### `W3ULEV` (`model/src/w3wavemd.F90:1468-1503`)

- **Switch and runtime guard** (v): Called when `FLLEV .AND. DTL0.NE.0.` and `IDACT(5:5).NE.' '`
  (`w3wavemd.F90:1468, 1481`; active hourly on `coast` with `WATER_LEVELS = 'T'`). Under
  `#ifdef W3_KOKKOS` (`:1486-1491`), `KOKKOS_ULEV` routes to `W3KOKKOS_ULEV`; otherwise
  `W3KOKKOS_VA_HOST_WRITE` runs before `W3ULEV ( VA, VA )`.
- **Indices read or written** (v): Both reads and writes `VA(1:NSPEC, JSEA)` (aliased with
  `A(1:NTH, 1:NK, JSEA)`) for shallow sea points (`KDCHCK < KDMAX`) where `LOCAL` and
  `IBELONG == 1` (`GET_JSEA_IBELONG`): zeroes `VA(:,JSEA)` on new dry (`w3updtmd.F90:2395`) and new
  wet (`:2419`) points, and for active points with `RDK >= RDKMIN` reads `A(:,1:NK,JSEA)` (`:2466`),
  zeroes `VA(:,JSEA)` (`:2470`), redistributes action (`:2522, :2528`), divides `VA(1:NSPEC,JSEA)`
  (`:2538`), and optionally writes the high-frequency tail (`:2546`).
- **Ownership and sync** (v):
  - With `KOKKOS_ULEV = .TRUE.` (`w3kokkos_ulevmd.F90`, `ulev_shim.cpp:130-290`, `PATCH.md`
    section 48): `ww_ulev_va` acquires `dva` through `ww::resident::device_va` (0 copies when
    already `Side::Device`), runs `ww::updt::w3ulev<Exec>` on `dva`, fences `exec.fence()`, and
    marks `ww::resident::device_written(igrid)` (`Side::Device`). Only 1D/2D field and table arrays
    cross H2D/D2H (`ulev_shim.cpp:214-228, 267-274`). Note: on an output-only rank
    (`IAPROC > NAPROC`, `.NOT. LOCAL`), `w3ulev` skips `VA` (`updt_w3ulev.hpp:129`), though
    `ww_ulev_va` still calls `device_va` and `device_written` on that rank's `VA` slice.
  - With `KOKKOS_ULEV = .FALSE.`: `W3KOKKOS_VA_HOST_WRITE` at `w3wavemd.F90:1489` copies the whole
    `VA` D2H on every recurring water-level update and flips ownership to `Side::Host`, forcing a
    whole-`VA` H2D at the next device kernel.
- **First step vs. recurring** (v): On step 0 (`TLEV(1) < 0`, `IDACT(5:5) = 'I'`), `VA` is
  `Side::Host`; `KOKKOS_ULEV = .TRUE.` performs the one-time initial H2D here instead of at the
  first propagation or source kernel. On recurring updates (`IDACT(5:5) = 'U'`, 12 times on
  `coast`), `KOKKOS_ULEV = .FALSE.` triggers 12 whole-spectrum D2H + H2D round-trips, whereas
  `KOKKOS_ULEV = .TRUE.` triggers zero.

#### `ULEV` and `UPDV` opt-ins and needed part overrides

- Both `WW_KOKKOS_UPDV` and `WW_KOKKOS_ULEV` are in `kOptInOnly` (`part_flags.cpp:93-94`), so
  `WW_KOKKOS_ALL=1` leaves both off (v).
- `W3KOKKOS_UPDV_SETUP` (`w3kokkos_updvmd.F90:62-67`) and `W3KOKKOS_ULEV_SETUP`
  (`w3kokkos_ulevmd.F90:55-60`) both accept `W3_MPI` with `W3_DIST` (`switches/switch_lab_mpi`) and
  refuse `W3_PDLIB`; `ULEV` also refuses `W3_REF1`, `W3_TIDE`, `W3_SETUP`, `W3_S`, `W3_T`, `W3_T2`,
  and `W3_T3` (v).
- `kokkos/src/fortran_iface/presets.txt:9` defines
  `PRESET resident SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT`. `UPDV` is included, but **`ULEV` is
  missing** (v).
- **Overrides required today** (v):
  - Direct `ww3_shel` with `WW_KOKKOS_PRESET=resident`: export `WW_KOKKOS_ULEV=1` (explicit
    `WW_KOKKOS_<PART>` wins over `WW_KOKKOS_PRESET` and `kOptInOnly` at `part_flags.cpp:99`).
  - Driver `scripts/ww3-gpu.sh`: `run_model` unsets every `WW_KOKKOS_<part>` from the caller
    environment (`scripts/ww3-gpu.sh:1053`) and `kokkos_preset` (`:347-361`) does not expand
    `resident` inside a comma list, so `--kokkos resident` cannot be combined with an env override;
    pass the explicit list `--kokkos SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT,ULEV`.
  - Runs using `WW_KOKKOS_ALL=1` or partial lists without `UPDV`: also require `WW_KOKKOS_UPDV=1`
    whenever `FLICE` and `W3_IC0` are active.

#### Structured `W3XYP3` (`model/src/w3wavemd.F90:2076-2208`)

- **Switch and runtime guard** (v): Compiled under `W3_PR3`, `W3_UQ`, `W3_MPI`; called under
  `IF (FLCX .or. FLCY)` (`w3wavemd.F90:2076`) and `GTYPE .NE. UNGTYPE` (`:2104`, `RLGTYPE` on
  `coast`). `W3KOKKOS_PROP3_SETUP` (`w3kokkos_prop3md.F90:187-220`) accepts `RLGTYPE`/`CLGTYPE`
  without `ICLOSE_TRPL`, `W3_PDLIB`, `W3_MGP`, or `W3_MGG`, and calls `W3KOKKOS_EXCH_INIT`
  collectively on `MPI_COMM_WAVE`. `XYP3` is in `kOptInOnly` (`part_flags.cpp:91`) and in
  `PRESET resident` (`presets.txt:9`).
- **Indices read or written** (v): Reads and writes `VA(1:NSPEC, 1:NSEALM)` across all ranks
  `1..NAPROC` (owned components `IAPPRO(ISP) == IAPROC` directly in local columns
  `IP == IAPROC` and peer blocks; non-owned components `PK(1:NPK)` packed out and unpacked back
  into `VA(PK(j), 1:NSEALM)`). Ranks with `IAPROC > NAPROC` return immediately
  (`w3kokkos_prop3md.F90:376`).
- **Ownership and sync** (v): When `KOKKOS_XYP3 = .TRUE.`, `W3KOKKOS_VA_HOST_WRITE`
  (`w3wavemd.F90:2080`) and persistent `IRQSG1` `MPI_STARTALL`/`MPI_WAITALL` (`:2087`, `:2199`) are
  skipped. `VA` stays `Side::Device` throughout.
- **First step vs. recurring** (v): On step 0 (`IT = 0`, `DTG = 0`), propagation is skipped if no
  advection runs, or on the first propagation step `run_va` performs the one-time H2D if `VA` is
  still `Side::Host`. On all recurring steps, `VA` is already `Side::Device` and zero
  whole-spectrum syncs occur.

---

### 2. Structured propagation trace for the staged transport (`DEVICE = 0`)

At initialization, `W3KOKKOS_EXCH_INIT` (`w3kokkos_exchmd.F90:62-122`, `PATCH.md` sections 33 and
41) duplicates `MPI_COMM_WAVE` into `XCOMM(IMOD)` (`:95`) and agrees across all grid ranks via
`MPI_ALLREDUCE` (`:103-117`) on `XDEVICE(IMOD)`. By default (`WW_KOKKOS_XYP3_DEVICE_MPI` unset),
`XDEVICE(IMOD) = .FALSE.`, so `XYP3_MPI` (`w3kokkos_prop3md.F90:348-472`) sets `DEVICE = 0` (`:423`)
and allocates `HOST_SEND(CAPACITY)` and `HOST_RECV(CAPACITY)` (`:428-435`), where
`CAPACITY = MAX(1, NS, NR)` (`NS = (NSPEC - NSPLOC) * NSEALM`,
`NR = NSPLOC * (NAPROC - 1) * NSEALM`).

Each propagation step executes five ordered stages (v):

1. **Outbound pack, D2H unstage, and fence** (`w3kokkos_prop3md.F90:436`,
   `prop3_shim.cpp:1184-1188, 920-935, 892-916`):
   - `WW_XYP3_MPI_MOVE_BUFFER(..., PK, NPK, SEND_BUF, 0, 0)` enters `run_va("xyp3.pack", ..., writes=false)`
     (`prop3_shim.cpp:422-449`). `device_va` ensures `d_va` is current without marking
     `device_written` (`:439`).
   - `xyp3_mpi_move_on` stages `PK(1:NPK)` H2D (slot 30, `:895`), launches `ww_xyp3_mpi_pack`
     (`:905-910`) reading `dva[k * ns + li[j] - 1]` (`k = 1..NSEALM`, `j = 0..NPK-1`) into device
     slot 31, unstages slot 31 D2H into `HOST_SEND` (`:911`), calls `e.fence("ww_xyp3_mpi_move")`
     (`:912`), and accounts outbound bytes in `ww::resident::exchange_moved(nb, 0.0)` (`:914`).
2. **Outbound MPI exchange and completion** (`w3kokkos_prop3md.F90:441`,
   `w3kokkos_exchmd.F90:152-189`):
   - `W3KOKKOS_EXCH_PAIRS(IGRID, HOST_SEND, SOFF, SCNT, HOST_RECV, ROFF, RCNT)` posts all
     `MPI_IRECV` into `HOST_RECV(ROFF(IP)+1)` (`:168-173`), posts all `MPI_ISEND` from
     `HOST_SEND(SOFF(IP)+1)` (`:174-179`) on `XCOMM(IGRID)` with `XTAG = 1`, and completes every
     request with `MPI_WAITALL(NRQ, RQ(1:NRQ), MPI_STATUSES_IGNORE, IERR_MPI)` (`:180-181`).
3. **Propagation batch, scatter, D2H unstage, and fence** (`w3kokkos_prop3md.F90:444-463`,
   `prop3_shim.cpp:1089-1108, 478-656`):
   - `WW_XYP3_BATCH_MPI_BUFFERS(..., ROFF, RECV_BUF, SEND_BUF, NR, 0)` enters
     `run_va("xyp3.call", XYP3, ..., writes=true)`.
   - `xyp3_batch` stages `ROFF` (`:549`) and `HOST_RECV(1:NR)` (`:551`) H2D, zero-fills device
     `col.sbuf(1:NR)` (`:554-557`, preserving `W3MPIP`'s zero `SSTORE` padding past `NSEA`), runs
     `ww_xyp3_team` or `ww_xyp3_batch` (`:578-630`, gathering own points from `d_va` and peer
     points from `col.rbuf` via `Cols::get`, `:124-129`), and runs `ww_xyp3_scatter` (`:633-640`,
     writing own points directly to `d_va` and peer points to `col.sbuf` via `Cols::put`,
     `:130-140`, where `MAPSTA(IXY) /= 0`).
   - Unstages `col.sbuf` D2H into `HOST_SEND(1:NR)` (`:648`), accounts both directions in
     `ww::resident::exchange_moved(nb, nb)` (`:650`), calls `e.fence("ww_xyp3_batch")` (`:652`),
     and `run_va` calls `ww::resident::device_written(igrid)` (`:439`).
4. **Inbound MPI exchange and completion** (`w3kokkos_prop3md.F90:468`,
   `w3kokkos_exchmd.F90:152-189`):
   - `W3KOKKOS_EXCH_PAIRS(IGRID, HOST_SEND, ROFF, RCNT, HOST_RECV, SOFF, SCNT)` posts the
     transposed `MPI_IRECV` and `MPI_ISEND` pairs and waits on `MPI_WAITALL` (`:168-181`).
5. **Inbound unpack, H2D stage, and fence** (`w3kokkos_prop3md.F90:470`,
   `prop3_shim.cpp:1184-1188, 920-935, 892-916`):
   - `WW_XYP3_MPI_MOVE_BUFFER(..., PK, NPK, RECV_BUF, 1, 0)` enters
     `run_va("xyp3.unpack", ..., writes=true)`.
   - `xyp3_mpi_move_on` stages `PK(1:NPK)` (`:895`) and `HOST_RECV(1:n)` (`:896`) H2D, launches
     `ww_xyp3_mpi_unpack` (`:898-903`) writing `dva[k * ns + li[j] - 1] = b[q]`, calls
     `e.fence("ww_xyp3_mpi_move")` (`:912`), records `ww::resident::exchange_moved(0.0, nb)`
     (`:914`), and `run_va` calls `ww::resident::device_written(igrid)` (`:439`).

#### Allowed transfers vs. whole-spectrum syncs

- **Allowed transfers during a time step** (v):
  - Staged MPI exchange payloads (`HOST_SEND`/`HOST_RECV`, counted separately on `VA MPI exchange
    buffers filled` / `read`, `resident_shim.cpp:616-619`, ADR-0020 decision 4; bypassed entirely
    when `WW_KOKKOS_XYP3_DEVICE_MPI=1` passes opaque device pointers to `ww_xyp3_mpi_exchange_device`,
    `w3kokkos_cuda_mpi.c:17-47`). They never read or write host `VA` and never flip `Ctx::side` to
    `Side::Host`.
  - Small 1D/2D forcing, grid, dispersion, and boundary inputs (`CG`, `CX`, `CY`, `MAPSTA`, `BBPI0`,
    `BBPIN` in `XYP3`; `WLV`, `DW`, `WN`, `CG`, `UST`, `MAPSTA`, `MAPST2` in `ULEV`) and column
    index lists (`COLS` in `UPDV`).
  - One-time initial `VA` H2D copy after host initialization (`W3INIT` / `W3UINI`).
- **Whole-spectrum syncs (invariant violations)** (v):
  - Any recurring `W3KOKKOS_VA_HOST_WRITE` (or non-output `W3KOKKOS_VA_HOST_READ`) executed while
    `Ctx::side == Side::Device`, which increments `VA device-to-host copies` (`d2h`) and forces a
    matching `VA host-to-device copies` (`h2d`) at the next device kernel.

---

### 3. Reachable violations, fix task, and future replay commands

In `switches/switch_lab_mpi` + `kokkos/tests/fixtures/coast/` under `--kokkos resident` (or
`WW_KOKKOS_PRESET=resident`), exactly **one** forcing/propagation violation is reachable:

- **Fix task `MPI-07a`: Add `ULEV` to `PRESET resident` (or provide a `coast`/`FLLEV` preset override)**
  - **Call site**: `WW3/model/src/w3wavemd.F90:1486-1491` (already wired to `W3KOKKOS_ULEV`; no
    fork change needed for `switch_lab_mpi`).
  - **Affected slices**:
    - `kokkos/src/fortran_iface/presets.txt:9` (add `ULEV` to `PRESET resident` once validated;
      note that `W3KOKKOS_ULEV_SETUP` at `w3kokkos_ulevmd.F90:58-60` currently refuses `W3_REF1`,
      `W3_TIDE`, `W3_SETUP`, and `W3_PDLIB`, so either wire `W3_REF1`'s `W3SETREF` call at
      `w3updtmd.F90:2584` first or scope `ULEV` carefully if `resident` is used on
      `switch_lab_mpi_ref1`).
    - `scripts/ww3-gpu.sh:436` (update the `--self-test` assertion for `kokkos_preset resident`,
      and optionally allow `resident,<PART>` expansion in `kokkos_preset` at `:347-361` so callers
      can layer opt-in parts without repeating the full comma list).
  - **Static parity argument needed**:
    - `ww::updt::w3ulev` (`kokkos/src/ww_kokkos/updt_w3ulev.hpp`) already has its `-O3`
      GIMPLE/objdump parity argument (`kokkos/port_report/W3ULEV_KOKKOS.md`, `PATCH.md` section 48:
      no FMA, no libm, serial `ISEA` loop preserving `RD2` carry).
    - For `DIST MPI`, verify `ww::parall::get_jsea_ibelong`
      (`kokkos/src/ww_kokkos/parall_get_jsea_ibelong.hpp`) matches `GET_JSEA_IBELONG`
      (`w3parall.F90:1265-1384`) for `LPDLIB = .FALSE.`, `IAPROC = 1..NAPROC`, and
      `IAPROC > NAPROC`, and that `ww_ulev_va` touches only owned `JSEA` columns (`local &&
      ibelong == 1`) with the Fortran layout `VA(ITH + (IK-1)*NTH, JSEA)`.
  - **Immediate workaround without code edits** (v): run with
    `WW_KOKKOS_PRESET=resident WW_KOKKOS_ULEV=1` (direct `ww3_shel`) or
    `--kokkos SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT,ULEV` (`scripts/ww3-gpu.sh`).

#### Future poison and counter replay commands (validation phase ⚠)

Not run here (ADR-0016, ADR-0020). In the owner's validation phase, `scripts/ww3-gpu.sh` enables
`WW_KOKKOS_VA_POISON=1` and all `parts.d/*.txt` counters (`WW_KOKKOS_VA_COUNT=1`,
`WW_KOKKOS_ULEV_COUNT=1`, `WW_KOKKOS_PROP3_COUNT=1`) automatically under `--kokkos`:

```bash
# 1. Baseline resident preset (expected: recurring whole-VA H2D/D2H on each W3ULEV step)
WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=4 WW_KOKKOS_VA_POISON=1 \
  bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu --kokkos resident

# 2. With ULEV enabled (expected: 0 recurring forcing/propagation VA syncs, 0 files different)
WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=4 WW_KOKKOS_VA_POISON=1 \
  bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu \
  --kokkos SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT,ULEV

# 3. Complementary snapshot check without host poisoning
WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=4 WW_KOKKOS_VA_POISON=0 WW_KOKKOS_VA_CHECK=1 \
  bash scripts/ww3-gpu.sh --ww3-gpu coast --cpu \
  --kokkos SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT,ULEV
```

## What it changes

- Resolves `W3UINI` as a one-time cold-start host write (not a recurring sync) and confirms
  `W3UICE` (under `UPDV`) and structured `W3XYP3` (staged MPI transport) obey the resident-spectrum
  invariant on `switches/switch_lab_mpi` + `coast`.
- Identifies the one reachable violation under `--kokkos resident` (`W3ULEV` omitted from
  `presets.txt` and unset by `scripts/ww3-gpu.sh:1053`), defines fix task `MPI-07a`, and records
  the poison/counter replay commands for the validation phase.
