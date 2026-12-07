# Serial OpenMP replay and CUDA resident batches

2026-12-06, Hoffmann (runs) and Codex (record), #350 and
[WFIP-0003](../WFIPs/WFIP-0003-kokkos-regtest-matrix.md).

## Serial OpenMP replay

(v) The owner ran the serial matrix on an Intel Core i9-14900. The saved
`summary.tsv` records ww3-gpu `a63f08e` with local changes, WW3 `30cd0999`,
the OpenMP backend and strict comparison.

```bash
WW3GPU_ROUTINES=SNL1,SDS4,SIN4,SPR4 WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix 2 serial
```

(v) CTest reported 108 passes, including 104 model entries and four driver
checks, in 4715.28 s wall time. Summing the `test_comp` column in
`build/ww3-gpu-matrix-serial-SNL1-SDS4-SIN4-SPR4/summary.tsv` gives zero
differences across 2317 file comparisons.

## Serial CUDA run

(v) The owner's transcript identifies an NVIDIA GeForce RTX 4090 and shows the
selection count and both setup fixtures passing. Entries 001 through 006 passed.
Entry 007 had started when the excerpt ended. The final CUDA verdict and exact
source revisions for this invocation are pending a matching summary ⚠.

```bash
WW3GPU_ROUTINES=SNL1,SDS4,SIN4,SPR4 WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix-cuda 1 serial
```

## Five serial CUDA resident batches

(v) The selection below covers all seven entries at WW3 `cd057c92` once.
The list command also shows the entry IDs for the current checkout.

```bash
WW3GPU_KOKKOS=resident WW3GPU_LAB_SWITCH=ON just ww3-gpu-matrix-list serial
```

| Batch | Entries | Case |
|---|---|---|
| 1 | 001, 002 | `ww3_tp2.6` ST4 and ST4_ASCII |
| 2 | 003, 007 | `ww3_tp2.15` default Adriatic case and `ww3_ts2` ST4_PR3_UQ |
| 3 | 005 | `ww3_tp2.15` with `input_const` |
| 4 | 006 | `ww3_tp2.15` with `input_rho` |
| 5 | 004 | `ww3_tp2.15` with the 5 km Adriatic grid |

Run one batch at a time from the repository root. Each command asks for GPU
supervision and uses one job and one OpenMP thread. The batches share
`build/ww3-gpu-matrix-cuda-serial-kokkos-resident-lab/`. Its summary collects
the saved rows across batches. Use each batch's CTest verdict for that batch's
result.

```bash
cuda_resident_batch() {
  WW3GPU_KOKKOS=resident WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
    just ww3-gpu-matrix-cuda 1 serial -R "^(selection:count$|(${1}):)"
}

cuda_resident_batch '001|002'  # Batch 1
cuda_resident_batch '003|007'  # Batch 2
cuda_resident_batch '005'      # Batch 3
cuda_resident_batch '006'      # Batch 4
cuda_resident_batch '004'      # Batch 5
```

CUDA resident execution is pending owner supervision ⚠.

## Resident results and full-selection command

(v) The owner ran the batch commands above on the RTX 4090. The CTest output
records passes for entries 001, 002, 003, 005, 006 and 007. The repeated
transcript for batch 2 counts once. Entry 004 has no passing verdict in the
supplied output ⚠.

The resident CUDA matrix now starts without an interactive prompt. Run the
whole serial selection in one invocation to reuse Kokkos setup across cases:

```bash
WW3GPU_KOKKOS=resident WW3GPU_LAB_SWITCH=ON WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix-cuda 1 serial
```

## Serial OpenMP routine counters

(v) In the serial OpenMP summary above, SDS4, SIN4 and SPR4 each recorded
positive execution counters in 44 entries. Every model row reported zero
differing files. Count the executed entries from the run directory as follows.

```bash
awk -F '\t' '$1 ~ /^[0-9]+$/ {
  for (i = 1; i <= split($11, counters, ","); i++) {
    split(counters[i], part, ":")
    if (part[1] ~ /^(SDS4|SIN4|SPR4)$/ && part[2] + 0 > 0) count[part[1]]++
  }
}
END { for (part in count) print part, count[part] }' \
  build/ww3-gpu-matrix-serial-SNL1-SDS4-SIN4-SPR4/summary.tsv
```

## Update, 7 December 2026

(v) The completed serial CUDA run used ww3-gpu `90001af` and WW3
`30cd0999` on the RTX 4090, with one OpenMP thread per run. The
`LastTest.log` records 108 CTest passes, including 104 model entries and
four driver checks. The `summary.tsv` records zero differences across
2317 files. This run enabled `SNL1,SDS4,SIN4,SPR4`. The resident preset
has its own results in the entry on [serial resident CUDA validation](2026-12-06-st4-cuda-resident-serial.md).

```bash
WW3GPU_ROUTINES=SNL1,SDS4,SIN4,SPR4 WW3GPU_OMP_THREADS=1 \
  just ww3-gpu-matrix-cuda 1 serial
```

```bash
build=build/ww3-gpu-matrix-cuda-serial-SNL1-SDS4-SIN4-SPR4
rg -c '^Test Passed\.' "$build/Testing/Temporary/LastTest.log"
awk -F '\t' '$1 ~ /^[0-9]+$/ {
  entries++
  split($7, counts, "/")
  if ($4 == "yes" && $5 == "yes" && $6 == "yes" &&
      counts[1] == 0 && counts[2] > 0) passes++
  files += counts[2]
}
END { print entries, passes, files }' "$build/summary.tsv"
```
