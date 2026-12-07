# Isolated resident CUDA replays

7 December 2026, Codex. [PR #448](https://github.com/h0ffmann/ww3-gpu/pull/448) follows [PR #443](https://github.com/h0ffmann/ww3-gpu/pull/443).

## Question

Do the isolated replays of entries 013 and 038 still pass on the
newer revision, and does entry 032 reach strict comparison?

## What was done

(v) The isolated runs used ww3-gpu `511a2e0`, WW3 `cd057c92`,
and an RTX 4090 with one MPI rank and one OpenMP thread per entry.

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 2 mpi -R '^setup:' -FA '.*'
matrix=build/ww3-gpu-matrix-cuda-mpi-resident
ctest --test-dir "$matrix" -j 1 -FA '.*' -R '^013:' --output-on-failure
ctest --test-dir "$matrix" -j 2 -FA '.*' -R '^03[28]:' --output-on-failure
cut -f1-10 "$matrix"/rows/{13,32,38}.tsv
rg 'integration stalled|Cell ' "$matrix"/logs/32.{F,K}.log
```

## Result

(v) Entry 013 matched all 25 files and entry 038 matched all 44
files in strict `test.comp`. Both passed `nccmp-tol`. The shared
GPU trace peaked at 38 °C in each batch.

(v) Both paths of entry 032 stopped during SCRIP integration at
cell 1625 with `num_subseg exceeded limit`. Neither path finished,
so the entry has no bitwise comparison.

## What it changes

The passes reproduce the earlier isolated results on the newer
revision. The shared SCRIP failure remains unresolved ⚠.
