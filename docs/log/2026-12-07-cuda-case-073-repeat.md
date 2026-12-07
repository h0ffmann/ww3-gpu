# Case 073 CUDA comparison before the partition-direction fix

7 December 2026. Codex. [UFS replay report](https://github.com/h0ffmann/ww3-gpu/pull/446).

## Question

Does a second Fortran run reproduce the gridded output differences seen on
the earlier CUDA build of `ww3_ufs1.1`?

## What was done

The MPI resident CUDA replay used ww3-gpu `473dd0b` and WW3 `cd057c92`
on an Intel Core i9-14900 with a GeForce RTX 4090. The case ran with one MPI
rank and one OpenMP thread. The strict driver repeated the Fortran run
after the initial comparison found differences (v, case 073 driver row
and the `73.F.log`, `73.K.log`, and `73.G.log` files).

To select the same entry on those revisions:

```bash
WW3GPU_PROFILE=mpi-resident WW3GPU_MPI_RANKS=1 WW3GPU_CUDA_DEVICES=0 \
  WW3GPU_OMP_THREADS=1 just ww3-gpu-matrix-cuda 1 mpi -R '^073:'
```

## Result

(v) The strict replay failed with two differing files out of 30.
The repeat Fortran run matched all 30. Both differing files were gridded
outputs, `out_grd.glo_1deg` and `ww3_ounf_glo_1deg/ww3.202104.nc`.
The NetCDF diagnostic passed the four judged fields. It measured
a maximum absolute difference of `9.155e-05` degrees in each of the
unlisted partition-direction fields `pdir0`, `pdir1`, and `pdir2`.

```bash
build=build/ww3-gpu-matrix-cuda-mpi-resident
cat "$build/rows/73.tsv"
rg 'is different' "$build/logs/73.test_comp.FK.log"
rg 'is different|identical' "$build/logs/73.test_comp.FG.log"
rg 'pdir[012]|nccmp-tol: PASS' "$build/logs/73.nccmp.log"
```

## What it changes

(v) The [newer strict replay](2026-12-06-resident-cuda-validation.md#strict-ufs-replays-of-entries-073-and-076-7-december)
matched all 30 files after the [partition-direction fix](https://github.com/h0ffmann/ww3-gpu/pull/440).
The older replay's completed Fortran repeat confirms that the two files
differed only in the Fortran-to-CUDA comparison. The full-duration
comparisons for cases 079 through 082 are pending.
