# Audit of output, restart and multi-grid spectrum reads under `MPI`

Date: 2026-12-04. Author: agent session (`goal/278-mpi-audit-spectrum-reads`). Issue: #278 (continuing [MPI port plan](../plans/2026-11-01-002-mpi-kokkos-plan.md) and #42).

## Question

At `f783275` with `WW3@30cd0999` (v, `git rev-parse HEAD` and `git -C WW3 rev-parse --short HEAD`), do all output, restart and multi-grid paths under `DIST MPI` synchronize the resident `VA` spectrum on the right grid, rank and column set without stale host reads or unnecessary whole-spectrum device-to-host copies?

## What was done

Static source audit only (no WW3 regtest, no MPI run, no CUDA build or GPU execution; runtime parity and transfer counts remain deferred to the owner's validation phase per ADR-0016 and ADR-0020 ⚠).

Started from `kokkos/src/fortran_iface/PATCH.md` sections 35, 36, 38 and 45, then read:

- `WW3/model/src/w3wavemd.F90:2690-3187` (`W3WAVE` section 4 output block)
- `WW3/model/src/w3initmd.F90:2378-2685`, `:4557-5388`, `:5650-5780` (`W3MPIO` and `W3MPIP` persistent request setup)
- `WW3/model/src/wmwavemd.F90:1230-1620` (`WMWAVE` sections 9 and 10)
- `WW3/model/src/wminiomd.F90:246-420`, `:1100-1165`, `:1563-1690`, `:1963-2350`, `:2696-2810`, `:3066-3475` (`WMIOBS`, `WMIOBG`, `WMIOHS`, `WMIOHG`, `WMIOES`, `WMIOEG`)
- `WW3/model/src/wmiopomd.F90:517-550`, `:639-1175` (`WMIOPP`, `WMIOPO`)
- `WW3/model/src/w3iopomd.F90:1210-1244`, `WW3/model/src/w3iobcmd.F90:653-682`, `WW3/model/src/w3iotrmd.F90:719-835`, `WW3/model/src/w3iorsmd.F90:674-780`, `WW3/model/src/w3iosfmd.F90:429-454`
- Fork shims `WW3/model/src/w3kokkos_residentmd.F90`, `w3kokkos_pntmd.F90`, `w3kokkos_outgmd.F90`, `w3kokkos_cprtmd.F90`
- Repository shims `kokkos/src/fortran_iface/resident_shim.cpp`, `outg_shim.cpp`, `cprt_shim.cpp`, `presets.txt`
- Switch sets `switches/switch_lab_mpi`, `switches/switch_lab_pdlib`, and `WW3/regtests/mww3_test_08/input/switch*` plus `ww3_multi_grdset_a.nml`

## Result

### 1. Switch combinations inspected (v, 2026-12-04)

- **MPI single-grid (`switches/switch_lab_mpi`)**: `DIST MPI PR3 UQ FLX0 LN1 ST4 STAB0 NL1 BT1 DB1 MLIM TR0 BS0 IC0 IS0 REF0 XX0 WNT1 WNX1 RWND CRT1 CRX1 O0..O7 O14`. No `PDLIB`, `IG1`, `O8`, `O9` or `T`. `W3KOKKOS_OUTG_SETUP` (`w3kokkos_outgmd.F90:82-90`), `W3KOKKOS_CPRT_SETUP` (`w3kokkos_cprtmd.F90:79-87`) and `W3KOKKOS_PNT_SETUP` (`w3kokkos_pntmd.F90:61-63`) all accept this switch.
- **Multi-grid (`WW3/regtests/mww3_test_08/input/switch`, `switch_ST4_PR3_UQ_MPI`, `switch_ST4_PR3_UQ_IS2_MPI`)**: all three use `DIST MPI PR3 UQ ST4 NL1 O0..O7` without `PDLIB`, `IG1`, `O8`, `O9` or `T`. `ww3_multi_grdset_a.nml` runs two grids (`outer`, `inner`) with gridded fields (`HS WND ICE DPT DIR`) and unified point output (`UNIPTS = .TRUE.`, 1 point in `points.list`). All three setup hooks accept these switches.
- **PDLIB (`switches/switch_lab_pdlib`)**: `PDLIB METIS DIST MPI ...`. `W3KOKKOS_OUTG_SETUP` and `W3KOKKOS_CPRT_SETUP` disable `OUTG` and `CPRT`; `W3KOKKOS_PNT_SETUP` allows `IOPE`, but every `W3_MPI` caller guards `.AND. .NOT. LPDLIB`, falling back to `W3KOKKOS_VA_HOST_READ`.

### 2. Spectrum read inventory under `DIST MPI` (v, `WW3@30cd0999`)

| Output or transfer class | First host read of `VA` | Owning rank / grid | Covered columns (`JSEA`) | Sync call |
|---|---|---|---|---|
| Gridded fields (`J=1`, `J=7`, `W3OUTG` / `W3IOGO`) | None on host when `KOKKOS_OUTG` is on: `ww_outg_va` reads `d_va` on device (`outg_shim.cpp:307`); `IRQGO`/`IRQGO2` send gridded fields, not `VA` (`w3initmd.F90:2428-2685`). Fallback: `W3OUTG` (`w3wavemd.F90:2767` or `w3kokkos_outgmd.F90:161`). | Every compute rank (`LOCAL = .TRUE.`) on active grid `IGRID`; `NAPFLD` gathers gridded fields. | None on host (device reads `1..NSEAL` via `INIT_GET_ISEA`). Fallback: `0..NSEALM` whole `VA`. | `W3KOKKOS_OUTG` (`w3wavemd.F90:2763`); fallback `W3KOKKOS_VA_HOST_READ` (`w3wavemd.F90:2765` or `w3kokkos_outgmd.F90:160`). |
| Partitioning and partition output (`FLPART`, `J=6`, `W3CPRT` / `W3IOSF`) | None on host when `KOKKOS_CPRT` is on: `ww_cprt_va` reads `d_va` on device (`cprt_shim.cpp:219`) and returns only `ICPRT`/`DTPRT` (`cprt_shim.cpp:411`); `W3IOSF` reads `ICPRT`/`DTPRT`, not `VA` (`w3iosfmd.F90:429-453`). Fallback: `W3CPRT` (`w3wavemd.F90:2754` or `w3kokkos_cprtmd.F90:191`). | Every compute rank (`LOCAL = .TRUE.`) on `IGRID`; `NAPPRT` writes in `W3IOSF`. | None on host (device reads `1..NSEAL` via `INIT_GET_ISEA`). Fallback: `0..NSEALM` whole `VA`. | `W3KOKKOS_CPRT` (`w3wavemd.F90:2746`); fallback `W3KOKKOS_VA_HOST_READ` (`w3wavemd.F90:2752`, `w3kokkos_cprtmd.F90:190`, `w3wavemd.F90:3054`). |
| Point output (`J=2`, `W3WAVE` `FLOUT(2)`) | `MPI_STARTALL(NRQPO, IRQPO1)` (`w3wavemd.F90:2836`) sending `VA(1,JSEA)` (`w3initmd.F90:5695`). Under `W3_MPI`, `W3IOPE` reads `SPPNT` via `IRQPO2`, never `VA` (`w3iopomd.F90:1222-1226`). | Every rank with `NRQPO /= 0` on `IGRID` (plus `NAPPNT` for land corner `0`); `NAPPNT` writes `W3IOPO`. | Owned interpolation corners `MAPFS(IPTINT(2,J,I),IPTINT(1,J,I))` mapped by `INIT_GET_JSEA_ISPROC`, plus column `0` on `NAPPNT` (`w3kokkos_pntmd.F90:99-113`). | `W3KOKKOS_IOPE_READ` (`w3wavemd.F90:2831`) when `KOKKOS_IOPE .AND. .NOT. LPDLIB`; else `W3KOKKOS_VA_HOST_READ` (`:2833`). |
| Boundary output (`J=5`, `W3WAVE` `FLOUT(5)`) | `MPI_STARTALL(NRQBP, IRQBP1)` (`w3wavemd.F90:2898`) sending `VA(1,JSEA)` (`w3initmd.F90:5321`). Under `W3_DIST`, `W3IOBC('WRITE')` reads `ABPOS` filled by `IRQBP2`, never `VA` (`w3iobcmd.F90:676-681`). | Every rank with `NRQBP /= 0` on `IGRID`; `NAPBPT` receives into `ABPOS` and writes. | Owned `ISBPO(1:NBO2(NFBPO))` mapped by `INIT_GET_JSEA_ISPROC` (`w3kokkos_pntmd.F90:145-151`). | `W3KOKKOS_IOBC_READ` (`w3wavemd.F90:2893`) when `KOKKOS_IOPE .AND. .NOT. LPDLIB`; else `W3KOKKOS_VA_HOST_READ` (`:2895`). |
| Track output (`J=3`, `W3IOTR`) | Non-`NAPTRK` ranks: `MPI_SEND(A(1,1,JSEA), ...)` (`w3iotrmd.F90:807`) for all masked `MAPFS /= 0` before checking `TSTSTR == 'SEA'`. `NAPTRK`: `A(ITH,IK,JSEA)` (`w3iotrmd.F90:829`) for local `SEA` points. | Every rank owning a masked `MAPFS(IY,IX) /= 0` point on `IGRID`; `NAPTRK` receives and writes. | Owned `MAPFS(IY,IX) /= 0` where `MASK1(IY,IX)` is true (`w3kokkos_pntmd.F90:180-203`). | `W3KOKKOS_IOTR_READ` (`w3iotrmd.F90:723`) when `KOKKOS_IOPE .AND. .NOT. LPDLIB`; else `W3KOKKOS_VA_HOST_READ` (`w3wavemd.F90:3024`). |
| Restart stream 1 (`J=4`, `FLOUT(4)`) | `W3IORS('HOT', ...)` (`w3wavemd.F90:3031`): `VA(1:NSPEC,JSEA)` (`w3iorsmd.F90:685` non-server, `:755` `NAPRST` server) and `IRQRSS` sends `VA(1,JSEA0)` (`w3initmd.F90:5242`, `w3iorsmd.F90:767`). Note: `IRQRS` (`w3wavemd.F90:2855`) sends `UST`/`USTDIR`/`FP`/`OARST` fields, not `VA` (`w3initmd.F90:4574-5196`). | All compute ranks (`IAPROC <= NAPROC`) on `IGRID`; `NAPRST` gathers when `IOSTYP > 0`. | All local sea columns `1..NSEAL` (whole `VA` synced). | `W3KOKKOS_VA_HOST_READ` (`w3wavemd.F90:2853` if `NRQRS /= 0`, and `:3029` unconditionally). |
| Restart stream 2 (`J=8`, `FLOUT(8)`) | `W3IORS('HOT', ...)` (`w3wavemd.F90:3139`), same `w3iorsmd.F90` reads as stream 1. | All compute ranks (`IAPROC <= NAPROC`) on `IGRID`; `NAPRST` gathers when `IOSTYP > 0`. | All local sea columns `1..NSEAL` (whole `VA` synced). | `W3KOKKOS_VA_HOST_READ` (`w3wavemd.F90:2872` if `NRQRS /= 0`, and `:3137` unconditionally). |
| Multi-grid unified point output (`WMWAVE` section 9.d) | `MPI_STARTALL(NRQPO, IRQPO1)` (`wmwavemd.F90:1380-1381`) for grid `I`; `W3IOPE` (`:1396`) receives via `IRQPO2`; `WMIOPO` (`wmwavemd.F90:1563`) gathers `SPCO`, reading no `VA`. | Ranks in `MPI_COMM_GRD /= MPI_COMM_NULL` with `NRQPO /= 0` for grid `I`; `NAPPNT` writes via `WMIOPO`. | Same per-grid `W3MPIP` corner list for grid `I` (`w3kokkos_pntmd.F90:99-113`). | `W3KOKKOS_IOPE_READ` (`wmwavemd.F90:1374`) when `KOKKOS_IOPE .AND. .NOT. LPDLIB`; else `W3KOKKOS_VA_HOST_READ` (`:1376`, **bug found**, see section 4). |
| Multi-grid transfers (`WMIOBS`, `WMIOHS`, `WMIOHG`, `WMIOES`, `WMIOEG`) | `WMIOBS` reads `VA(:,JSEA)` (`wminiomd.F90:401`), `WMIOHS` (`:1683`), `WMIOES` (`:2802,:2812`), `WMIOEG` (`:3367,:3436`). `WMIOHG` writes `VA(:,JSEA)` (`:2314`); `WMIOBG` writes `ABPIN`/`BBPIN` only (`:1131-1158`). | Ranks in grid `IMOD` communicator; each `WMIO*` calls `W3SETO`/`W3SETG`/`W3SETW`/`W3SETA` for `IMOD` first. | Owned `NBI2S` (`WMIOBS`), `HGSTGE%ISEND` (`WMIOHS`), `HGSTGE%LJSEA` (`WMIOHG`), `EQSTGE%SJS` (`WMIOES`), union of `EQSTGE%JSEA` (`WMIOEG`). | `W3KOKKOS_VA_READ_COLS` (`wminiomd.F90:382`, `:1657`, `:2778`, `:3362`); `W3KOKKOS_VA_WRITE_COLS` (`:2324`, `:3460`). |

**Legitimate whole-field reads and fallbacks:**

1. **Both restart streams (`J=4`, `J=8`)** legitimately read all `1..NSEAL` columns of `VA` to checkpoint every sea point; a whole-spectrum `W3KOKKOS_VA_HOST_READ` is required. Calling `W3KOKKOS_VA_HOST_READ` before `IRQRS` (`w3wavemd.F90:2853`, `:2872`) as well as before `W3IORS` (`:3029`, `:3137`) does not copy twice in normal runs because `host_sync` sets `c->side = Side::Both` (`resident_shim.cpp:234`); it only increments `host_reads` twice and would double round-trips under `WW_KOKKOS_VA_RESIDENT=1`.
2. **Disabled parts and runtime fallbacks**: turning off `WW_KOKKOS_OUTG`, `WW_KOKKOS_CPRT` or `WW_KOKKOS_IOPE`, compiling with an unsupported switch (`IG1`, `O8`, `O9`, `T` for `OUTG`; `T` for `CPRT`), or hitting a Fortran-only field (`CALC_U3STOKES`, `SKEWNESS`, `CALC_WBT`, unallocated 3-D/`P2SMS` in `w3kokkos_outgmd.F90:136-163`) or NaN depth / `PTMEAN` overflow (`w3kokkos_cprtmd.F90:130-193`) falls back to `W3KOKKOS_VA_HOST_READ`. Under `WW_KOKKOS_STRICT=1`, `OUTG` and `CPRT` fallbacks abort via `KOKKOS_FALLBACK`.
3. **PDLIB fallback**: under `W3_PDLIB`, `KOKKOS_OUTG` and `KOKKOS_CPRT` are disabled at setup, and every `W3_MPI` partial-read guard checks `.AND. .NOT. LPDLIB`, routing to `W3KOKKOS_VA_HOST_READ`. Because no resident device writer runs under `W3_PDLIB`, `c.side` stays `Side::Host` (`resident_shim.cpp:49,250-252`), so `W3KOKKOS_VA_HOST_READ` copies nothing. `WMIOHG` and `WMIOEG` also call `PDLIB_exchange2Dreal_zero(VA)` (`wminiomd.F90:2338`, `:3470`) after `W3KOKKOS_VA_WRITE_COLS`, which is safe only while `VA` stays host-owned under PDLIB.

### 3. Per-grid storage and grid-change trace (v, `WW3@30cd0999`)

In `kokkos/src/fortran_iface/resident_shim.cpp`, per-grid resident state lives in `std::map<int, Ctx> grids()` keyed by `IGRID` (`:61-64`). Each `Ctx` binds `(host = VA(1,0), nspec, nsealm)` once on first sync (`bind()`, `:135-158`), owns `DevVa d` (`nspec x (nsealm+1)`), tracks `Side side` (`Host`, `Device`, `Both`), and caches up to `kMaxColSets = 16` sorted `ColSet` gather/scatter buffers (`:45-58, 74`). If a call passes a `VA` address or shape that does not match `grids()[IGRID]`, `bind()` returns `nullptr` (`WW_KOKKOS_ERR_BAD_SHAPE`) and `W3KOKKOS_RESIDENTMD` aborts via `EXTCDE(1)` (`w3kokkos_residentmd.F90:154-158`).

Trace across a two-grid cycle (`outer` = grid 1, `inner` = grid 2, as in `mww3_test_08`):

1. **Grid 1 step**: `WMWAVE` calls `W3SETG(1)` / `W3SETW(1)` and `W3WAVE(1, ...)` (`wmwavemd.F90:969` or `:1307`). Resident kernels update `grids()[1].d` and mark `grids()[1].side = Device`.
2. **Grid 1 -> Grid 2 boundary stage**: `WMIOBS(1)` (`wminiomd.F90:246-249, 382`) binds `IGRID=1` and `VA => WDATA(1)%VA`, then calls `W3KOKKOS_VA_READ_COLS` for owned `NBI2S` columns. `host_read_cols` (`resident_shim.cpp:291-341`) gathers only those columns from `grids()[1].d` to `WDATA(1)%VA`, leaving `grids()[1].side = Device`.
3. **Grid change to Grid 2**: `WMIOBG(2)` (`wminiomd.F90:685, 703-705, 1131-1158`) updates `ABPIN`/`BBPIN` (no `VA` read). `W3WAVE(2, ...)` binds `IGRID=2` and `VA => WDATA(2)%VA`; resident kernels update `grids()[2].d` (`grids()[2].side = Device`).
4. **Grid 2 -> Grid 1 two-way feedback (host write reflected to resident copy)**:
   - `WMIOHS(2)` (`wminiomd.F90:1563-1566, 1657`) selects grid 2 and reads `HGSTGE(1,2)%ISEND(:,1)` via `W3KOKKOS_VA_READ_COLS`.
   - `WMIOHG(1)` (`wminiomd.F90:1963-1966, 2310-2325`) switches back to grid 1 (`IGRID=1`, `VA => WDATA(1)%VA`), overwrites host `VA(:, JSEA)` for `JSEA = HGSTGE(1,2)%LJSEA(1:NTOT)` (`:2310-2316`), and calls `W3KOKKOS_VA_WRITE_COLS(KN, KCOLS)` (`:2324`). `host_wrote_cols` (`resident_shim.cpp:349-401`) packs those host columns into `h_buf`, copies `h_buf -> d_buf`, and scatters `d_buf -> grids()[1].d`, keeping `grids()[1].side = Device` (and updating `c.snap` first so `WW_KOKKOS_VA_CHECK=1` still detects any unlisted host write). Equal-rank `WMIOEG` uses the same pair (`wminiomd.F90:3362` read, `:3460` write-back).
5. **Unified point output across grids (`WMWAVE` section 9.d, `wmwavemd.F90:1359-1414`)**:
   - At `wmwavemd.F90:1258`, `W3SETW(I)` points `VA` to grid `I`. At `:1361`, `W3SETO(I)` points `NOPTS`, `IPTINT`, `NRQPO`, `IRQPO1`, `IAPROC`, `NAPPNT` to grid `I`.
   - With `KOKKOS_IOPE .AND. .NOT. LPDLIB`, `:1373` calls `W3SETG(I)` so `IGRID` and `MAPFS` match grid `I`, then `W3KOKKOS_IOPE_READ` (`:1374`) copies only owned `IRQPO1` corners of `grids()[I].d` without changing `grids()[I].side`. `MPI_STARTALL(NRQPO, IRQPO1)` (`:1380-1381`) sends them; `W3IOPE` (`:1396`) on `NAPPNT` receives into `SPPNT` and writes `SPCO`; `WMIOPO` (`:1563`) gathers `SPCO` across grids with no `VA` access.
   - Without `KOKKOS_IOPE` (or under `LPDLIB`) when `FLG_O1` is false (`W3WAVE(I)` did not run in section 9.b, skipping `W3SETG(I)` at `:1292`), `:1376` calls `W3KOKKOS_VA_HOST_READ` with `VA => WDATA(I)%VA` while `IGRID` still holds the previous grid `J /= I`.

### 4. Discovered bug: one-reader fix task

**Defect (`WW3/model/src/wmwavemd.F90:1363-1382`)**: in `WMWAVE` section 9.d (`UNIPTS` and `FLG_O2` under `W3_KOKKOS` and `W3_MPI`):

1. **Wrong-grid binding / stale or aborted host read**: `W3SETG ( I, MDSE, MDST )` is called only inside the `IF ( KOKKOS_IOPE .AND. .NOT. LPDLIB )` branch (`:1373`), not in the `ELSE` branch (`:1376`, `CALL W3KOKKOS_VA_HOST_READ`). When `FLG_O1` is `.FALSE.` and `FLG_O2` is `.TRUE.` after a grid change, `VA` points to grid `I` (`:1258`) while `IGRID` still points to the prior grid `J /= I`. `ww_va_host_read` then fails `bind()` (`resident_shim.cpp:149-156`) with `WW_KOKKOS_ERR_BAD_SHAPE` and aborts, or binds grid `J` to grid `I`'s `VA`.
2. **Excessive whole-spectrum copy when `NRQPO == 0`**: lines `1372-1377` execute unconditionally before `IF ( NRQPO.NE.0 )` (`:1380`). On any rank with `NRQPO == 0` for grid `I` (such as `NOPTS == 0` on that grid or owning none of its corners) and `KOKKOS_IOPE` off, `W3KOKKOS_VA_HOST_READ` copies the entire spectrum of grid `I` to the host even though zero `IRQPO1` requests are started.

**Separate one-reader fix task**:

- **Fork lines**: `WW3/model/src/wmwavemd.F90:1363-1382` (one reader: `WMWAVE` unified point output `IRQPO1` send path).
- **Change**: guard the `#if defined(W3_KOKKOS) && defined(W3_MPI)` sync block with `IF ( NRQPO .NE. 0 ) THEN` (matching `w3wavemd.F90:2825-2836`) and move `CALL W3SETG ( I, MDSE, MDST )` above `IF ( KOKKOS_IOPE .AND. .NOT. LPDLIB )` so both branches bind `IGRID = I` matching `VA => WDATA(I)%VA`.
- **Column contract**: when `NRQPO == 0`, sync 0 columns (no call). When `NRQPO /= 0` and `KOKKOS_IOPE .AND. .NOT. LPDLIB`, sync only this rank's owned `IRQPO1` corner columns of grid `I` (plus column `0` on `NAPPNT` for land corners). When `NRQPO /= 0` and `.NOT. KOKKOS_IOPE .OR. LPDLIB`, sync whole `VA` of grid `I` (`IGRID = I`, `0..NSEALM`).
- **Affected switches**: `DIST MPI KOKKOS` with `ww3_multi` (`UNIPTS = .TRUE.`), including `switches/switch_lab_mpi` and `mww3_test_08` (`switch`, `switch_ST4_PR3_UQ_MPI`, `switch_ST4_PR3_UQ_IS2_MPI`), especially with `WW_KOKKOS_IOPE=0` or `PDLIB` when a unified point output time does not coincide with a grid's regular output time (`FLG_O1 = .FALSE., FLG_O2 = .TRUE.`).
- **Deferred validation command** ⚠ (validation phase, ADR-0016 / ADR-0020):
  - `WW3GPU_SWITCH=switch_lab_mpi WW3GPU_KOKKOS=SRCE,XYP3,KTP3,OUTG,UPDV,CPRT WW_KOKKOS_VA_COUNT=1 WW_KOKKOS_VA_POISON=1 just ww3-gpu-matrix-run mww3_test_08` (with `ALLDATE%POINT` offset from `ALLDATE%FIELD` so `FLG_O1 = .FALSE., FLG_O2 = .TRUE.` occurs on a grid switch) and the same with `WW3GPU_KOKKOS=resident`; verify 0 files different in `test.comp`, 0 `WW_KOKKOS_ERR_BAD_SHAPE` aborts, and `VA device-to-host copies: 0` on ranks with `NRQPO == 0`.

### 5. Future validation replays and observables (deferred ⚠, ADR-0016 / ADR-0020)

Every replay below compares `--ww3-gpu` against `--ww3-noaa` on `switch_lab_mpi` (or `mww3_test_08`'s MPI switch) with `WW_KOKKOS_PRESET=resident`, `WW_KOKKOS_VA_COUNT=1`, `WW_KOKKOS_VA_POISON=1`, and `WW_KOKKOS_STRICT=1` (`test.comp` must report 0 files different):

- **Gridded fields (`J=1`)**: single-grid MPI case with `OUTG` enabled (`ww3_tp2.1` or `bench_small` under `switch_lab_mpi`). Observable: `VA device-to-host copies: 0`, `OUTG=0` fallbacks, byte-identical `out_grd.ww3`.
- **Partitioning (`FLPART`, `J=6`)**: single-grid MPI case requesting partition fields and `out_pnt`/partition file (`W3CPRT` + `W3IOSF`). Observable: `VA device-to-host copies: 0`, `CPRT=0` fallbacks, byte-identical `partition.ww3` and `PHS`/`PTP` fields.
- **Point output (`J=2`)**: single-grid MPI case with `FLOUT(2)` (`points.list`). Observable: `VA device-to-host copies: 0`, `VA partial device-to-host copies > 0` with `VA partial columns copied` bounded by owned corners (at most `4*NOPTS`), byte-identical `out_pnt.ww3`.
- **Boundary output (`J=5`)**: single-grid MPI case with `FLOUT(5)` (`nest.ww3`). Observable: `VA device-to-host copies: 0`, `VA partial columns copied` equal to owned `ISBPO` count per step, byte-identical `nest.ww3`.
- **Track output (`J=3`)**: single-grid MPI case with `track_i.ww3` (`FLOUT(3)`). Observable: `VA device-to-host copies: 0`, `VA partial columns copied` equal to owned masked `MAPFS /= 0` count per step, byte-identical `track_o.ww3`.
- **Restart streams 1 and 2 (`J=4`, `J=8`)**: single-grid MPI case writing both `FLOUT(4)` and an offset `FLOUT(8)` restart (non-server `IOSTYP=0` and data-server `IOSTYP>0`). Observable: `VA device-to-host copies` increments by 1 per restart time, byte-identical `restart*.ww3` and resumed run.
- **Multi-grid point output and transfers (`WMWAVE` + `WMIO*`)**: `mww3_test_08` (`grdset_a`, 2 grids, `UNIPTS = .TRUE.`) under `DIST MPI`. Observable: `VA device-to-host copies: 0`, `VA partial device-to-host copies > 0` (`WMIOBS`/`WMIOHS`/`WMWAVE` `IRQPO1`), `VA partial host-to-device copies > 0` (`WMIOHG`), 0 `WW_KOKKOS_VA_CHECK` / `WW_KOKKOS_VA_POISON` failures, byte-identical `out_grd.*` and `out_pnt.points`.

## What it changes

- Records the complete `DIST MPI` spectrum-read audit at `f783275` / `WW3@30cd0999` and isolates one concrete fork defect in `WW3/model/src/wmwavemd.F90:1363-1382` as a self-contained one-reader fix task.
- No code, switch, pin or ledger status changed.
