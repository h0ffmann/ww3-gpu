# Current interpretation of matrix execution evidence

2026-12-05, agent, #295 follow-up. The earlier [Kokkos path guide](2026-12-04-detect-kokkos-never-ran.md) records named-routine, explicit-part and `all` selection behavior, sample rank counters, unreadable counter formats, and a stored-log inspection command (v, read that report). This update covers the per-part summary field added in #334 (v, `git show 18f97e2:regtests/cmake/summary.cmake`).

## Current summary fields

The `summary.tsv` header is the source for field names (`regtests/cmake/summary.cmake`). It now includes `kokkos_spectra`, `kokkos_parts`, and `ww3_self`. Read the named fields rather than relying on the historical column positions in the earlier report (v, `sed -n '1,12p' regtests/cmake/summary.cmake`).

For an explicit part list or preset, `kokkos_parts` reports each requested part as `PART:built=...,selected=...,banner=...,count=...,positive=...`. In `all` mode it reports parts found in the parts banner. `built=yes` means the inventory reports the part as Kokkos or Fortran; `built=no` means a present inventory omits it; `built=unknown` means there is no parts banner. `selected` records the request, and `banner=yes` means the banner assigns that part to Kokkos. These fields show build inventory and selection, not a runtime call (v, `ww3gpu_part_execution` in `regtests/cmake/ww3gpu_common.cmake`; `cmake -P regtests/cmake/selftest.cmake`).

The part counter parser sums only lines matching `ww_kokkos: W3<PART> (spectra|points) computed: N`. It records `count=missing` when the Kokkos log is absent. If the log exists but has no matching line, it currently records `count=0,positive=no`; that is only a statement about this parser's recognized formats and does not prove that the part made no calls (v, `ww3gpu_part_execution` and `run_entry.cmake`; `cmake -P regtests/cmake/selftest.cmake`). Repeated matching lines are summed across ranks, as in the earlier guide's synthetic example (v, same CMake fixture command; `run_entry.cmake` scans every matching counter line).

## Counter formats that need a separate interpretation

The stored shim lines show these alternatives to the generic `spectra|points computed` format:

| Part or group | Available line format | How to read `kokkos_parts` today |
|---|---|---|
| `XYP3` | `W3XYP3 spectra: N`; `W3XYP3 batched calls: N` | A zero `count` is not evidence of no calls. Inspect the raw K log. |
| `KTP3` | `W3KTP3 point calls: N` | A zero `count` is not evidence of no calls. Inspect the raw K log. |
| `OUTG`, `CPRT`, `ULEV` | `W3<PART> Kokkos calls: N`; `sea points: N` | A zero `count` is not evidence of no calls. Inspect the raw K log. |
| `IC4` | `W3SIC4 points: N` | A zero `count` is not evidence of no calls. Inspect the raw K log. |
| `GATH`, `SCAT`, `UWND`, `UTRN`, `DZXY`, `MAP3`, `MAPT` | `W3<PART> calls: N` | The call counter is available but is not parsed into the point/spectrum count. |
| `DISTAB` | `DISTAB calls: N`; table rebuild diagnostics | The call counter is available but is not parsed into the point/spectrum count. |
| `PDLIB` | No per-part exit counter | `banner=yes` shows setup selection only; this row has no parsed call evidence. |
| `IOPE`, `UPDV` | No `COUNT` variable in `parts.d` | Use the dedicated VA transfer counters where applicable; the part banner alone does not prove a call. |
| `ST4_TABLES`, `FLX_TABLES` | Table rebuild diagnostics | These messages do not provide a per-part point or spectrum count. |

The list and line formats above were checked against `parts.d/*.txt` and the shim printers (v, `cat kokkos/src/fortran_iface/parts.d/*.txt` and `rg -n 'ww_kokkos: W3|ww_kokkos: DISTAB' kokkos/src/fortran_iface/*shim.cpp kokkos/src/fortran_iface/wave_support_shim.cpp). The earlier report has the routine-by-routine table for formats read by the old `kokkos_spectra` parser.

## Inspecting a stored entry

Use the binary directory recorded by the CTest command; `run_entry.cmake` stores the K log under `logs/` and the staged run under `regtests/<test>/work_K_<entry>` (v, `sed -n '68,72p' regtests/cmake/run_entry.cmake`). For example:

```bash
B=build/ww3-gpu-matrix-mpi; N=001; TEST=ww3_tp2.15
cat "$B/rows/$N.tsv"
rg -n -H 'Kokkos parts \(K Kokkos, F Fortran\):|ww_kokkos:|calls left on the Fortran' \
  "$B/logs/$N.K.log" "$B/regtests/$TEST/work_K_$N"/log.* \
  "$B/regtests/$TEST/work_K_$N"/ww3_*.out 2>/dev/null
```

Require a Kokkos banner for setup evidence and a positive counter in a format the parser understands, or a positive part-specific counter in the raw log. When the part has no call counter, mark execution unproven and leave it for the owner validation step. A missing log is missing evidence; an unrecognized format is not a zero-call verdict (v, `run_entry.cmake` and the shim format audit above). The matrix's strict parity verdict is unchanged.
