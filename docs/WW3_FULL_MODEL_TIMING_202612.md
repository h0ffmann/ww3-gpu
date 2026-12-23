# WAVEWATCH III 7.14 full-model timing

## Heavy global comparison for 1.0.1

Native global 0.25°, 562,519 sea points, full 50 × 36 spectrum, one simulated
hour and three trials per runtime. MetOcean 7.14 used 32 OpenMP threads.
Optimized Hybrid used one RTX 4090, 8,192 / 1,024 MiB caps and XYP3 row partitioning.
**All six native wave-height outputs matched byte for byte.**

| Runtime | Total wall median | Compute median, cooling excluded |
|---|---:|---:|
| MetOcean 7.14 · 32 threads | 1850.325 s | 1845.114 s |
| Kokkos Hybrid · RTX 4090 | 98.772 s | 98.772 s |

**Compute-only speedup is 18.68×**. Compute time is process wall time minus
recorded cooling pauses. CPU peak samples were 95, 94 and 94 °C. The controller
paused at 90 °C, resumed after cooling to 75 °C and stopped at 98 °C.
Startup and output remain included. This result covers significant wave height
on one forcing cycle. Full WW3 regression validation remains pending.

![Heavy compute comparison](../docs/media/global-heavy.png)
![Total wall time](../docs/media/global-heavy-times.png)
![Compute time excluding cooling](../docs/media/global-heavy-compute.png)

[Raw measurements](../notebooks/profiling/global-heavy.tsv) · [Release backlog](../docs/RELEASE_1_0_1_BACKLOG.md)


## CPU batch comparison

(v) 23 December 2026, Intel Core i9-14900, Linux, 32 OpenMP threads,
Release builds, MetOcean 7.14 `7b9081da`, Kokkos fork `cd057c92`, solver `d59effa`.
The [nine observations](../notebooks/profiling/cpu-batches.tsv) used identical
GFS winds, a 120 × 80 grid with 9,204 sea points and hourly significant wave
height output over 12 hours. The native files matched byte for byte. The
reference is MetOcean 7.14 OpenMP on 32 threads throughout this comparison.

| Runtime | Propagation / source cap (MiB) | Median wall (s) | MetOcean / median |
|---|---:|---:|---:|
| MetOcean 7.14 OpenMP | — | 19.280 | 1.00× |
| Kokkos OpenMP | 1,024 / 1,024 | 8.167 | 2.36× |
| Kokkos OpenMP | 8,192 / 1,024 | 8.189 | 2.35× |

The two Kokkos settings each launched XYP3 24 times, KTP3 48 times and SRCE
25 times. The larger cap did not reduce the number of batches on this grid.
CUDA team sizing remained unset. Peak sampled CPU package temperature was
77 °C. The harness rotates run order and checks temperature
before every trial. Wall time includes startup, output and any cooling pauses
at 80 °C, reported per run. A separate global CUDA replay shared the host.
Regtest pending ⚠.

![CPU trials](media/cpu-batches.png)

Use the 12-hour GFS staging instructions below and the paired `mos` and `omp` directories
for all variants. Run from the repository root in the pinned development shell
on a 32-thread Linux host with Intel package telemetry.

```bash
export WW3GPU_SWITCH=switch_lab_ompg
# Build the MetOcean OpenMP reference and compatible Kokkos writer below.
uclampset -M 350 python3 notebooks/profiling/cpu_batches.py build/gfs-12 build/cpu-batches
```

## MetOcean 7.14 physics on the three accelerated runtimes

(v) With the same GFS wind bytes, Kokkos OpenMP, Kokkos Hybrid and 100% GPU
matched MetOcean for every unrounded wave height in the 12 h and 168 h
forecasts. The output is significant wave height only. The comparison covers
the initial grid and every hourly grid. It does not cover all WW3 variables
or restarts. WW3 regtest pending ⚠.

[Download the outputs and logs](data/metocean714-gfs.tar.xz) or
[inspect the three times and hashes per runtime](../notebooks/profiling/metocean714.tsv).
The solver source is ww3-gpu `445bb840` (untagged). OpenMP and Hybrid use
WW3 `cd057c92` (untagged). The reference is MetOcean `7.14.mos-92e2cf6`
at `92e2cf66` with the OpenMP directive fix at `7b9081da` (untagged).
The Intel Core i9-14900 host used 32 OpenMP threads. CUDA ran on one RTX 4090.

The solver uses MetOcean's initial friction velocity and applies its minimum
before each ST4 cutoff calculation. See `model/src/w3srcemd.F90:1071,1178,1891`
at `7b9081da`. Set `WW_KOKKOS_METOCEAN_714=1` to select this behavior.
The default remains available for the NOAA regression comparisons below.

(v) All three solvers write the same 25-slot grid during the forecast.
The [OpenMP and Hybrid output shim](../kokkos/metocean/hs_output.F90)
at `b21ee710` writes the model's own time, output flags, mask and significant
wave heights. It fills unused flag slots with false. The GNU linker selects
this writer only for the dedicated single-grid SHRD OMPG benchmark executable.
It rejects other output fields. It does not alter the WW3 submodules.
The standalone executable selects the same layout with `--metocean-output`.

The replay compares each solver's closed `out_grd.ww3` with MetOcean
before it starts the MetOcean NetCDF writer. The reader uses the same
grid through a symbolic link. No converter rewrites the native file.
The times include the native write and exclude preprocessing and NetCDF.
The standalone median still uses the original three direct-write runs.

Use the [physics change in PR #503](https://github.com/h0ffmann/ww3-gpu/pull/503)
together with this PR. Stage the cases as described below, including
the ordinary Kokkos builds, their installed libraries and the standalone
CUDA executable. Run these commands in the pinned CUDA shell with the
OpenMP and CUDA packages installed. Use fresh output directories.

```bash
for backend in openmp cuda; do
  opts=()
  if [ "$backend" = cuda ]; then opts+=(-DCMAKE_CXX_COMPILER=nvcc_wrapper); fi
  cmake -S WW3-kokkos -B "build/metocean-$backend" \
    -DCMAKE_PROJECT_WW3_INCLUDE="$PWD/kokkos/metocean/grid.cmake" \
    -DSWITCH="$PWD/build/ww3-gpu-$backend/switch" \
    -DCMAKE_BUILD_TYPE=Release -DWW_KOKKOS=ON \
    -DCMAKE_PREFIX_PATH="$PWD/kokkos/build/$backend-release/install" "${opts[@]}"
  cmake --build "build/metocean-$backend" -j 7 --target ww3_shel ww3_ounf
done
export CUDA_VISIBLE_DEVICES=0
python3 notebooks/profiling/metocean_forecast.py build/gfs-12
python3 notebooks/profiling/metocean_forecast.py build/gfs-week
```

### Native grid interchange

(v) Each of the three readers opened the MetOcean grid and all nine
accelerated grids at each horizon. All 60 reads preserved every reference
variable bit for bit with automatic scaling and masking disabled. For a
given reader, switching solvers produced identical NetCDF files. The
Kokkos readers add a `crs` variable and record the KOKKOS switch. Use the
MetOcean reader for an identical NetCDF file across builds.

Keep each reader's own `mod_def.ww3` and `ww3_ounf.nml`. Exchange only
`out_grd.ww3`. The [reader shim](../kokkos/metocean/hs_input.F90) accepts
a single grid with significant wave height alone. Run after the forecasts.

```bash
for case_dir in build/gfs-12 build/gfs-week; do
  uv run --with netcdf4 python notebooks/profiling/metocean_forecast.py "$case_dir" --cross-read
done
```

For an offline check, run the following commands from the repository root.

```bash
result=$(mktemp -d)
tar -xJf docs/data/metocean714-gfs.tar.xz -C "$result"
(cd "$result" && sha256sum -c SHA256SUMS)
for h in 12 168; do
  for run in "$result/$h"/{omp,hybrid,cuda}/{1,2,3}; do
    for file in out_grd.ww3 ww3.field.nc; do
      cmp "$run/$file" "$result/$h/mos/$file" || exit 1
    done
  done
done
```

## NOAA develop comparison

(v) The upstream submodule `WW3/` tracks NOAA-EMC/WW3 `develop` at
`c0eacbc48ec9076bd5353be0520eacc580712446` (no exact tag). The
`WW3-kokkos/` submodule retains `cd057c92` because the upstream tree
does not provide the Kokkos interface. The regression control
`--ww3-noaa` still uses the fork's base `03adda91`. The independent
develop runs below use the upstream tree directly. With identical winds,
14 of 119,652 heights differed over 12 h and 278,405 of 1,555,476 over
seven days. The two native output files differed at both horizons.
The wind files matched at both horizons.

[NOAA inputs and outputs](data/noaa-develop-gfs.tar.xz) ·
[Per-horizon hashes](../notebooks/profiling/noaa-develop.tsv) ·
[MetOcean reference files](data/metocean714-gfs.tar.xz)

In the pinned WW3 shell, run the following commands from the repository
root. Use an empty build directory when switching source trees.

```bash
git submodule sync -- WW3
git submodule update --init WW3 WW3-kokkos
cmake -S WW3 -B build/develop -DSWITCH="$PWD/switches/switch_lab_ompg" -DCMAKE_BUILD_TYPE=Release
cmake --build build/develop -j 7 --target ww3_grid ww3_prnc ww3_shel ww3_ounf
bin="$PWD/build/develop/bin"
case_dir=$(mktemp -d)
tar -xJf docs/data/noaa-develop-gfs.tar.xz -C "$case_dir"
tar -xJf docs/data/metocean714-gfs.tar.xz -C "$case_dir"
export OMP_NUM_THREADS=32 OMP_DYNAMIC=FALSE OMP_WAIT_POLICY=PASSIVE OMP_PROC_BIND=false
for h in 12 168; do
  (
    set -e
    cd "$case_dir/$h"
    mkdir fresh
    cp *.nml *.inp wind.nc fresh/
    cd fresh
    for tool in ww3_grid ww3_prnc ww3_shel ww3_ounf; do
      "$bin/$tool" > "$tool.log"
    done
    cmp wind.ww3 ../mos/wind.ww3
    cmp out_grd.ww3 ../out_grd.ww3
    cmp ww3.field.nc ../ww3.field.nc
  ) || exit 1
done
PYTHONPATH=notebooks/profiling python3 - "$case_dir" <<'PY'
from pathlib import Path
import sys
from gfs_parity import heights
for h in (12, 168):
    root = Path(sys.argv[1]) / str(h)
    a, b = (heights(root / key, h) for key in ("fresh", "mos"))
    print(h, "h", sum(a[i:i+4] != b[i:i+4] for i in range(0, len(a), 4)), "different heights")
PY
```

## NOAA main versus MetOcean 7.14

(v) On 21 December 2026, two fresh 32-thread OpenMP runs used the same
15 January 2025 00 UTC GFS winds. The first difference was at 03 UTC,
sea point 3358 (one-based). NOAA wrote `0x3fa5b23b` and MetOcean wrote
`0x3fa5b23c`. At 12 UTC, 405 heights differed. Across all 13 hourly grids,
1,679 of 119,652 heights differed. Both native output files differed.
The wind files matched byte for byte.

| Source | Commit | Exact Git tag |
|---|---|---|
| NOAA-EMC/WW3 `main` | `7823bd245ed98df295ac8b6c437903e131101666` | None |
| MetOcean 7.14 base | `92e2cf66af6e15ae80eb12562f2b05d4a2d75df5` | `7.14.mos-92e2cf6` |
| [MetOcean OpenMP build](../notebooks/profiling/metocean-openmp.md) | `7b9081da834dd8804a24d8f671b16b24be475c71` | None |
| NOAA base used in the earlier benchmark | `03adda91a1421898ac1ac4433f909e8519e13800` | None |

NOAA `main` requires OMPX with OMPG for shared memory. MetOcean uses OMPG.
Both used GNU Fortran 16.2. NOAA stores 20 slots per group
(`model/ftn/w3odatmd.ftn:311` at `7823bd24`) and MetOcean stores 25
(`model/src/w3odatmd.F90:324` at `7b9081da`). The comparison reads the
wave-height records directly. It does not assume a common header length.
The earlier count of 14 applies only to the NOAA base `03adda91`.

[Download both runs, build switches, inputs and checksums](data/gfs-main-12h.tar.xz).
From the repository root, run the following check.

```bash
case_dir=$(mktemp -d)
tar -xJf docs/data/gfs-main-12h.tar.xz -C "$case_dir"
(cd "$case_dir" && sha256sum -c SHA256SUMS)
PYTHONPATH=notebooks/profiling python3 - "$case_dir" <<'PY'
from pathlib import Path
import sys
from gfs_parity import heights
root = Path(sys.argv[1])
for name in ("wind.ww3", "out_grd.ww3", "ww3.field.nc"):
    a, b = [(root / key / name).read_bytes() for key in ("main", "mos")]
    print(name, "identical" if a == b else "different")
a, b = [heights(root / key, 12) for key in ("main", "mos")]
diff = [i for i in range(0, len(a), 4) if a[i:i+4] != b[i:i+4]]
print(len(diff), "of", len(a)//4, "differ,", sum(i >= 12*9204*4 for i in diff), "at 12 UTC")
if diff:
    i = diff[0]
    print(i//4//9204, i//4%9204+1, a[i:i+4].hex(), b[i:i+4].hex())
PY
```

## GFS output checks

(v) On 2026-12-21 the 12-hour GFS case used 32 OpenMP threads on an
i9-14900 and one RTX 4090 for the GPU paths. The reference is
[MetOcean 7.14 OpenMP](../notebooks/profiling/metocean-openmp.md) at
`7b9081da`. It repeated byte for byte. All five runtimes used the same
10 m GFS wind components from the NOAA cycle at 00 UTC on 15 January 2025,
every three hours. The grid spans 40° W to 10.25° W and 42° S to 22.25° S
at 0.25° spacing. Bathymetry and mask are idealized. This is a runtime
comparison, not a forecast skill assessment.

![GFS timing comparison](media/gfs-model-timing.png)

(v) The [raw timings](../notebooks/profiling/gfs-timing.tsv) include process
startup and grid output. Preprocessing and NetCDF export are separate.
Three standalone CUDA runs on one RTX 4090 took 1.68, 1.63 and 1.60 s for
12 h, 2.91, 2.95 and 3.03 s for 24 h, and 16.26, 15.99 and 16.15 s for
seven days. Each triplet reproduced its own files. Only the three isolated
24 h measurements enter the table. A concurrent Hybrid run shared the GPU
in an earlier series. CPU load varied during the experiment. Regtest pending ⚠.

![GFS parity comparison](media/full-output-parity.png)

(v) Both Kokkos paths matched their same-executable Fortran controls with
host-spectrum poisoning enabled. The Hybrid log records 97 poison operations
and 230,100 source spectra. The old diagnostic below predates this rebuild.
The [GFS verdicts](../notebooks/profiling/gfs-parity.tsv) distinguish the
controls from cross-build parity. NOAA, Kokkos OpenMP, Kokkos Hybrid and
standalone CUDA produced identical raw grids. The first difference from
MetOcean occurred at hour 6, sea point 4124. The raw significant wave height
was `0x32fb0cce` against `0x32fb0cae`. Fourteen of 119,652 values differ.
No tolerance applies.

(v) There are also file-format differences. The NOAA-based grid stores 20
slots per group and MetOcean stores 25 (`model/src/w3odatmd.F90` at
`cd057c92:331` and `7b9081da:324`). NetCDF records build switches
(`model/src/ww3_ounf.F90` at `7b9081da:3930`). A separate MetOcean export
extends the flag array with inactive slots and runs the same grid generator
and NetCDF writer on each candidate. It reads no reference outputs. The
differences survive this export. Reusing MetOcean's `ST4TABUHF2.bin` in
a separate NOAA grid build also left NOAA's raw file unchanged.

### First differing restart

(v) With the 12 h case staged and both OpenMP binaries built, run
`python3 notebooks/profiling/gfs_replay.py build/gfs502 --trace` once in a
case without existing trace directories. The script verifies that enabling
restart output preserves each original grid file. It compares the spectra
every 30 minutes on 15 January 2025. All spectra match through 05:30 UTC.
At 06:00 UTC, only sea point 4124 differs, in 324 of 576 bins starting at
bin 223. Friction velocity there is 0.000947982 m/s in NOAA and 0.001 m/s
in MetOcean (rounded for display).

(v) In `model/src/w3srcemd.F90`, MetOcean applies a minimum friction
velocity of 0.001 m/s before both ST4 cutoff calculations
(`7b9081da:1178,1891`). NOAA divides by the unclamped value
(`03adda91:1178,1934`). The [Kokkos source kernel](../kokkos/src/ww_kokkos/srce_kernel.hpp)
follows NOAA in both the scalar and team paths. The restart comparison
does not establish whether this difference explains every mismatch ⚠.

### Check the files without running WW3

Download [the 12 h archive](data/gfs-openmp-20250115.tar.xz). From the
repository root run the following commands. The comparator prints all
verdicts before returning a nonzero status on differences.

```bash
mkdir -p build/check-gfs
tar -xJf docs/data/gfs-openmp-20250115.tar.xz -C build/check-gfs
(cd build/check-gfs && sha256sum -c SHA256SUMS)
python3 notebooks/profiling/gfs_parity.py build/check-gfs
```

### Reproduce the GFS case

Build [MetOcean OpenMP](../notebooks/profiling/metocean-openmp.md), also
targeting `ww3_prnc`. Use the pinned CUDA environment, the standalone build
below, and `switch_lab_ompg` for NOAA and both Kokkos builds. Stage a fresh
directory for each horizon. The three accepted durations are 12, 24 and 168 h.

```bash
export CUDA_VISIBLE_DEVICES=0 WW3GPU_SWITCH=switch_lab_ompg
bash scripts/ww3-gpu.sh --ww3-noaa full --cpu --build-only
bash scripts/ww3-gpu.sh --ww3-gpu full --cpu --build-only
bash scripts/ww3-gpu.sh --ww3-gpu full --gpu --build-only
cmake --build build/mos-omp/build --target ww3_prnc
uv run --with eccodes==2.50.2 --with netCDF4==1.7.6 python notebooks/profiling/gfs_case.py build/gfs-12 12
python3 notebooks/profiling/gfs_replay.py build/gfs-12
python3 notebooks/profiling/gfs_parity.py build/gfs-12
```

### Direct MetOcean grid output from CUDA

(v) On the RTX 4090, the following checks passed for the 12 h and 168 h
replays. Set `case_dir` to the staged replay directory for each run.
The optional flag writes 25 slots per group directly. It leaves the
source terms and unrounded wave heights unchanged. The default output
still uses 20 slots. The comparisons below check the writer against
the same CUDA forecast. The separate comparison with MetOcean Fortran
still fails on wave heights.

```bash
case_dir="$PWD/build/gfs-12"
exe="$PWD/build/wfip-0009-pinned/ww3_cuda"
writer="$PWD/build/mos-omp/build/bin/ww3_ounf"
(
  set -e
  cd "$(mktemp -d)"
  "$exe" --forecast "$case_dir/noaa" --metocean-output
  cmp out_grd.ww3 "$case_dir/exports/cuda/out_grd.ww3"
  cp "$case_dir/mos/"{mod_def.ww3,ww3_ounf.nml} .
  OMP_NUM_THREADS=32 "$writer"
  cmp ww3.field.nc "$case_dir/exports/cuda/ww3.field.nc"
  mkdir default
  cd default
  "$exe" --forecast "$case_dir/noaa"
  cmp out_grd.ww3 "$case_dir/cuda/out_grd.ww3"
)
```

### Seven-day GFS check

(v) The [seven-day results](../notebooks/profiling/gfs-week-parity.tsv)
cover 169 hourly grids from 15 January 2025 at 00 UTC through 22 January at
00 UTC. All five runtimes read the same 57 wind records. The four NOAA-based
runtimes agree on the entire raw grid file. Each differs from MetOcean at
278,405 of 1,555,476 unrounded significant wave heights. The first mismatch
is the same as in the 12-hour case. The common export still differs.
The 12-hour control comparisons are separate.

![Seven-day GFS comparison](media/gfs-week-parity.png)

Download [the seven-day archive](data/gfs-week-20250115.tar.xz).
The comparison returns a nonzero status when it finds differences.

```bash
mkdir -p build/check-week
tar -xJf docs/data/gfs-week-20250115.tar.xz -C build/check-week
(cd build/check-week && sha256sum -c SHA256SUMS)
python3 notebooks/profiling/gfs_parity.py build/check-week 168
```

### Compact GFS benchmark budget

(v) The [three CUDA runs](../notebooks/profiling/metocean714.tsv) took
16.88, 16.77 and 16.67 s. The projection uses the 16.77 s median for the
120 × 80 GFS case with MetOcean physics. It checks the grid and NetCDF
hashes against the archived MetOcean reference before calculating the cost.

Four seven-day forecasts per day for 31 days use 124 × 16.77 = 2,079.48 s
of solver time. With one-second billing, round up each launch separately.
The total is 124 × 17 = 2,108 s. At the [Runpod Secure Cloud RTX 4090
example rate](https://www.runpod.io/articles/guides/private-ai-server)
of US$0.89/h, 2,108 × 0.89 / 3,600 gives **US$0.52 per month**. The
[benchmark conversion](../notebooks/src/ww3_benchmark_notebooks/forecast7.py)
of R$5.7691 per dollar gives **R$3.01** from the unrounded cost.
These are fixed scenario assumptions, not a live quote. Actual cloud bills
also depend on startup, idle time, preprocessing, export, storage and transfers ⚠.

```bash
PYTHONPATH=notebooks/profiling python3 -c 'from forecast_matrix import costs; costs()'
```

### Native global seven-day rental projection

The [completed replay](../notebooks/profiling/marola-rtx4090.tsv) used one
RTX 4090 on piabrota3, solver `d59effa`, WW3 fork `cd057c92`, 1440 × 721
points at 0.25°, 562,519 sea points, 50 frequencies × 36 directions and a
110 s propagation step. The GFS cycle was 2026-12-22 18 UTC. The model
integrated from +6 to +168 h, including 24 hours of spin-up. Wind input was
hourly through +120 h, then three-hourly. The 24 six-hourly frames from
+30 to +168 h passed the grid, valid-time and sea-point checks. A single
replay establishes runtime for this cycle. It does not establish forecast
accuracy or continuous service availability.

| Stage | Calls | Inclusive seconds | Kernel seconds |
|---|---:|---:|---:|
| Spatial propagation (XYP3) | 324 | 2,689.094 | 2,591.710 |
| Spectral propagation (KTP3) | 648 | 1,557.152 | 1,358.962 |
| Source integration (SRCE) | 325 | 1,371.557 | 1,263.352 |
| Output fields (OUTG) | 24 | 1.042 | 0.490 |
| Entire solver process | 1 | **5,664.971** | — |
| NetCDF conversion | 1 | 7.490 | — |
| Map export | 1 | 14.257 | — |

[Detailed timers](../notebooks/profiling/marola-stages.tsv) include transfers,
launches and kernels. Child timers overlap their parents. Use process wall
time for billing. Device utilization averaged 92.33% in one-second samples,
GPU temperature peaked at 64 °C and the solver peaked at 16,820 MiB.
A CPU reference shared the host for part of this run. The GPU workspaces
used caps of 8,192 and 1,024 MiB. Row partitioning retains the original
accumulation order. The five [one-hour trials](../CHANGELOG.md) have identical
output hashes. The MetOcean-compatible seven-day run is a separate experiment.

To replay a prepared global case, use a fresh directory containing
`mod_def.ww3`, `ST4TABUHF2.bin`, `wind.ww3`, `ww3_shel.nml` and
`ww3_ounf.nml`. Set `BIN` to the CUDA resident build's absolute bin directory.

```bash
export OMP_NUM_THREADS=8 WW_KOKKOS_ALL=0 WW_KOKKOS_PRESET=resident WW_KOKKOS_STRICT=1
export WW_KOKKOS_VA_RESIDENT=1 WW_KOKKOS_VA_COUNT=1 WW_KOKKOS_VA_POISON=1
export WW_KOKKOS_PROP3_COUNT=1 WW_KOKKOS_SRCE_COUNT=1 WW_KOKKOS_OUTG_COUNT=1
export WW_KOKKOS_PROP3_BATCH_MIB=8192 WW_KOKKOS_SRCE_BATCH_MIB=1024
export WW_KOKKOS_XYP3_TEAM=256 WW_KOKKOS_TIMERS=1 WW_KOKKOS_METOCEAN_714=1
/usr/bin/time -o solver.seconds -f %e "$BIN/ww3_shel" > solver.log 2>&1
/usr/bin/time -o convert.seconds -f %e "$BIN/ww3_ounf" > convert.log 2>&1
sha256sum out_grd.ww3
```

Solver plus export took 5,686.718 s. That leaves 15,913.282 s before the
next six-hour start. The GFS download, input generation, publishing and
MLflow logging were outside the replay. At four launches per day for 31 days,
124 × 5,665 billed seconds gives **195.13 GPU-hours**. At the fixed scenario
rates of US$0.89/h and R$5.7691/USD, solver rental is **US$173.66 (R$1,001.88)**.
This excludes setup, idle rental, export, transfer and storage. The previous
11.59 h estimate extrapolated one hour at 4,096 / 1,024 MiB before the XYP3 change.

![Projected monthly rental for the global full-spectrum run](media/rtx4090-monthly.png)

#### Spectrum reduction trade-offs

Keep the native 0.25° spatial grid fixed when comparing spectrum settings.

| Spectrum | Advantages | Drawbacks and evidence |
|---|---|---|
| Full production spectrum, 50 × 36 (1,800 bins) | Preserves the configured frequency and directional resolution for swell and mixed sea states. Supports a direct output-parity check when only GPU batching changes. | Highest solver and memory cost in this comparison. The 4,096 / 1,024 MiB caps gave a 2.95× speedup over default batches in the paired short run. |
| Reduced trial spectrum, 24 × 12 (288 bins) | Fewer spectral components per sea point reduce state size and work per step. This is useful for exploratory speed tests when spectral fidelity is secondary. | Coarser directions and frequency sampling can blur narrow peaks and alter wave height, period, direction, and swell partitioning. The earlier 15-day test also used different winds and batch settings, so it cannot isolate either the runtime gain or forecast error from reducing the spectrum. |

A reduced configuration would need a controlled runtime comparison and
verification against buoy observations by lead time and region before any
production change. The rental projection uses the full spectrum.

```bash
PYTHONPATH=notebooks/profiling python3 -c 'from forecast_matrix import marola_costs; marola_costs()'
```

## Earlier constant-wind case on one RTX 4090

(v) On 2026-12-21, `ww3_cuda` at `ebdc4ca` completed the 12-hour `full` forecast
in **2.00, 1.94 and 1.90 s**. The median was **1.94 s**. GNU time measured each
process from startup through the final raw grid write. The host read the inputs,
launched kernels and serialized the fields. The GPU computed the wind, dispersion,
propagation, source integration and significant wave height. The label **100% GPU**
refers to model computation. GPU utilization varies during the run. **Kokkos Hybrid**
uses the Fortran driver. The older timings below came from separate runs.
Regtest pending ⚠.

![12-hour solver times](media/full-model-timing.png)

(v) WW3 `test.comp` and `cmp` matched both files for all three runs against the
saved OpenMP Fortran reference (archive `7a993e3`, dirty, WW3 `5123f40d`).
The standalone translation follows WW3 `cd057c92`. The raw grid contains
13 hourly frames, including time zero. The separate `ww3_ounf` exports took
0.09, 0.08 and 0.08 s. The [file hashes](../notebooks/profiling/full-parity.tsv)
record each complete file and the packed significant wave height field separately.

(v) The saved NOAA grid matched, but the NetCDF file first differed at byte 29.
The 24-rank MetOcean MPI replay at `92e2cf66` first differed at byte 82
in the grid and byte 29 in NetCDF. Both NOAA and MetOcean matched the
stored wave height bits across all frames. The Kokkos Hybrid diagnostic
grid first differed at byte 269374 and its stored wave heights also differed. Its Fortran
counterpart matched. The separate archived Kokkos Hybrid run and its Fortran control both
matched the reference byte for byte. Its log confirms a resident CUDA spectrum.
The Hybrid and MetOcean comparisons use separate runs because the original
timing files were unavailable. The checks do not replace any timing samples.
The [timing table](../site/data/full-model-timing.tsv) preserves their original medians.

### Reproduce the standalone measurement

Use the pinned CUDA shell, the archived prepared case and the matching OpenMP
exporter. Set `WW3GPU_RUNS` to the archive root and `OUNF` to the absolute path
of the OpenMP `ww3_ounf`. Use a fresh results directory.

```bash
set -eu
export CUDA_VISIBLE_DEVICES=0
ref="$WW3GPU_RUNS/ww3-gpu-full-openmp/fortran"
results=build/wfip-0009-results
cmake -S kokkos/cuda -B build/wfip-0009-pinned -DCMAKE_CUDA_ARCHITECTURES=89
cmake --build build/wfip-0009-pinned --target ww3_cuda
exe="$PWD/build/wfip-0009-pinned/ww3_cuda"
nvidia-smi --query-gpu=name,driver_version,uuid --format=csv
sha256sum "$exe" "$ref/mod_def.ww3" "$ref/ww3_shel.nml"
mkdir "$results"
ln -s "$ref" "$results/fortran"
for i in 1 2 3; do
  mkdir "$results/$i"
  (
    cd "$results/$i"
    /usr/bin/time -f %e -o wall_s "$exe" --forecast "$ref"
    cp "$ref/mod_def.ww3" "$ref/ww3_ounf.nml" .
    OMP_NUM_THREADS=1 /usr/bin/time -f %e -o export_s "$OUNF" >export.log 2>&1
    cmp out_grd.ww3 "$ref/out_grd.ww3"
    cmp ww3.field.nc "$ref/ww3.field.nc"
    sha256sum out_grd.ww3 ww3.field.nc
  )
  bash WW3/regtests/bin/test.comp "$results" fortran "$i"
done
sort -n "$results"/[123]/wall_s | sed -n '2p'
mkdir "$results/profile"
(cd "$results/profile" && nsys profile --trace=cuda,osrt --sample=process-tree \
  -o forecast "$exe" --forecast "$ref" && nsys stats --report cuda_gpu_kern_sum forecast.nsys-rep)
uv run --locked --project notebooks python scripts/full_model_timing_plot.py
uv run --locked --project notebooks python notebooks/profiling/forecast_matrix.py
```

(v) CUDA 12.9.86, `sm_89`, `--fmad=false`, driver 595.112.07, GPU
`GPU-be942a3f-7925-7c81-0f3b-534b6591f770`. The separate [Nsight kernel summary](data/standalone-rtx4090-kernels.csv)
shows the device setup, 48 spectral launches, 48 spatial batches, 48 scatters,
25 source launches and 13 wave-height fields. Nsight captured CUDA and OS
runtime events. CPU stack sampling and context-switch tracing were unavailable ⚠.

| SHA-256 input or executable | Digest |
|---|---|
| ww3_cuda | `932b6ea12efff926dd520ee63c3000d0f9f0786a4ea219e78360be33d1fb08b1` |
| mod_def.ww3 | `f7c9c1ecf7c35fa8694207b2d8645f53fe3a86ebee0ef50971257033c50a649b` |
| ww3_shel.nml | `eb5f875fdd06154c7b0d20c24be6e200971b5e2689ca663a66c6e144087bbc10` |

## Earlier Fortran and Kokkos runs

(v) The `full` case measures `ww3_shel` wall time on an Intel Core i9-14900 and an NVIDIA
GeForce RTX 4090. The saved `ww3_grid.out` reports 9,204 wet points in the 120 × 80 grid.
Each reported time is the median of three runs. NOAA and MetOcean use
different Fortran source pins and parallel configurations. The ratios describe these builds
and this case on the shared workstation. A sweep of CPU configurations and a strict
regression-test matrix replay at the timing commit are pending ⚠.

Timing uses GNU Fortran 16.2.0, Kokkos 5.2.2, and CUDA 12.9 with the NVIDIA 595.112.07
driver (v, captured `perf.tsv`). NOAA and Kokkos OpenMP use the `switch_lab_ompg` build
on 32 OpenMP threads. The CUDA run uses the same switch and one GPU. The reported
MetOcean time comes from the series paired with CUDA.

The one-minute load averages at the start and end of the timed windows were 15.87 and
19.88 for the CUDA series, and 26.55 and 22.22 for the Kokkos OpenMP series (v, captured
`perf.tsv`). The standalone NOAA series ran afterward. These observations describe a
shared workstation.

## Output checks

(v) The report above compares all runtimes to the saved OpenMP Fortran files.
The script checks the grid and forecast namelists, depth and mask before
comparing output bytes. For `hs`, it reads every frame without scaling or
masking and compares the stored bits, shape, type and packing information.
A matching height field cannot override a file difference.

Set `HYBRID` to the saved `ww3-gpu-full-cuda` directory containing the
`fortran` and `kokkos` runs. Use the same inputs and results directory as
above. Run the MPI command inside the pinned WW3 shell. The comparison
prints all verdicts and exits with an error if any differ.

```bash
WW3GPU_RUNS="$results/replay" WW3GPU_SWITCH=switch_lab_mpi WW3GPU_MPI_RANKS=24 \
  bash scripts/ww3-gpu.sh --ww3 full --cpu
uv run --with netCDF4==1.7.6 --with numpy==2.5.5 python notebooks/profiling/full_parity.py \
  "$WW3GPU_RUNS" "$results" "$HYBRID" > /tmp/full-parity.tsv
```

### Original timing series

(v) For both Kokkos backends, all three copies of `out_grd.ww3` and `ww3.field.nc`
matched the corresponding same-executable Fortran run with `cmp`. The first comparison
against standalone NOAA matched the raw grid output and reported zero difference in
significant wave height with `nccmp-tol`. The three standalone NOAA runs also matched
each other byte for byte for both files. The MetOcean timing series used its own NetCDF
repeatability check.

```bash
for backend in openmp cuda; do
  build="$WW3GPU_RUNS/ww3-gpu-full-$backend"
  for run in kokkos kokkos-2 kokkos-3; do
    for file in out_grd.ww3 ww3.field.nc; do
      cmp "$build/fortran/$file" "$build/$run/$file"
    done
  done
done
for run in 2 3; do
  for file in out_grd.ww3 ww3.field.nc; do
    cmp "$WW3GPU_RUNS/noaa-1/ww3-noaa-full/$file" \
      "$WW3GPU_RUNS/noaa-$run/ww3-noaa-full/$file"
  done
done
```

## What runs on each device

[![Host Fortran driver, CPU OpenMP kernels, and CUDA kernels with a resident device spectrum](archify/ww3-full-case-cpu-gpu.png)](https://h0ffmann.github.io/ww3-gpu/figures/ww3-full-case-cpu-gpu/)

**How to read this figure.** The branches are separate builds. The Fortran driver runs on
the CPU in both. In the CUDA build, the device advances the spectrum through batched
source integration and propagation. The host still handles forcing and file output.
The CUDA path computes significant wave height on the device and transfers that field
back for output.

**Evidence (v).** The CUDA run counters recorded launches for source integration
(`W3SRCE`), spatial propagation (`W3XYP3`), and spectral propagation (`W3KTP3`), plus
device evaluation of significant wave height (`W3OUTG`). The enabled flags also
cover point output, ice updates and partitioning. Those paths depend on the case's
inputs and requested outputs.
[Resident part selection and data movement](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/scripts/ww3-gpu.sh#L144-L156)
· [Pinned WW3 source integration call](https://github.com/h0ffmann/WW3/blob/cd057c92bee0775f176203b4edec5b35be400f58/model/src/w3wavemd.F90#L2466).

## Where the 25× comes from

[![58.32 seconds for MetOcean Fortran MPI divided by 2.29 seconds for resident Kokkos CUDA](archify/ww3-full-case-25x.png)](https://h0ffmann.github.io/ww3-gpu/figures/ww3-full-case-25x/)

**How to read this figure.** Both builds run the same test case. Divide the MetOcean MPI
median by the CUDA median to get the measured **25.47×**. The pinned NOAA OpenMP build
has its own timing and ratio.

**Evidence (v).** The run batches work across the grid and reuses the device spectrum
between kernels. The measured ratio covers the full model run and both build
configurations. The individual effects of batching, data residency and CPU process
placement would each need a controlled comparison ⚠.
[Timing loop at the measured revision](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/scripts/ww3-gpu.sh#L1489-L1526)
· [Raw times](../site/data/full-model-timing.tsv).

## References

- (v) [ww3-gpu at `be2ead5`](https://github.com/h0ffmann/ww3-gpu/tree/be2ead53bbc0553fa6ac8d408bf3c269c210d1be)
  and its [WW3 fork at `cd057c92`](https://github.com/h0ffmann/WW3/tree/cd057c92bee0775f176203b4edec5b35be400f58)
  build both Kokkos backends with [`switch_lab_ompg`](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/switches/switch_lab_ompg).
- (v) [NOAA-EMC WW3 at `03adda91`](https://github.com/NOAA-EMC/WW3/blob/03adda91a1421898ac1ac4433f909e8519e13800/model/src/w3initmd.F90#L130)
  identifies itself as version 7.14. The [fork base record](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/kokkos/src/fortran_iface/WW3_BASE)
  pins this source for `--ww3-noaa`.
- (v) [MetOcean WW3 `7.14.mos-92e2cf6`, the project reference](https://github.com/metocean/WW3/tree/92e2cf66af6e15ae80eb12562f2b05d4a2d75df5)
  is timed with [`switch_lab_mpi`](https://github.com/h0ffmann/ww3-gpu/blob/be2ead53bbc0553fa6ac8d408bf3c269c210d1be/switches/switch_lab_mpi).
- (v) The [strict serial CUDA replay](https://github.com/h0ffmann/ww3-gpu/blob/642547e/docs/log/2026-12-05-strict-cuda-serial-replay.md)
  records byte comparisons at an earlier revision. The timing run has its own output checks below.

## Reproduce

From ww3-gpu at `be2ead5`, with the pinned submodules checked out:

```bash
export WW3GPU_RUNS=/tmp/ww3-public-speedup-be2ead5
export WW3GPU_SWITCH=switch_lab_ompg WW3GPU_GPU_CONFIRMED=1
export WW3GPU_PERF_REF_SWITCH=switch_lab_mpi WW3GPU_PERF_REF_MPI_RANKS=24
for backend in gpu cpu; do
  bash scripts/ww3-gpu.sh --ww3-gpu full --"$backend" \
    --kokkos SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT --repeat 3
done
for run in 1 2 3; do
  WW3GPU_RUNS="$WW3GPU_RUNS/noaa-$run" bash scripts/ww3-gpu.sh --ww3-noaa full --cpu
done
```

The Kokkos runs write `perf.tsv` in their backend's case directory. These capture the raw
times, MetOcean reference and process settings. The NOAA runs each write
`ww3-noaa-full/ww3_shel.wall` in their own run directory.

Regenerate the chart from the [timing data](../site/data/full-model-timing.tsv) with Python
and Matplotlib from the repository root.

```bash
python3 scripts/full_model_timing_plot.py
```
