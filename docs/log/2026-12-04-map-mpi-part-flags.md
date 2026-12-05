# Map explicit MPI part flags across the runner and regtest matrix

2026-12-04, agent for M. Hoffmann, issue #298 (`goal/298-map-mpi-part-flags`, baseline `f783275`,
`WW3@30cd0999`).

## Question

For `resident`, `all`, `PDLIB`, `IC4`, and `ULEV`, what environment variables do the runner
(`scripts/ww3-gpu.sh`) and the regtest matrix (`regtests/cmake/ww3gpu_common.cmake`,
`regtests/cmake/run_entry.cmake`, `regtests/CMakeLists.txt`) pass to the Fortran (`F`) and Kokkos
(`K`) runs, including `WW_KOKKOS_STRICT` and `WW_KOKKOS_VA_POISON`, how does
`kokkos/src/fortran_iface/part_flags.cpp` resolve them against `kOptInOnly`, and where do the
runner and matrix drift? Case selection belongs to #281; this entry covers environment and flag
resolution only.

## What was done

Static audit at `f783275` (`git rev-parse --short HEAD`) with `WW3@30cd0999`
(`git ls-tree origin/main WW3`, `git -C WW3 rev-parse --short HEAD`) across:

- `kokkos/src/fortran_iface/part_flags.cpp` (`kOptInOnly` at lines 90-94, `ww_kokkos_flag` at
  lines 97-108, `ww_kokkos_strict` at lines 115-121)
- `kokkos/src/fortran_iface/presets.txt` (`PRESET resident` at line 9) and
  `kokkos/src/fortran_iface/parts.d/*.txt` (`pdlib.txt`, `ic4.txt`, `ulev.txt`, `resident.txt`)
- `kokkos/src/fortran_iface/resident_shim.cpp` (`WW_KOKKOS_VA_POISON` at line 103)
- `scripts/ww3-gpu.sh` (`parts.d` load at lines 190-211, `kokkos_env` at lines 311-320,
  `va_poison` at line 322, `kokkos_preset` at lines 347-361, CLI check at lines 362-372,
  `--self-test` at lines 425-447, `run_model` at lines 1046-1102)
- `regtests/cmake/ww3gpu_common.cmake` (`ww3gpu_parts_d` at lines 65-89, `ww3gpu_preset_parts` at
  lines 99-111, `ww3gpu_kokkos_preset` at lines 117-144, `ww3gpu_kokkos_env` at lines 158-195),
  `regtests/CMakeLists.txt` (lines 110-134), `regtests/cmake/run_entry.cmake` (lines 27-29, 52-56,
  146-161), and `regtests/cmake/selftest.cmake` (lines 167-208, 293-297)

Tooling self-tests executed on the host in worktree `goal/298-map-mpi-part-flags`:

```bash
bash scripts/ww3-gpu.sh --self-test
nix develop ./picasso/labs/pratico#ww3 --command cmake -P regtests/cmake/selftest.cmake
nix shell nixpkgs#vale --command bash scripts/vale.sh docs/log/2026-12-04-map-mpi-part-flags.md docs/log/README.md
```

No WW3 binary was built or executed, no regtest matrix entries were run, and no GPU was used
(postponed to the validation phase per ADR-0016 ⚠). Defaults and verdicts were left unchanged.

## Result

### 1. Tooling self-test output

- `bash scripts/ww3-gpu.sh --self-test` (v, exit 0):
  ```text
  ww3-gpu self-test: ok
  ```
  Internally verifies (`scripts/ww3-gpu.sh:425-447`): `kokkos_env` for `all`, `none`, `GATH,SNL1`,
  `0 all`, `gpu`, and `resident`; `va_poison` when `WW_KOKKOS_VA_POISON` is unset (`1`) and `0`
  (`0`); exact text of the `run_model` lines that set `WW_KOKKOS_VA_POISON` for `k=1` and unset
  `WW_KOKKOS_STRICT` and `WW_KOKKOS_VA_POISON` for `k=0`. It does not test `PDLIB`, `IC4`, or
  `ULEV` by name (their `parts.d` files are parsed at lines 190-211), nor `WW_KOKKOS_STRICT` in
  `k=1`, nor `WW_KOKKOS_*_COUNT` in `k=0`.
- `nix develop ./picasso/labs/pratico#ww3 --command cmake -P regtests/cmake/selftest.cmake`
  (v, exit 0, same command as `just ww3-gpu-matrix-selftest`):
  ```text
  -- ww3gpu_matrix: WW3@30cd0999 matrix.base: 99 serial entries
  -- ww3gpu_matrix: WW3@30cd0999 matrix.base: 50 omp entries
  -- ww3gpu_matrix: WW3@30cd0999 matrix.base: 161 mpi entries
  -- ww3gpu_matrix: WW3@30cd0999 matrix.base: 310 all entries
  -- ww3gpu_matrix: WW3@30cd0999 matrix.base: 7 serial entries of the resident preset
  -- ww3gpu_matrix: WW3@30cd0999 matrix.base: 0 omp entries of the resident preset
  -- ww3gpu_matrix: WW3@30cd0999 matrix.base: 0 mpi entries of the resident preset
  -- ww3gpu_matrix: WW3@30cd0999 matrix.base: 7 all entries of the resident preset
  -- ww3gpu_matrix self-test: ok
  ```
  Internally verifies (`regtests/cmake/selftest.cmake:167-208,293-297`): `ww3gpu_parts_d`,
  `ww3gpu_kokkos_preset` (`resident`, `all`, `none`, part list, unknown part/preset), and
  `ww3gpu_kokkos_env` for `K` named part (`WW_KOKKOS_STRICT=1`, `WW_KOKKOS_VA_POISON=1` or `0`),
  `F` (`WW_KOKKOS_ALL=0`, strict/poison/preset/parts/counts unset), `K` `ALL` (`WW_KOKKOS_ALL=1`,
  `WW_KOKKOS_STRICT` unset, `WW_KOKKOS_VA_POISON=1`), and `G` `ALL`. `PDLIB`, `IC4`, and `ULEV` are
  not tested by name in `selftest.cmake`; their behavior follows from `parts.d/{pdlib,ic4,ulev}.txt`
  and `ww3gpu_kokkos_preset` / `ww3gpu_kokkos_env` (`ww3gpu_common.cmake:65-195`).

### 2. Flag resolution in `part_flags.cpp`

`ww_kokkos_flag(name)` (`kokkos/src/fortran_iface/part_flags.cpp:97-108`) resolves in strict
precedence order (v):

1. Explicit `WW_KOKKOS_<PART>` in the environment: `"1"` returns `1`, any other value returns `0`.
   This overrides `kOptInOnly`.
2. `WW_KOKKOS_PRESET` matching a line of `presets.txt` (`PRESET resident SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT`,
   `presets.txt:9`): returns `1` for listed parts. Both the runner (`scripts/ww3-gpu.sh:1056`) and
   the matrix (`ww3gpu_common.cmake:179`) unset `WW_KOKKOS_PRESET` in every run.
3. `kOptInOnly` (`part_flags.cpp:90-94`, 15 entries): `WW_KOKKOS_XYP1`, `WW_KOKKOS_KTP1`,
   `WW_KOKKOS_XYP2`, `WW_KOKKOS_KTP2`, `WW_KOKKOS_XYPUG`, `WW_KOKKOS_XYP3`, `WW_KOKKOS_KTP3`,
   `WW_KOKKOS_OUTG`, `WW_KOKKOS_IOPE`, `WW_KOKKOS_UPDV`, `WW_KOKKOS_CPRT`, `WW_KOKKOS_PDLIB`,
   `WW_KOKKOS_ST4_TABLES`, `WW_KOKKOS_IC4`, `WW_KOKKOS_ULEV`. Returns `0` even when
   `WW_KOKKOS_ALL=1`.
4. `WW_KOKKOS_ALL`: `"1"` returns `2`, otherwise `0`.

`ww_kokkos_strict()` (`part_flags.cpp:115-121`) returns `1` only when `WW_KOKKOS_STRICT=1`.
`WW_KOKKOS_VA_POISON` (`resident_shim.cpp:103`) is enabled only when `WW_KOKKOS_VA_POISON=1`.

### 3. Environment passed to F and K

In the table below, `RES7` stands for the seven flags of `PRESET resident`
(`SRCE`, `XYP3`, `KTP3`, `OUTG`, `IOPE`, `UPDV`, `CPRT`; `presets.txt:9`). In every row, both
tools unset `WW_KOKKOS_PRESET` and every `WW_KOKKOS_<PART>` from `parts.d` not turned on by `K`
(`scripts/ww3-gpu.sh:1053,1056`; `ww3gpu_common.cmake:179-186`). Both tools set every
`WW_KOKKOS_*_COUNT=1` in `K` (including `PDLIB`, `IC4`, `ULEV`, and `VA` counters;
`scripts/ww3-gpu.sh:1060`, `ww3gpu_common.cmake:187-193`). Verified from source and self-tests (v);
live `ww3_shel` execution of these MPI combinations is not run here ⚠.

| Spec | Side | Runner (`scripts/ww3-gpu.sh --kokkos <spec>`) | Matrix (`WW3GPU_KOKKOS=<spec>`) | `part_flags.cpp` resolution |
|---|---|---|---|---|
| `resident` | F | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` inherited | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` unset | All parts `0` (Fortran) |
| `resident` | K | `ALL=0`; `RES7=1`; `STRICT` inherited (default unset); `VA_POISON=${WW_KOKKOS_VA_POISON:-1}` | `ALL=0`; `RES7=1`; `STRICT=1`; `VA_POISON=1` (`0` if caller `=0`) | `RES7` -> `1` (overrides `kOptInOnly`); `PDLIB`/`IC4`/`ULEV` -> `0` |
| `all` | F | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` inherited | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` unset | All parts `0` (Fortran) |
| `all` | K | `ALL=1`; parts unset; `STRICT` inherited (default unset); `VA_POISON=${WW_KOKKOS_VA_POISON:-1}` | `ALL=1`; parts unset; `STRICT` unset; `VA_POISON=1` (`0` if caller `=0`) | Non-opt-in (e.g. `SRCE`, `SNL1`) -> `2`; all `kOptInOnly` (`XYP3..CPRT`, `PDLIB`, `IC4`, `ULEV`) -> `0` |
| `PDLIB` | F | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` inherited | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` unset | All parts `0` (Fortran) |
| `PDLIB` | K | `ALL=0`; `WW_KOKKOS_PDLIB=1`; `STRICT` inherited (default unset); `VA_POISON=${WW_KOKKOS_VA_POISON:-1}` | `ALL=0`; `WW_KOKKOS_PDLIB=1`; `STRICT=1`; `VA_POISON=1` (`0` if caller `=0`) | `PDLIB` -> `1` (overrides `kOptInOnly`); all others `0` |
| `IC4` | F | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` inherited | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` unset | All parts `0` (Fortran) |
| `IC4` | K | `ALL=0`; `WW_KOKKOS_IC4=1`; `STRICT` inherited (default unset); `VA_POISON=${WW_KOKKOS_VA_POISON:-1}` | `ALL=0`; `WW_KOKKOS_IC4=1`; `STRICT=1`; `VA_POISON=1` (`0` if caller `=0`) | `IC4` -> `1` (overrides `kOptInOnly`); all others `0` |
| `ULEV` | F | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` inherited | `ALL=0`; parts unset; `STRICT` unset; `VA_POISON` unset; `*_COUNT` unset | All parts `0` (Fortran) |
| `ULEV` | K | `ALL=0`; `WW_KOKKOS_ULEV=1`; `STRICT` inherited (default unset); `VA_POISON=${WW_KOKKOS_VA_POISON:-1}` | `ALL=0`; `WW_KOKKOS_ULEV=1`; `STRICT=1`; `VA_POISON=1` (`0` if caller `=0`) | `ULEV` -> `1` (overrides `kOptInOnly`); all others `0` |

Notes on `G` (the matrix's repeated Fortran run on `test.comp` mismatch, `run_entry.cmake:290`):
`ww3gpu_kokkos_env` treats `G` identically to `F` (`ww3gpu_common.cmake:160-194`).

### 4. Drift inventory

1. **`WW_KOKKOS_STRICT` in `K` (runner vs matrix, major drift).**
   - Matrix (`regtests/cmake/ww3gpu_common.cmake:165-169`): sets `WW_KOKKOS_STRICT=1` for any named
     preset or explicit part list (`resident`, `PDLIB`, `IC4`, `ULEV`), and explicitly unsets
     `WW_KOKKOS_STRICT` for `all`.
   - Runner (`scripts/ww3-gpu.sh:1057`): only unsets `WW_KOKKOS_STRICT` for `k=0` (`F`), and never
     sets or unsets it for `k=1` (`K`). As a result, `--kokkos resident`, `--kokkos PDLIB`,
     `--kokkos IC4`, and `--kokkos ULEV` run without strict fallback enforcement by default (silent
     Fortran fallbacks are only counted at exit, not stopped), while `--kokkos all` inherits a
     caller's `WW_KOKKOS_STRICT=1` if exported in the shell.
2. **`WW_KOKKOS_*_COUNT` in `F` (runner vs matrix).**
   - Matrix (`regtests/cmake/ww3gpu_common.cmake:187-193`): explicitly unsets every counter in
     `WW3GPU_ENV_COUNTS` for `F` and `G`.
   - Runner (`scripts/ww3-gpu.sh:1053-1060`): appends `count_flags` for `k=1` only, and does not
     add `-u WW_KOKKOS_*_COUNT` to `unset` for `k=0`, so `F` inherits any counter exported in the
     caller's shell.
3. **`WW_KOKKOS_VA_POISON` caller override normalization (runner vs matrix, minor).**
   - Runner (`scripts/ww3-gpu.sh:322,1067`): `va_poison()` emits `${WW_KOKKOS_VA_POISON:-1}`, so
     any non-empty caller value other than `"1"` (for example `"0"` or `"false"`) turns poison off
     in `resident_shim.cpp:103`.
   - Matrix (`regtests/cmake/run_entry.cmake:27-29`, `regtests/cmake/ww3gpu_common.cmake:170-175`):
     only an exact `"0"` produces `WW_KOKKOS_VA_POISON=0`; any other non-empty value becomes `1`.
     For unset and `"0"`, both tools agree (`1` and `0`).
4. **`gpu` preset in `kokkos_preset` vs `ww3gpu_kokkos_preset` (runner vs matrix).**
   - Runner (`scripts/ww3-gpu.sh:350`): hardcodes `gpu -> SRCE` outside `presets.txt`.
   - Matrix (`regtests/cmake/ww3gpu_common.cmake:124-131`): reads lowercase preset names only from
     `kokkos/src/fortran_iface/presets.txt`, so `WW3GPU_KOKKOS=gpu` fails configure with
     `ERROR:'gpu' is not a preset`.
5. **`kOptInOnly` entries absent from `parts.d` (C++ vs registry).**
   - `kokkos/src/fortran_iface/part_flags.cpp:90-94` lists 15 opt-in flags. Ten (`XYP3`, `KTP3`,
     `OUTG`, `IOPE`, `UPDV`, `CPRT`, `PDLIB`, `ST4_TABLES`, `IC4`, `ULEV`) are registered in
     `kokkos/src/fortran_iface/parts.d/*.txt` (v). Five (`XYP1`, `KTP1`, `XYP2`, `KTP2`, `XYPUG`)
     are not in `parts.d`, so neither the runner (`scripts/ww3-gpu.sh:1053`) nor the matrix
     (`regtests/CMakeLists.txt:110-114`, `ww3gpu_common.cmake:180-186`) unsets them in `F` if
     exported in the caller's shell, nor accepts them via `--kokkos` / `WW3GPU_KOKKOS`.

### 5. Vale check

- `nix shell nixpkgs#vale --command bash scripts/vale.sh docs/log/2026-12-04-map-mpi-part-flags.md docs/log/README.md`
  (v, exit 0): `0 errors, 0 warnings and 0 suggestions in 2 files`.

## What it changes

Nothing in code, defaults, or regtest verdicts: this is a report-only audit for #298. Follow-up
fixes (if desired before validation) can align `WW_KOKKOS_STRICT` and `WW_KOKKOS_*_COUNT` in
`scripts/ww3-gpu.sh:run_model` with `regtests/cmake/ww3gpu_common.cmake:ww3gpu_kokkos_env`, and
decide whether `gpu` belongs in `presets.txt`.
