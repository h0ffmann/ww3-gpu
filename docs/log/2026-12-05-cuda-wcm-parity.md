# CUDA W3SDS4 air entrainment diagnostic parity

Date, author, issue: 2026-12-05, Codex, #350.

## Question

Can the saved strict CUDA mismatch in `ww3_ts1` be addressed at the diagnostic that produces the differing bits?

## What was done

- Froze the repair branch at main `ae2782c`, with WW3 gitlink `cd057c92` (v, `git ls-remote origin refs/heads/main` and `git ls-tree ae2782c WW3`).
- Reviewed the RTX 4090 matrix artifacts at baseline `476c83e` in `build/ww3-gpu-matrix-cuda-serial-kokkos-all-lab`. In `regtests/ww3_ts1`, `cmp` finds the two Fortran runs (`work_F_8` and `work_G_8`) identical on `out_grd.ww3` and `ww3.196806.nc`. `cmp -l` of `work_F_8` and `work_K_8` finds 148 changed bytes in each file. Decoding the classic NetCDF record offsets places them all in `wcm`. All 37 single-precision records are `0xffc00000` in Fortran and `0x7fffffff` in CUDA (v, saved artifacts). The point, restart and spectral outputs match in `logs/8.test_comp.FK.log`.
- Traced `wcm` to `COEF5` and the ordered `WHITECAP(4)` fold in [W3SDS4](https://github.com/h0ffmann/WW3/blob/cd057c92/model/src/w3src4md.F90#L2581). [W3IOGO](https://github.com/h0ffmann/WW3/blob/cd057c92/model/src/w3iogomd.F90#L3442) writes that component to the grid file (v, source at the pin).

## Result

The candidate maps the observed CUDA canonical NaN to the pinned x86 Fortran encoding at the end of the W3SDS4 diagnostic fold. The new code compares and replaces one exact bit pattern on device builds. Finite values, other NaN encodings, the order of the fold and the host path are preserved (v, source review). This is a candidate for the saved `wcm` failure. The first operation that yielded a NaN and the candidate's runtime result remain unverified ⚠.

## What it changes

Replay the strict matrix case and the earlier finite `hs` case on this branch. Keep the two signatures separate. An entry passes when `test.comp` finds every deterministic compared output byte-identical and the intended Kokkos path has execution evidence. Keep any further verified repairs in separate commits on this branch.

```bash
WW3GPU_KOKKOS=all WW3GPU_SWITCH_WORDS='ST4;NL1' WW3GPU_LAB_SWITCH=ON \
  just ww3-gpu-matrix-cuda 1 serial -R '^008:ww3_ts1:ST4$|^record:summary$'

WW3GPU_RUNS=/tmp/ww3-350-full-srce WW3GPU_SWITCH=switch_lab_ompg \
  bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --kokkos SRCE --repeat 1
```

Both commands require the owner's terminal confirmation in this checkout. After the targeted replays, extend validation across the CUDA matrix entries that exercise the selected parts. The broad CUDA parity verdict remains pending ⚠.
