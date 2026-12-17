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
