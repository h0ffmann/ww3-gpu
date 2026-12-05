# Forcing and propagation writes to the resident VA: no missing call-site sync

Date: 2026-12-05. Issue #332 (MPI-36). Repository commit `dd45f2e`; WW3 fork pin
`cd057c92bee0775f176203b4edec5b35be400f58` (v, checked with `git rev-parse HEAD`,
`git ls-tree HEAD WW3`, and `git -C WW3 rev-parse HEAD`).

## Question

Do the forcing and structured propagation writes in `W3UINI`, `W3UICE`, `W3ULEV` or `W3XYP3`
miss a sync of `VA` before a later device reader, and can a small caller change remove a
demonstrated redundant whole-array sync without changing which parts default to Fortran?

## What was done

Static source and shim inspection at the pins above (v). Reproduce the source trace with:

```bash
nl -ba WW3/model/src/w3wavemd.F90 | sed -n '1295,1306p;1370,1400p;1481,1494p;2076,2110p;2197,2205p;2453,2465p;1611,1613p'
nl -ba WW3/model/src/w3initmd.F90 | sed -n '1166,1172p'
nl -ba WW3/model/src/w3updtmd.F90 | sed -n '1189,1265p;1955,2028p;2389,2548p'
nl -ba WW3/model/src/w3kokkos_updvmd.F90 | sed -n '104,130p'
nl -ba WW3/model/src/w3kokkos_ulevmd.F90 | sed -n '49,63p;84,130p'
nl -ba kokkos/src/fortran_iface/resident_shim.cpp | sed -n '230,260p;400,460p;479,520p;535,565p'
nl -ba kokkos/src/fortran_iface/prop3_shim.cpp | sed -n '420,450p;1080,1110p;1180,1192p'
nl -ba kokkos/src/fortran_iface/presets.txt | sed -n '1,12p'
nl -ba kokkos/src/fortran_iface/part_flags.cpp | sed -n '90,107p'
```

The `W3ULEV` translation's stored arithmetic review is in
[`kokkos/port_report/W3ULEV_KOKKOS.md`](../../kokkos/port_report/W3ULEV_KOKKOS.md). No arithmetic,
sync call, runtime flag default, or WW3 source was changed here.

The current-pin CPU MPI build-only check passed (v, exit 0; no WW3 model execution):

```bash
nix develop path:/home/hoffmann/Documents/ChatGPT/ww3-gpu/picasso/labs/pratico#ww3 --command env \
  WW3GPU_IN_SHELL=1 WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=2 \
  bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only --kokkos resident
```

The runner self-test passed (v, exit 0):
`nix develop path:/home/hoffmann/Documents/ChatGPT/ww3-gpu/picasso/labs/pratico#ww3 --command bash scripts/ww3-gpu.sh --self-test`.
The changed Markdown passed the repository Vale script (v, 0 errors, warnings and suggestions):
`nix shell nixpkgs#vale -c bash scripts/vale.sh docs/log/2026-12-05-mpi36-resident-va-write-audit.md docs/log/README.md`.
`git diff --check` passed (v, working tree checked before commit).

## Result

- **`W3UINI`** (v, `w3wavemd.F90:1301-1305`, `:1611`; `w3initmd.F90:1170`): the caller syncs
  before `W3UINI` only when `FLIWND .AND. LOCAL`. The cold-start flag is cleared in the first
  time-loop iteration. The routine initializes the spectrum on the host; this is not a recurring
  forcing write after `VA` has become device-owned.
- **`W3UICE`** (v, `w3wavemd.F90:1386-1396`; `w3updtmd.F90:1955-2028`): when UPDV is selected,
  the existing wrapper runs the Fortran update and zeroes only the corresponding owned columns on
  the device with
  `WW_VA_DEVICE_ZERO_COLS` (`w3kokkos_updvmd.F90:104-128`). The fallback first makes host `VA`
  current. Preserve this column path; it does not need a new sync.
- **`W3ULEV`** (v, `w3wavemd.F90:1481-1494`; `w3updtmd.F90:2391-2548`): the existing caller
  selects `W3KOKKOS_ULEV` when `KOKKOS_ULEV` is true. Otherwise it syncs `VA` to the host before
  `W3ULEV(VA,VA)`, which reads and writes the same spectrum while it updates depth and dispersion
  fields. The following resident kernel calls acquire `device_va`, which copies the host-newer
  spectrum to the device before reading it. This path is synchronized; no stale-device read was
  found. The available no-host-copy path is the existing `WW_KOKKOS_ULEV=1` branch. ULEV remains
  opt-in and outside the `resident` preset because changing that preset would change supported
  part selection; ULEV setup also refuses several switches (`w3kokkos_ulevmd.F90:54-62`).
- **Structured `W3XYP3`** (v, `w3wavemd.F90:2076-2087`, `:2100-2109`, `:2197-2205`): when
  `KOKKOS_XYP3` is selected, the caller skips the host-write sync and the original MPI requests,
  then calls the resident Kokkos implementation. Its exchange path packs and unpacks through the
  resident device view. The Fortran fallback keeps the host sync and MPI path. No missed sync was
  found in either branch.

The full-array sync around the Fortran `W3ULEV` fallback can cause full-array transfers once `VA`
is device-owned (v, the host sync is at `w3wavemd.F90:1489`, and the shim checks ownership at
`resident_shim.cpp:240-258`), but the trace does not show a missing sync that a small caller hunk
could safely fix. Selecting the existing ULEV kernel removes that fallback. Deriving a
partial-column sync for the Fortran routine would need to reproduce its depth and wavenumber
selection before the routine runs. No such selector is present in the caller or shim (v, source
trace above), and adding one would expand the change beyond a static call-site repair. No WW3
caller or shim patch is justified by this audit (v, inference from the inspected call and shim
paths above).

## What it changes

No code change. Keep the UPDV column zeroing and the existing Fortran fallback syncs. Keep ULEV
opt-in until its selection is validated; do not claim that this audit establishes runtime parity,
byte equality, or transfer counts. The prior broader trace is
[`2026-12-04-mpi-audit-spectrum-writes.md`](2026-12-04-mpi-audit-spectrum-writes.md) (#279); this
entry rechecks the relevant callers at the current WW3 pin.
