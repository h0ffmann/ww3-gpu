# MetOcean 7.14 with 32 OpenMP threads

(v) The [fork change](https://github.com/h0ffmann/WW3-metocean/commit/7b9081da834dd8804a24d8f671b16b24be475c71)
removes the first of two consecutive OpenMP loop directives in
`model/src/w3iogomd.F90:2373-2383` at
[the MPI pin](https://github.com/metocean/WW3/blob/92e2cf66af6e15ae80eb12562f2b05d4a2d75df5/model/src/w3iogomd.F90#L2373-L2383).
The remaining directive makes JSEA private in the swell initialization loop.
The physics statements, original submodule and default MPI benchmark stay unchanged.

## Reproduce

Use a Linux host with an Intel package sensor and 32 available logical CPUs.
The measured host was an Intel Core i9-14900. In a clean build directory,
compile the fork with the repository's OpenMP switch. The release build used
GNU Fortran 16.2 with `-O3 -fopenmp`.

```bash
nix develop ./picasso/labs/pratico#ww3
mkdir -p build/mos-omp
git clone --depth 1 --branch goal/openmp-swell-92e2cf66 https://github.com/h0ffmann/WW3-metocean.git build/mos-omp/src
test "$(git -C build/mos-omp/src rev-parse HEAD)" = 7b9081da834dd8804a24d8f671b16b24be475c71 || exit 1
cmake -S build/mos-omp/src -B build/mos-omp/build -DSWITCH="$PWD/switches/switch_lab_ompg" -DCMAKE_BUILD_TYPE=Release
cmake --build build/mos-omp/build -j 7 --target ww3_shel ww3_grid ww3_ounf
```

To run OpenMP alone, generate the cases from the repository examples.
This route needs no MPI executable or original binary outputs. It reports
`digest_match` against the published SHA-256 values.

```bash
bin=build/mos-omp/build/bin
python3 notebooks/profiling/write_native_case.py "$bin/ww3_grid" build/mos-omp/cases
python3 notebooks/profiling/metocean_openmp.py "$bin" \
  build/mos-omp/cases/quarter-degree-{24,168}h build/mos-omp/replay \
  --published-digests > build/mos-omp/replay.tsv
```

### Optional direct byte comparison

Set DAY and WEEK to the original quarter-degree benchmark roots. Each must
contain the indicated MetOcean MPI directory with the six input files and
the reference `out_grd.ww3`. Git stores the timings and digests. The binary
archives stay on the workstation. Choose a fresh output directory.

```bash
python3 notebooks/profiling/metocean_openmp.py build/mos-omp/build/bin \
  "$DAY/gpu/ww3-quarter-degree-24h" "$WEEK/gpu/ww3-quarter-degree-168h" \
  build/mos-omp/results > build/mos-omp/measured.tsv
```

The [runner](metocean_openmp.py) regenerates the model grid once per horizon.
It times only the full `ww3_shel` process, including startup and file output.
The synthetic 241 × 41 case uses 0.25° spacing and constant 10 m/s wind.
Each run requests 32 threads with dynamic teams and binding disabled, and
passive waiting. The script checks the OpenMP runtime settings and the peak
Linux thread count. Neither establishes continuous use of all cores.
The sampler checks the package sensor and process high-water memory about
every 400 ms. It stops the child at 90 °C or on an invalid reading.

## Read the evidence

(v) [OpenMP measurements](metocean-openmp.tsv) include SHA-256 digests and
the direct byte comparison for each forecast. Each horizon has one archived
MPI grid. The [24 h MPI timings](../executed/local-24h-32vcpu/summary.tsv)
and [7 d MPI timings](../executed/local-seven-day/summary.tsv) come from
earlier runs on the same workstation. They were not timed concurrently.
The comparison changes the switch and the source revision together.
It cannot isolate the effect of the parallel runtime alone.

The live reports show only the OpenMP fork for MetOcean. The GPU rental
projection still uses the original Kokkos CUDA samples.
The byte verdict covers the complete native grid file for this case only.
WW3 regtest pending ⚠.
