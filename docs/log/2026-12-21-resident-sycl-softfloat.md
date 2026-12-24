# Software binary64 in the resident SYCL forecast

2026-12-21, Codex. [WFIP-0010](../WFIPs/WFIP-0010-intel-sycl.md) and
[PR #510](https://github.com/h0ffmann/ww3-gpu/pull/510).

## Question

Can the full resident forecast execute on an Intel UHD Graphics 770
without Intel's FP64 emulation and reproduce the Fortran fields?

## What was done

Built the opt-in SoftFloat 3e path with DPC++ 7.2.1, Kokkos 5.2.2 and
Intel Compute Runtime 26.05.37020.3. Used the
[documented build and run commands](../../kokkos/README.md#software-fp64-experiment)
with `WW3GPU_RUNS` set to a fresh directory. The first runs omitted the
`WW_KOKKOS_SRCE_BATCH_MIB` override.
The runner used the same WW3 executable for both runs and enabled
the strict guard and resident spectrum poisoning in the Kokkos run.

```bash
compare="$PWD/WW3-kokkos/regtests/bin/test.comp"
case_dir="$WW3GPU_RUNS/ww3-gpu-full-sycl"
(cd "$WW3GPU_RUNS" && bash "$compare" ww3-gpu-full-sycl fortran kokkos)
cmp "$case_dir/fortran/out_grd.ww3" "$case_dir/kokkos/out_grd.ww3"
```

## Result

(v) The default 64-thread source team completed initialization on
the GPU with `fp64=no`. With Level Zero optimization disabled it wrote
the initial field and the fields at hours 1 and 2. The run stopped
writing fields and was ended. A separate binary linked with
`-fsycl-device-code-split=per_kernel` also stopped after hour 2. Both
runs first differed from their Fortran control at byte 115386 of
`out_grd.ww3`. Neither produced a complete forecast for comparison.

(v) A repeat with `WW_KOKKOS_SRCE_TEAM_SIZE=1` wrote through hour 1,
then stalled with the same first differing byte. A direct repeat of
`ww3_shel` with `SYCL_UR_TRACE=2` showed a source integration kernel
enqueue followed by a queue wait that did not return before the diagnostic
timeout.

(v) A diagnostic build routed the source step to the existing per-point
implementation with one work-item per team. With the same resident
preset and Fortran control, the GPU run stopped at the first source
kernel synchronization before it wrote a field. The diagnostic dispatch
is outside the PR.

(v) With `WW_KOKKOS_SRCE_BATCH_MIB=16`, the same executable completed
the full case on the UHD 770 and in Fortran. The resident run recorded
13 output times and 25 source calls across 750 launches. The spectrum
counters showed one upload, at binding, and zero full-spectrum reads
back to the host. The runner exited 1 after comparing the complete
model files. WW3 `test.comp` flagged `out_grd.ww3` and `ww3.field.nc`.
The first differing byte of the native grid remained 115386 and
`nccmp-tol` reported a maximum significant wave height difference of
4.768 × 10⁻⁷ m.

## What it changes

Software binary64 removes the native-FP64 requirement for the
experimental source step. Small source batches completed the forecast.
The strict byte comparison still fails.
