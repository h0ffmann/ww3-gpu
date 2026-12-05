# CUDA W3SIN1 wind-direction parity

2026-12-05. Issues [#350](https://github.com/h0ffmann/ww3-gpu/issues/350) and
[#400](https://github.com/h0ffmann/ww3-gpu/issues/400).

## Question

Which CUDA part causes the byte differences in `ww3_ts3:ST1_PR1_OMP`, and which
operation in that part accounts for the failure?

## What was done

(v) The baseline was ww3-gpu `b57d77c`, WW3 `cd057c92), and picasso `5da5237`,
on an Intel Core i9-14900 and NVIDIA RTX 4090. CPU and CUDA each used the original
matrix switch, first with four OpenMP host threads and then with 32. Each backend
compared Kokkos with the Fortran path of the same executable. After the matched
runs, each of the ten parts with positive execution counters in the all-Kokkos
CUDA run was replayed alone at four host threads.

From a checkout with the pinned submodules, run this command from the repository
root. Use `st1_replay openmp all 4` and `st1_replay openmp all 32` for the CPU
controls. Use `st1_replay cuda all 4` and `st1_replay cuda all 32` for the matched
CUDA controls.

```bash
st1_replay() {
  local backend="$1" part="$2" threads="$3" shell=ww3 data dir
  if [ "$backend" = cuda ]; then shell=cuda; fi
  data=$(nix build --no-link --print-out-paths ./picasso/labs/pratico#ww3-regtest-data)
  dir="build/st1-${backend}-${threads}-${part}"
  nix develop "./picasso/labs/pratico#$shell" --command cmake -S regtests -B "$dir" \
    -DWW3GPU_BACKEND="$backend" -DWW3GPU_SELECTION=omp -DWW3GPU_PROFILE=generic \
    -DWW3GPU_OMP_THREADS="$threads" -DWW3GPU_OMP_NESTED=OFF \
    -DWW3GPU_LAB_SWITCH=OFF -DWW3GPU_STRICT=ON -DWW3GPU_DATA="$data" \
    -DWW3GPU_KOKKOS="$part"
  WW3GPU_GPU_CONFIRMED=1 OMP_PROC_BIND=false \
    nix develop "./picasso/labs/pratico#$shell" --command \
    ctest --test-dir "$dir" -j 1 --output-on-failure -R '^001:ww3_ts3:ST1_PR1_OMP$'
}

for part in FLX1 SPR1 SIN1 SDS1 SNL1 GATH SCAT UTRN DZXY DISTAB; do
  st1_replay cuda "$part" 4
done
```

(v) `objdump -dr` on the CMake Release object
`build_1/model/src/CMakeFiles/ww3_lib.dir/w3src1md.F90.o` shows one `sincosf`
call in `__w3src1md_MOD_w3sin1`, for the sine and cosine of `USDIR` in
[`w3src1md.F90:378`](https://github.com/h0ffmann/WW3/blob/cd057c92bee0775f176203b4edec5b35be400f58/model/src/w3src1md.F90#L378-L389).
The old Kokkos point routine used separate `Kokkos::cos` and `Kokkos::sin` calls.
The fix routes the pair through the existing `ww::dm::sincosf` helper, whose CUDA
implementation supplies the glibc-compatible result. The diagonal and spectrum
multiplications retain their order.

## Result

- (v) Both matched CPU baselines reported `test.comp=0/20`. Both all-Kokkos CUDA
  baselines reported `test.comp=3/20`, `nccmp-tol=FAIL`, and `ww3_self=0/20`.
  The three CUDA files matched byte for byte across the two host thread counts.
- (v) On the baseline, `SIN1` alone reproduced the three differing files
  byte for byte against the all-Kokkos CUDA run. Its counter recorded 221,837
  spectra. The greatest absolute significant-wave-height difference was
  0.0001234 m. Read the counters in `summary.tsv`, the tolerance in
  `logs/1.nccmp.log`, and use `cmp` on the `out_grd.ww3`, `out_pnt.ww3`, and
  `ww3.196806.nc` files in `regtests/ww3_ts3/work_K_1` for the two builds.
- (v) All nine other parts passed `test.comp=0/20` and had positive execution
  counters in their single-part runs.

- (v) With the helper in place, `st1_replay cuda SIN1 4` and
  `st1_replay openmp SIN1 4` each reported `test.comp=0/20` and
  `nccmp-tol=PASS` for significant wave height. The `SIN1` counter was positive
  in both replays.

## What it changes

The strict replay is scoped to one matrix entry. Other ST1 cases remain
outside the evidence for this fix ⚠.
