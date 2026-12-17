# Generated CUDA for WAVEWATCH III

The CUDA export starts with `SET_IOBPA_PDLIB`, the active-boundary flag loop
in [the Kokkos source](kokkos/src/ww_kokkos/pdlib_set_iobpa_pdlib.hpp).
Each iteration reads one global node ID and sets one local flag. The
[port report](kokkos/port_report/SET_IOBPA_PDLIB_KOKKOS.md) records the Fortran
source and its array conventions.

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

The build writes `build/generated-cuda/set_iobpa_pdlib.cu` and compiles it
into `libww3_generated_cuda.a`. It regenerates the source when the Kokkos
header or the generator changes. The generated library uses the CUDA Runtime
API and builds without a Kokkos installation.

To write only the generated source, use the same generator directly.

```sh
mkdir -p build/generated-cuda
python3 scripts/generate_cuda.py \
  kokkos/src/ww_kokkos/pdlib_set_iobpa_pdlib.hpp \
  build/generated-cuda/set_iobpa_pdlib.cu
```

## What the generator does

[The generator](scripts/generate_cuda.py) extracts the body of the named Kokkos
`RangePolicy` loop. It maps each CUDA thread to one sea point, translates
the view accesses to device pointer indexing, and emits a host launcher.
The launcher takes device pointers, the first-dimension stride of `MAPSTA`
in elements, and a CUDA stream. It checks launch status and synchronizes the
supplied stream before returning. Arrays must satisfy the Kokkos routine's
documented preconditions.

The export covers this one loop. The existing forecast build continues to
use its Kokkos backend. The
[device math checker](kokkos/tools/libm_bits/device_check.cu) is maintained
CUDA source. Its build generates lookup tables separately through
[`scripts/libm_bits.sh`](scripts/libm_bits.sh).

## Verification

(v) The commands above generate and compile the standalone CUDA target for
`sm_89`. Compiler verification needs no GPU execution.

⚠ Running the exported kernel inside WW3 and checking byte equality against
the same executable's Fortran path require WW3 integration and its regression
suite. Forecast performance has yet to be measured for the export.
