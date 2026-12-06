# CUDA resident MPI regtest progress

(v) On 6 December 2026, 29 of the 82 entries in the resident MPI
selection passed strict comparison on one NVIDIA GeForce RTX 4090.
These entries compared 719 files without differences. Their IDs are
001–012, 014–019, 022–031 and 033. Entry 012 processed 137000 spectra in
the CUDA source-term routine and compared 23 files.

(v) The run used ww3-gpu `5e179e8`, WW3 `cd057c92`, and one MPI
rank per case. The recorded batches used one and two concurrent
CTest workers. To replay the passing cases with two workers:

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 2 mpi \
  -R '^(selection:count$|(00[1-9]|01[0-24-9]|02[2-9]|03[013]):)'
```

(v) Count pass rows and compared files from the filtered replay:

```bash
awk -F '\t' '$4=="yes" && $5=="yes" && $7 ~ /^0\// && $8!="FAIL" {
  split($7, files, "/"); passed++; compared+=files[2]
} END {print passed, compared}' build/ww3-gpu-matrix-cuda-mpi-resident/summary.tsv
```

The full MPI matrix verdict is pending ⚠. This snapshot records
one-rank case results and preserves the existing port status.

## Four-worker SCRIP replays

(v) Entries 036, 037 and 039 (`mww3_test_03`, `PR3_UQ_MPI_SCRIP`)
passed strict comparison with zero differences across 35, 47 and 27 files,
respectively. All three rows reported `nccmp-tol=PASS` and `SRCE:0`.
Their results establish parity for these cases. The fused source-term
kernel processed zero spectra in all three.

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 4 mpi \
  -R '^(selection:count$|03[679]:)'
```

(v) Entries 040 and 041 (`mww3_test_04`, `PR3_UQ_MPI_SCRIP`) passed strict
comparison with zero differences across 25 files each. Replay them with the
command above using the filter `-R '^(selection:count$|04[01]:)'`.

(v) Entry 042 (`mww3_test_04`, `PR3_UQ_MPI_SCRIP`) passed strict
comparison with zero differences across 27 files. Replay it with the
command above using the filter `-R '^(selection:count$|042:)'`.

(v) Entries 043 and 044 (`mww3_test_04`, `PR3_UQ_MPI_SCRIP` and
`PR3_UQ_MPI_SCRIPNC`, respectively) passed strict comparison with zero
differences across 25 files each. Replay them with the command above
using the filter `-R '^(selection:count$|04[34]:)'`.

## Four-worker multigrid replays

(v) Entries 046 and 047 (`mww3_test_08`, default switch) passed strict
comparison with zero differences across 21 files each. The CUDA
`W3SRCE` path processed 36288 spectra per entry. Replay both cases with
the command above using the filter `-R '^(selection:count$|04[67]:)'`.

(v) Entry 045 (`mww3_test_08`, `ST4_PR3_UQ_MPI`) passed strict
comparison with zero differences across 21 files. The CUDA `W3SRCE`
path processed 116928 spectra. Replay it with the command above using
the filter `-R '^(selection:count$|045:)'`.

(v) Entry 048 (`ww3_tp2.5`, `PR3_UQ_MPI`) passed strict comparison
with zero differences across 30 files and `nccmp-tol=PASS`. Its CUDA
`W3SRCE` count was zero. Replay it with the command above using the
filter `-R '^(selection:count$|048:)'`.
