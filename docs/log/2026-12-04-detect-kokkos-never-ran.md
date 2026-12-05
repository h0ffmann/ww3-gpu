# Detecting a Kokkos path that never ran in the regtest matrix

2026-12-04, agent, #295 (MPI-19, handoff support for #286). Baseline: `f783275`, `WW3@30cd0999` (v, `git rev-parse --short HEAD` and `git -C WW3 rev-parse --short HEAD`).

## Question

A passing row in the regtest matrix (`regtests/`) does not by itself prove that a Kokkos routine executed. How do `kokkos_log`, the `W3INIT` Kokkos parts banner, and `kokkos_spectra` behave across the matrix's three selection modes (named routine, explicit part list or preset, and `all`), which shim counters can the matrix parser read, and how should an operator inspect a future entry's stored logs to establish that a Kokkos path actually ran?

## What was done

Static inspection of the matrix driver, fixtures, and shim exit printers at `f783275` with `WW3@30cd0999` (no WW3 regtest or GPU execution; verdict code unchanged):

- `regtests/cmake/run_entry.cmake` (lines 51-66, 211-280, 391-397): `active` routine selection, `kokkos_log` checks, parts-banner validation, and `kokkos_spectra` parsing.
- `regtests/cmake/ww3gpu_common.cmake` (lines 56-60, 117-220, 271-302, 507-539): environment setup (`ww3gpu_kokkos_env`), parts-line checker (`ww3gpu_parts_line_check`), routine log regexes (`ww3gpu_routine_log`), and row verdict (`ww3gpu_row_verdict`).
- `regtests/cmake/selftest.cmake` (lines 138-164, 197-219): fixture cases for row verdicts and parts-banner checks, executed via `nix run nixpkgs#cmake -- -P regtests/cmake/selftest.cmake` (v).
- `kokkos/src/fortran_iface/parts.d/*.txt`, `kokkos/src/fortran_iface/presets.txt`, `kokkos/src/fortran_iface/*_shim.cpp`, `kokkos/src/fortran_iface/part_flags.cpp`, and `WW3/model/src/w3kokkosmd.F90` / `w3initmd.F90`: audit of every `COUNT` variable and its stderr exit format (v).

## Result

### 1. Row verdict and `kokkos_spectra`

`ww3gpu_row_verdict` (`regtests/cmake/ww3gpu_common.cmake:514-539`) inspects only four columns of a summary row (`run_entry.cmake:391`): `ran` (col 4), `kokkos_log` (col 5), `test.comp` (col 6, under `WW3GPU_STRICT`), and `nccmp-tol` (col 7) (v). It does not inspect `kokkos_spectra` (col 10). The fixture `gqm-no-spectra` in `regtests/cmake/selftest.cmake:144` confirms that a row with `kokkos_log=yes`, `test.comp=0/9`, `nccmp-tol=PASS`, and `kokkos_spectra=0` passes even with `WW3GPU_STRICT=ON` (v).

### 2. Interpreting `kokkos_log`, the Kokkos parts banner, and `kokkos_spectra`

| Mode | Environment (`ww3gpu_kokkos_env`) | `kokkos_log` check (`run_entry.cmake:211-242`) | `kokkos_spectra` parser (`run_entry.cmake:243-280`) |
|---|---|---|---|
| Named routine (`WW3GPU_KOKKOS=""`, `WW3GPU_ROUTINES=SNL1` or list) | `WW_KOKKOS_ALL=0`, `WW_KOKKOS_STRICT=1`, `WW_KOKKOS_<R>=1`, all `*_COUNT=1` | Searches `work_K_<N>/{log.*,ww3_shel.out,ww3_multi.out}` for each active routine's `W3INIT` enabled regex (`ww3gpu_routine_log`, e.g. `Kokkos DIA (W3SNL1) enabled`). Does not parse the parts banner. | Scans `logs/<N>.K.log` for `^ww_kokkos: W3<R> (spectra\|points) computed: [0-9]+$` per active routine; sums matches (`<sum>` for 1 routine, `<R>:<sum>,...` for several). |
| Explicit part list or preset (`WW3GPU_KOKKOS=resident` or `SRCE,XYP3`) | `WW_KOKKOS_ALL=0`, `WW_KOKKOS_STRICT=1`, `WW_KOKKOS_<P>=1`, all `*_COUNT=1` | Collects every `Kokkos parts (K Kokkos, F Fortran):` line (`W3KOKKOS_REPORT`, `w3initmd.F90:871`). Every requested part must appear as ` <P>=K ` in every parts line (one per grid in `ww3_multi`); missing parts go to `logs/<N>.parts_missing.log`. | Scans `logs/<N>.K.log` for `^ww_kokkos: W3[A-Z0-9]+ (spectra\|points) computed: [0-9]+$`; sums per routine suffix (`<nm>:<sum>,...`), or writes `0` if nothing matches. |
| `WW3GPU_KOKKOS=all` | `WW_KOKKOS_ALL=1`, `WW_KOKKOS_STRICT` unset, all `*_COUNT=1` | Checks every `Kokkos parts (K Kokkos, F Fortran):` line only for `(n of m on Kokkos)` with `n > 0` (`ww3gpu_common.cmake:210-213`). Fails only if `n == 0` or the banner is absent; one `K` part yields `kokkos_log=yes` even if other parts resolved to `F`. | Same regex as explicit part list; writes `0` if no line matches. Uncovered calls are reported on stderr via `ww_kokkos: calls left on the Fortran (WW_KOKKOS_STRICT=1 stops instead):` (`part_flags.cpp:85`). |

### 3. Example: part resolves to Kokkos, routine count is zero

A run can produce `kokkos_log=yes` with `kokkos_spectra=0` in either of these cases:

1. **Wired at setup, never called during stepping**: on a grid with `IQTYPE <= 0` (GQM) or a zero-step / dry-point configuration under `WW3GPU_ROUTINES=SNL1`, `W3INIT` prints `Kokkos DIA (W3SNL1) enabled.` and `SNL1=K`, so `kokkos_log=yes` (v, `ww3gpu_common.cmake:511-513`). Because `ww_snl1` is never entered (or processes zero spectra), `snl1_shim.cpp:251` never registers its `atexit` printer (or prints `0`), leaving `kokkos_spectra=0`. The same occurs for `W3FLX1` to `W3FLX5`, where `flx_shim.cpp:139` prints a line only when `c > 0` (v).
2. **Wired and executed, but counter format not parsed**: under `WW3GPU_KOKKOS=XYP3,KTP3` or `OUTG`, the parts banner shows `XYP3=K KTP3=K` (`kokkos_log=yes`). Even when the shims print positive counts on stderr, `run_entry.cmake:261` requires the exact phrase `(spectra|points) computed:`, so `kokkos_spectra` stays `0` (v).

### 4. Synthetic log demonstrations: multi-rank sums, absent counters, and unreadable formats

#### Multi-rank repeated counts (summed across ranks)

In an MPI run, each rank writes its exit counter to stderr, merged into `logs/<N>.K.log`. Synthetic 4-rank output:

```text
ww_kokkos: W3SNL1 spectra computed: 420
ww_kokkos: W3SNL1 spectra computed: 418
ww_kokkos: W3SNL1 spectra computed: 421
ww_kokkos: W3SNL1 spectra computed: 419
```

`run_entry.cmake:247-251` and `261-275` sum every matching line, producing `1678` (named routine) or `SNL1:1678` (`WW3GPU_KOKKOS`) (v). The parser does not check how many ranks emitted a line: one active rank with three silent ranks still yields a positive sum, while four ranks printing `0` yield `0`.

#### Absent counter and Fortran fallback

Synthetic `logs/<N>.K.log` for an entry where `SNL1` was enabled in `W3INIT` (`kokkos_log=yes`) under `WW3GPU_KOKKOS=all`, `SRCE` fell back to Fortran, and `XYP3`/`OUTG` ran with non-matching counter formats:

```text
ww_kokkos: W3XYP3 batched calls: 12
ww_kokkos: W3XYP3 spectra: 1200
ww_kokkos: W3KTP3 point calls: 4800
ww_kokkos: W3OUTG Kokkos calls: 4
ww_kokkos: W3OUTG sea points: 400
ww_kokkos: calls left on the Fortran (WW_KOKKOS_STRICT=1 stops instead): SRCE=2160
```

Here `run_entry.cmake:261` matches zero lines and writes `kokkos_spectra=0` (v). In `summary.tsv`, this is indistinguishable from a run where no Kokkos kernel ran at all. Existing parts-banner fixtures in `regtests/cmake/selftest.cmake:209-219` already cover the setup-side checks (`SRCE;XYP3;KTP3` all `K`, `GATH` on `F` and `OUTG` absent, `ALL` with `3 of 5` vs `0 of 1`, and missing banner) (v).

### 5. Counter format audit against `run_entry.cmake`

Every `COUNT` variable in `kokkos/src/fortran_iface/parts.d/*.txt` checked against `^ww_kokkos: W3[A-Z0-9]+ (spectra|points) computed: [0-9]+$` (`run_entry.cmake:261`) at `f783275` (v):

| `COUNT` flag (`parts.d/`) | Shim stderr format (`kokkos/src/fortran_iface/`) | Parsed into `kokkos_spectra`? |
|---|---|---|
| `WW_KOKKOS_SNL1_COUNT` | `W3SNL1 spectra computed: N` (`snl1_shim.cpp:109`) | Yes (`SNL1:N`) |
| `WW_KOKKOS_ST0_COUNT` | `W3SPR0 spectra computed: N` (`st0_shim.cpp:94`) | Yes (`SPR0:N`) |
| `WW_KOKKOS_ST1_COUNT` | `W3{SPR1,SIN1,SDS1} spectra computed: N` (`st1_shim.cpp:99-101`) | Yes |
| `WW_KOKKOS_ST2_COUNT` | `W3{SPR2,SIN2,SDS2} spectra computed: N` (`st2_shim.cpp:130-132`) | Yes |
| `WW_KOKKOS_ST3_COUNT` | `W3{SPR3,SIN3,SDS3} spectra computed: N` (`st3_shim.cpp:141-143`) | Yes |
| `WW_KOKKOS_ST4_COUNT` | `W3{SDS4,SIN4,SPR4} spectra computed: N` (`st4_shim.cpp:118-120`) | Yes |
| `WW_KOKKOS_ST6_COUNT` | `W3{SPR6,SIN6,SDS6} spectra computed: N` (`st6_shim.cpp:160-162`) | Yes |
| `WW_KOKKOS_SWL_COUNT` | `W3SWL6 spectra computed: N` (`swl_shim.cpp:118`) | Yes (`SWL6:N`) |
| `WW_KOKKOS_FLX_COUNT` | `W3FLX<n> points computed: N` when `N > 0` (`flx_shim.cpp:139`) | Yes when `N > 0`; absent at `0` |
| `WW_KOKKOS_SRCE_COUNT` | `W3SRCE spectra computed: N` (`srce_shim.cpp:182`); also `W3SRCE {IC4,IC1} points`, `batched calls/points` | Primary line yes (`SRCE:N`); secondary lines no |
| `WW_KOKKOS_PROP3_COUNT` | `W3XYPUG spectra computed: N` (`xypug_shim.cpp:461`); `W3XYP3 spectra: N`, `W3KTP3 point calls: N`, `W3XYPFSN2 sub-steps: N` (`prop3_shim.cpp:152-162`, `xypug_shim.cpp:462`) | `W3XYPUG` yes; `W3XYP3`, `W3KTP3`, `W3XYPFSN2` **no** (unreadable by parser) |
| `WW_KOKKOS_OUTG_COUNT` | `W3OUTG Kokkos calls: N`, `W3OUTG sea points: N` (`outg_shim.cpp:158-159, 389`) | **No** (unreadable by parser) |
| `WW_KOKKOS_CPRT_COUNT` | `W3CPRT Kokkos calls: N`, `W3CPRT sea points: N` (`cprt_shim.cpp:85-86`) | **No** (unreadable by parser) |
| `WW_KOKKOS_ULEV_COUNT` | `W3ULEV Kokkos calls: N`, `W3ULEV sea points: N` (`ulev_shim.cpp:59-60`) | **No** (unreadable by parser) |
| `WW_KOKKOS_WAVE_COUNT` | `W3{GATH,SCAT,UWND,UTRN,DZXY,MAP3,MAPT} calls: N`, `DISTAB calls: N` (`wave_support_shim.cpp:86`) | **No** (unreadable by parser) |
| `WW_KOKKOS_IC4_COUNT` | `W3SIC4 points: N` (`ic4_shim.cpp:22`) | **No** (unreadable by parser; lacks `computed`) |
| `WW_KOKKOS_VA_COUNT` | `Kokkos VA: resident on ...`, `VA host-to-device copies: N` (`resident_shim.cpp:586-601`) | **No** (unreadable by parser) |
| `WW_KOKKOS_PDLIB_COUNT` | Declared in `parts.d/pdlib.txt:7`; no printer in `pdlib_shim.cpp` at `f783275` | **Absent** (nothing printed) |
| `IOPE`, `UPDV` | No `COUNT` variable in `parts.d/pnt.txt` or `parts.d/updv.txt` | **Absent** (no exit counter) |

### 6. Inspecting a future entry's stored logs and establishing exercise

Given a matrix build directory `B` (such as `build/ww3-gpu-matrix-mpi`), entry number `N`, and test name `TEST`, inspect the summary row, parts banners, fallback summary, and all `ww_kokkos:` counters with one command:

```bash
B=build/ww3-gpu-matrix-mpi; N=1; TEST=ww3_tp1.1
cat "$B/rows/$N.tsv" && grep -Hn -E \
  'Kokkos parts \(K Kokkos, F Fortran\):|Kokkos .* enabled|calls left on the Fortran|^ww_kokkos:' \
  "$B/logs/$N.K.log" "$B/regtests/$TEST/work_K_$N"/ww3_*.out "$B/regtests/$TEST/work_K_$N"/log.* 2>/dev/null
```

Evidence required to establish that a target Kokkos path was exercised in a future validation run (runtime execution pending ⚠ until validation opens):

1. **Setup wiring**: every `W3INIT` log (`ww3_shel.out`, `ww3_multi.out`, or `log.*`, one per grid in `ww3_multi`) shows `<PART>=K` in `Kokkos parts (K Kokkos, F Fortran):` (do not rely on `kokkos_log=yes` alone under `WW3GPU_KOKKOS=all`), or the routine's `Kokkos ... enabled` line in named-routine mode.
2. **Positive runtime counter**: `logs/<N>.K.log` contains positive exit counter lines for the target routine from the ranks that own sea points. For parser-readable routines, this matches a non-zero entry in `kokkos_spectra`. For parser-unreadable counters (`XYP3`, `KTP3`, `OUTG`, `CPRT`, `ULEV`, `WAVE`, `IC4`, `VA`), read the shim-specific `ww_kokkos:` lines directly from `logs/<N>.K.log`. For counterless parts (`PDLIB`, `IOPE`, `UPDV`), `logs/<N>.K.log` alone cannot prove kernel invocation ⚠; rely on `<PART>=K` under `WW_KOKKOS_STRICT=1` plus `WW_KOKKOS_VA_COUNT=1` traffic until exit counters are added.
3. **No Fortran fallback**: under `WW3GPU_KOKKOS=all`, `logs/<N>.K.log` does not list `<PART>=<n>` with `n > 0` on `ww_kokkos: calls left on the Fortran (WW_KOKKOS_STRICT=1 stops instead):`.

## What it changes

Nothing in `regtests/` or `kokkos/` changed (report only, #295). Operators reviewing future MPI CPU and MPI CUDA validation rows (#286) now have a checklist and command to distinguish an unexercised path from a parser-unreadable counter without altering verdict gates.
