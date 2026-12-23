# Toolchain: reproducible gfortran, OpenMPI and NetCDF

Use the [picasso flake](https://github.com/h0ffmann/picasso/tree/main/labs/pratico) for reproducible builds.
The sparse `picasso` submodule pins one nixpkgs revision for the compilers and libraries.
On Debian or Ubuntu, `just prereqs` installs host packages instead.

## Inspect the pinned environment

Run these commands from the repository root. Choose the command for your task.

```bash
just ww3         # enter the toolchain-only shell  (== nix develop ./picasso/labs/pratico#ww3)
just ww3-run …   # run one command inside that shell, e.g. just ww3-run gfortran --version
just toolchain   # exact pinned versions
just toolchain-smoke  # Fortran 2008 + MPI + NetCDF-4 build-and-run in the Nix sandbox
```

Use `just st` to inspect the pin. Only use `just up` for an intentional update.
It moves the submodule to `origin/main` and stages the change.

## WW3 builds and validation

Wait for the owner to start validation before you run WW3 regtests.
Use `just smoke` to run WW3 as written and then WW3 with the Kokkos DIA.

Build and run WW3 itself in that shell. The source tree is `$WW3`, else `~/src/WW3`, the
plain upstream NOAA-EMC clone; pass `WW3-kokkos` as the last argument to use the fork submodule:

```bash
just get                 # clone upstream develop into ~/src/WW3 (WW3_DATA=1 to also fetch the FTP bundle)
just rt                  # the simple regtest: build with ww3_tp1.1's own switch, run it (~30 s on 32 cores)
just rt ww3_tp2.2 PR3_UQ # another test / switch_<sw> from its input/ dir;  ... PR3_UQ WW3-kokkos = on the fork
just build [switch]      # full rebuild with a switch file (default switches/switch_lab_shrd)
just regtest [test]      # rerun a test step by step against the current build (no rebuild)
```

`ww3_tp1.x` and `ww3_tp2.2` need no FTP data. Output lands in `<ww3>/regtests/<test>/work_lab/`;
for `ww3_tp1.1` the gridded `ww3.196806.nc` should show `hs` starting at 2.5 m on the equator row.

The C++/Kokkos tree and the benchmark tooling run in the same shell:

```bash
just kokkos-test serial-debug        # configure + build + ctest (sanitizers, deterministic reductions)
just kokkos-test openmp-release      # the same on the OpenMP backend, -O3
just kokkos-cuda-test                # cuda-release in the #cuda shell (RTX 4090)
just bench-case --size small -o bench/case_small   # a self-contained WW3 benchmark case
just bench                           # kernel proxies + real WW3 MPI scaling (bench/run_all.sh)
```

A CUDA build also compiles `gen_tables` with the host g++ and runs it against the toolchain's
`libmvec.so.1` (`WW_KOKKOS_LIBM`, on by default, #178): the device's copies of glibc's libm then
follow the glibc build and the CPU of the build host, so the run host must match it ⚠ (not
checked at run time; `kokkos/src/ww_kokkos/CMakeLists.txt`,
[WFIP-0006](WFIPs/WFIP-0006-device-libm-bits.md)).

[`VERSIONS.md`](../VERSIONS.md) collects every pinned version: these, the Docker image's and the
CMake files'. What `just toolchain` prints on the lab machine `(v)` (2026-10-15, picasso at `be76132`, PR #126,
`labs/pratico` with PT-Scotch, one METIS prefix and WW3's regtest data as packages):

```
$ just toolchain
ww3 toolchain: GNU Fortran (GCC) 16.2.0 | mpirun (Open MPI) 5.0.11 | netcdf-c 4.10.1 / netcdf-fortran 4.4.6-development
nixpkgs      6510408d147d8c5e6d76043e899e9251756f6a75
gfortran     GNU Fortran (GCC) 16.2.0
openmpi      mpirun (Open MPI) 5.0.11
netcdf-c     netCDF 4.10.1
netcdf-f     netCDF-Fortran 4.4.6-development
hdf5         h5dump: Version 1.14.6
metis        /nix/store/2sxmb2qk62pv3f73psif7cc1plwcldns-ww3-metis
parmetis     /nix/store/95c8ikisvwinc16qh2q9r26sbsvf2crm-parmetis-4.0.3-unstable-2023-03-26
pt-scotch    /nix/store/v6003b5s6nr5by0zhncxkg7h4n06gvyq-ptscotch-static-7.0.12
eccodes      2.48.0
cmake        cmake version 4.4.3
kokkos       5.2.2 gtest 1.18.0
gdb          GNU gdb (GDB) 17.2
valgrind     valgrind-3.27.1
python       Python 3.14.7 numpy 2.5.2 xarray 2026.7.0
```

The `picasso/` submodule is `h0ffmann/picasso` (renamed from `nix-config` on 2026-10-12). The
submodule directory was `nix-config/` until 2026-10-15 and is `picasso/` since; a clone made
before then moves it with the steps in `docs/REPO_GUIDE_202611.md`, "three runtimes". What the regtests need besides the compilers is built there, not
here: `ww3-regtest-data` (NOAA's `ww3_from_ftp` tarball, SHA-256 pinned), `ptscotch-static`
(`SCOTCH_PATH`) and `ww3-metis` (`METIS_PATH`), so this repository only runs them. A WW3 or
Kokkos build directory remembers the toolchain it was configured with and is rebuilt from
scratch when a pin bump changes it (`scripts/ww3-gpu.sh`, `regtests/cmake/run_entry.cmake`).

Nix prints `warning: Git tree '…/picasso' has uncommitted changes` because of the sparse
checkout. There are no real edits, and `git -C picasso status` is clean.

Use `WW3-metocean-7.14/` for `--ww3`. The `WW3/` submodule tracks upstream NOAA-EMC/WW3.
The fork lives in `WW3-kokkos/`. Run `just src-st` to compare the pins, fork and upstream.
Use `just src-sync` only for an intentional update. It can push the fork and change the pin.

For `--ww3-noaa`, `scripts/ww3_base.sh` exports the fork's base commit into `WW3-noaa/`.
Only change `kokkos/src/fortran_iface/WW3_BASE` when the fork base changes.
To select the fork for `build`, `regtest` or `rt`, pass `WW3-kokkos` as the last argument.
