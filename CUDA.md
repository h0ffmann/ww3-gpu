# Generated CUDA for WAVEWATCH III

Both source inputs generate CUDA for `SET_IOBPA_PDLIB`, the active-boundary flag loop
in [the Kokkos source](kokkos/src/ww_kokkos/pdlib_set_iobpa_pdlib.hpp).
Each iteration reads one global node ID and sets one local flag. The
[port report](kokkos/port_report/SET_IOBPA_PDLIB_KOKKOS.md) records the Fortran
source and its array conventions.

Both generated files are checked in for inspection.

- [CUDA generated from Kokkos](kokkos/cuda/generated/K_set_iobpa_pdlib.cu)
- [CUDA generated from Fortran](kokkos/cuda/generated/F_set_iobpa_pdlib.cu)

The build regenerates its own copy. When the input or generator changes,
refresh the checked-in files by replacing `build/generated-cuda-sources`
with `kokkos/cuda/generated` in the source-only commands below.

For the native 0.25° global Kokkos run, see [batch sizing](python/README.md#cpu-and-gpu-measurements-after-resizing)
and the [32-thread CPU control](docs/WW3_FULL_MODEL_TIMING_202612.md#cpu-batch-comparison).
The standalone CUDA solver below uses a separate execution path.

## Run the generated loop on a CPU with OpenMP

Each source shares its per-node calculation between a CPU loop and a CUDA
kernel. A C++ compiler selects the OpenMP loop. NVCC selects the CUDA launch
path. For a CPU-only build, use a C++17 compiler with OpenMP and Python 3.
The CPU build requires no GPU or CUDA toolkit.

```sh
cmake -S kokkos/cuda -B build/openmp-K -DWW3_GENERATED_OPENMP=ON
cmake --build build/openmp-K
cmake -S kokkos/cuda -B build/openmp-F -DWW3_GENERATED_OPENMP=ON \
  -DWW3_FORTRAN_SOURCE="$PWD/WW3/model/src/w3profsmd_pdlib.F90"
cmake --build build/openmp-F
```

The second build reads the initialized WW3 submodule. To compile a checked-in
file directly, use `g++ -x c++ -std=c++17 -fopenmp -c kokkos/cuda/generated/F_set_iobpa_pdlib.cu -o F.o`.
The language option tells GCC to read the CUDA extension as C++.

Declare the CPU entry point in your caller and pass host arrays with the
same dimensions and column stride described below.

```cpp
#include <cstdint>
extern "C" void ww3_openmp_set_iobpa_pdlib(
    int nseal, const int* iplg, const int* mapsta, std::int64_t leading_dimension,
    std::int8_t* iobpa_loc);
```

Link one CPU library to your caller. On a host allocated 32 logical CPUs,
request a fixed OpenMP team for this process.

```sh
g++ -std=c++17 -fopenmp caller.cpp build/openmp-K/libww3_generated_cuda.a -o build/caller
OMP_NUM_THREADS=32 OMP_DYNAMIC=FALSE ./build/caller
```

## Compile the checked-in CUDA files directly

`F_` identifies the Fortran input and `K_` the Kokkos input. From the repository
root in the CUDA shell, compile the two alternatives for the RTX 4090.

```sh
mkdir -p build/raw-cuda
nvcc -std=c++17 -arch=sm_89 --fmad=false -c kokkos/cuda/generated/F_set_iobpa_pdlib.cu -o build/raw-cuda/F.o
nvcc -std=c++17 -arch=sm_89 --fmad=false -c kokkos/cuda/generated/K_set_iobpa_pdlib.cu -o build/raw-cuda/K.o
```

Link one object per application. Both define the same C symbol. For example,
link a CUDA caller with `nvcc caller.cu build/raw-cuda/F.o -o build/raw-cuda/caller`.
Use `K.o` for the Kokkos-derived implementation. Declare the launcher in the caller.

```cpp
#include <cuda_runtime.h>
#include <cstdint>

extern "C" cudaError_t ww3_cuda_set_iobpa_pdlib(
    int nseal, const int* iplg, const int* mapsta, std::int64_t leading_dimension,
    std::int8_t* iobpa_loc, cudaStream_t stream);
```

Pass device pointers to at least `nseal` one-based node IDs and output bytes.
For column-major `mapsta`, supply the distance in elements between consecutive
columns. Check the returned CUDA status before consuming the output. The
launcher synchronizes its stream. Each file implements one boundary operation.
The forecast notebooks time the complete `ww3_shel` executable.

## Generate and compile

Use CMake, Python 3, the NVIDIA CUDA compiler (`nvcc`), and a host C++
compiler supported by that CUDA toolkit. Run these commands from the repository
root. Enter the pinned toolchain with
`nix develop ./picasso/labs/pratico#cuda` after initializing the submodule. Architecture `89` targets Ada, including
the RTX 4090. Set `CMAKE_CUDA_ARCHITECTURES` for the intended device.

```sh
cmake -S kokkos/cuda -B build/generated-cuda -DCMAKE_CUDA_ARCHITECTURES=89
cmake --build build/generated-cuda --parallel 2
```

The default build writes `build/generated-cuda/K_set_iobpa_pdlib.cu` and compiles it
into `libww3_generated_cuda.a`. It regenerates the source when the Kokkos
header or the generator changes. The generated library uses the CUDA Runtime
API and builds without a Kokkos installation.

To compile from the pinned WW3 Fortran source, initialize the WW3 submodule and
use a separate build directory. This produces `F_set_iobpa_pdlib.cu` and
a separate library with the same launcher symbol.

```sh
git submodule update --init WW3
cmake -S kokkos/cuda -B build/generated-cuda-fortran \
  -DWW3_FORTRAN_SOURCE="$PWD/WW3/model/src/w3profsmd_pdlib.F90" \
  -DCMAKE_CUDA_ARCHITECTURES=89
cmake --build build/generated-cuda-fortran --parallel 2
```

To generate source without compiling either variant, run the generator directly.

```sh
mkdir -p build/generated-cuda-sources
python3 scripts/generate_cuda.py --language kokkos \
  kokkos/src/ww_kokkos/pdlib_set_iobpa_pdlib.hpp \
  build/generated-cuda-sources/K_set_iobpa_pdlib.cu
python3 scripts/generate_cuda.py --language fortran \
  WW3/model/src/w3profsmd_pdlib.F90 \
  build/generated-cuda-sources/F_set_iobpa_pdlib.cu
```

## What the generator does

[The generator](scripts/generate_cuda.py) extracts the body of the named Kokkos
`RangePolicy` loop. For the Fortran input, it recognizes the original
`DO JSEA=1,NSEAL` loop and lowers its supported statements to CUDA C++. It
rejects changes to that Fortran loop that the translator does not recognize.
Both translations use the same CPU and CUDA launcher interfaces. Each translation maps each CUDA thread to one sea point, translates
the view accesses to device pointer indexing, and emits a host launcher.
The launcher takes device pointers, the first-dimension stride of `MAPSTA`
in elements, and a CUDA stream. It checks launch status and synchronizes the
supplied stream before returning. Arrays must satisfy the Kokkos routine's
documented preconditions.

The export covers this one loop. In a CUDA resident forecast, `ww3_shel`
still runs its driver on the CPU. Supported steps operate on the
[resident spectrum](kokkos/src/fortran_iface/PATCH.md), and the CPU still
handles host-side routines and file I/O. The
[device math checker](kokkos/tools/libm_bits/device_check.cu) is maintained
CUDA source. Its build generates lookup tables separately through
[`scripts/libm_bits.sh`](scripts/libm_bits.sh).

## Verification

(v) Both sources generate and compile into separate standalone CUDA libraries
for `sm_89` with the pinned CUDA 12.9 toolchain. This is a compile-only check.
⚠ Runtime parity and forecast performance have yet to be measured.

## Risk, effort, and gain

These are engineering estimates (⚠). No forecast speedup has been measured
for the generated code.

| Scope | Risk | Effort | Expected gain |
| --- | --- | --- | --- |
| Generate this boundary-flag loop | Low. The build is opt-in. Runtime risks include passing the wrong stride or device pointer. | Small. Maintain two input translations and one launch wrapper. | Inspectable CUDA source and a build without Kokkos. Forecast timing is unaffected because `ww3_shel` does not call it. |
| Integrate one profiled hotspot | Moderate to high. Layout, stream ordering, memory transfers, and floating-point behavior can affect correctness or elapsed time. | Moderate. Wire the WW3 interface and validate the same inputs and outputs before comparing timings. | Potential savings where profiling shows expensive launches, transfers, or kernel work. Kokkos already generates native GPU instructions. |
| Move the remaining solver work onto the GPU | High. Host and device state, distributed-memory communication, reductions, and device math all affect parity. | High. Inventory host work and port and validate each path. The CPU still needs to launch and coordinate the program and handle file I/O. | Greater device residency may reduce transfers. The gain depends on how much forecast time the remaining host work consumes. |

For a speed-focused change, profile the existing resident forecast first. A
measured hotspot gives the generated CUDA version a baseline for deciding
whether integration is worth the effort.

## RTX 4090 boundary timings

(v) On 17 December 2026, both generated sources reproduced the checked-in
files byte for byte at ww3-gpu `d48c0bc` and WW3 `cd057c92`. The
[measurement driver](notebooks/profiling/boundary.cu) uses the 9,881 mask
entries in file order with identity node IDs and stride one. Both forecast
archives have the same mask. No entry equals 2, so this measures only the
inactive path. It does not exercise a real PDLIB mesh. Regtest pending ⚠.

| Generated source | Synchronized host call (µs) | Device kernel (µs) |
|---|---:|---:|
| Fortran | 4.675 | 1.070 |
| Kokkos | 4.484 | 1.152 |

Each value is the median of three process means, each with three warmups
and 20 measured calls. The host clock includes stream synchronization.
Nsight Systems measures the kernel in separate runs. Allocation and copies
fall outside both intervals. Nsight Compute denied counter access
(`ERR_NVGPUCTRPERM`) for both basic and LaunchStats. Do not infer a speedup
from these short samples. [Raw measurements and checksums](notebooks/profiling/rtx4090.txt).

Set `DAY` and `WEEK` to the original quarter-degree run directories and
`TRACES` to the directory containing the six exported Nsight Systems
`wall-{24h,7d}-{1,2,3}` folders. Each holds `trace.sqlite` and
`out_grd.ww3`. These large local archives are needed for the historical
comparison. Run from the repository root in the CUDA shell with NVIDIA
Nsight Systems and Compute on PATH. Use a fresh output directory.

```bash
set -eu
root=$PWD
raw=$(mktemp -d)
day="$DAY/gpu/ww3-gpu-quarter-degree-24h-cuda/kokkos/mask.inp"
week="$WEEK/gpu/ww3-gpu-quarter-degree-168h-cuda/kokkos/mask.inp"
cmp "$day" "$week"
for x in F K; do
  nvcc -std=c++17 -arch=sm_89 --fmad=false notebooks/profiling/boundary.cu \
    "kokkos/cuda/generated/${x}_set_iobpa_pdlib.cu" -o "$raw/run$x"
  "$raw/run$x" "$day" "$raw/$x-24h.bin"
  "$raw/run$x" "$week" "$raw/$x-7d.bin"
done
(cd "$raw" && bash "$root/notebooks/profiling/profile-boundary.sh" "$day" F K)
python3 notebooks/profiling/report.py "$raw" "$TRACES" "$DAY" "$WEEK"
```

(v) The two generated outputs matched byte for byte on both masks. These
bytes are flags. Neither kernel writes a forecast. Across the archived
Kokkos CUDA traces, zero of 319 launches per 24-hour run and zero of 2,191
per seven-day run contained `IOBPA` in their name. The report separately
compares every saved CUDA grid and each profiled grid to the same-executable
Fortran grid. NOAA matched at both horizons. MetOcean differed in size at
both horizons. File inequality alone does not identify a physics difference.

## Native forecast replay

(v) On 17 December 2026 the complete structured `ww3_shel` case ran on an
Intel Core i9-14900 with 32 logical CPUs and an RTX 4090. The SHRD build had
32 host CPUs available. This does not imply 32 active OpenMP workers.
The [individual runs](notebooks/profiling/native-rtx4090.tsv) include the
whole process, from startup through grid output. Regtest pending ⚠.

| Horizon | Runs | Median | Previous Kokkos median | Peak RSS | Peak device use | CPU / GPU peak |
|---|---:|---:|---:|---:|---:|---:|
| 24 h | 3 | 5.660 s | [5.560 s](notebooks/executed/local-24h-32vcpu/summary.tsv) | 332936 KiB | 3999 MiB | 73 / 51 °C |
| 7 d | 10 | 26.355 s | [25.085 s](notebooks/executed/local-seven-day/summary.tsv) | 332648 KiB | 4933 MiB | 76 / 53 °C |

Both medians were higher than the archived times. These runs were separate
from the original comparison. GNU time measured wall time and peak process
resident memory. The sampler waited 350 ms between polls of the CPU package
and NVIDIA device. The device total includes other processes. Short peaks can
fall between samples. The replay stops at 90 °C CPU or 78 °C GPU.

### What ran

At WW3 `cd057c92bee0775f176203b4edec5b35be400f58`, see
`model/src/ww3_shel.F90:2012` and `model/src/w3wavemd.F90:1263,1895,2107,2324,2466,2763`.
Fortran drives the time loop and updates wind. The opt-in build calls
[spatial propagation, scatter and spectral propagation](kokkos/cuda/generated/K_prop3.cu),
[source terms](kokkos/cuda/generated/K_srce.cu) and
[output fields](kokkos/cuda/generated/K_outg.cu) directly on the CUDA stream.
These files adapt the existing Kokkos loops and share their device arithmetic.
Compile them through their C++ bridges. The boundary-loop generator does
not generate these bridges. Source terms use the Kokkos CUDA team layout and
allocate scratch per sea point, so larger grids can require more memory.

(v) Separate Nsight Systems runs recorded 315 of 319 launches at 24 h and
2187 of 2191 at 7 d in these five kernels. Counts do not measure GPU time.
The spectrum counter reported one upload and zero downloads in each run.
Across all arrays Nsight recorded 260370004 bytes to the device and 69385528
back at 24 h, then 1398575956 and 477421624 at 7 d. The spectrum stays resident.
The solver still depends on Fortran and Kokkos.

### Write the case and reproduce the comparison

Use the pinned CUDA shell on Linux with Nsight Systems, GNU time and the
CPU package sensor available. The measured build reused the archived WW3
objects and relinked the three changed bridges with contraction disabled.
The following commands describe a clean build ⚠.

```bash
nix develop ./picasso/labs/pratico#cuda
b="$PWD/kokkos/build/native-cuda"
cmake -S kokkos --preset cuda-release -B "$b" -DWW_NATIVE_CUDA_LAUNCHES=ON -DWW_KOKKOS_BUILD_TESTS=OFF
cmake --build "$b" --parallel 2
cmake --install "$b" --prefix "$b/install"
WW3GPU_KOKKOS_PREFIX="$b/install" WW3GPU_SWITCH=switch_lab_shrd bash scripts/ww3-gpu.sh --ww3-gpu smoke --gpu --kokkos resident --build-only
bin="$PWD/build/ww3-gpu-cuda/ww3/bin"
python3 notebooks/profiling/write_native_case.py "$bin/ww3_grid" build/native-cases
python3 notebooks/profiling/native_forecast.py "$bin/ww3_shel" \
  build/native-cases/quarter-degree-{24,168}h build/native-results > native.tsv
```

(v) The writer creates a 241 × 41 spherical grid at 0.25° with a masked
western column, 250 m depth and uniform 10 m/s wind at 270°. Both cases
start on 1 January 2020 at 00 UTC. The writer runs `ww3_grid` before the
forecast. All six regenerated solver inputs matched the archives byte for
byte. Each run keeps its own inputs, logs, telemetry and full `out_grd.ww3`.
Fresh cases check SHA-256 against the published rows.

For direct comparison set DAY and WEEK to the original benchmark directories
containing the gpu and, for DAY, cpu subdirectories. Use the same results
directory to audit without launching any solver.

```bash
python3 notebooks/profiling/native_forecast.py "$bin/ww3_shel" "$DAY" "$WEEK" build/native-results --read-only
```

(v) Every timed and profiled grid matched the archived Fortran path, NOAA
and Kokkos CUDA byte for byte. The 24 h grids also matched Kokkos OpenMP.
MetOcean files were longer at both horizons. File length alone cannot
identify which fields or metadata differ. This comparison covers the grid
file only. No standalone CUDA forecast or WW3 regtest result follows from it.
