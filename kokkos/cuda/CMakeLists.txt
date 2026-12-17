cmake_minimum_required(VERSION 3.25)
set(CMAKE_CUDA_ARCHITECTURES 89 CACHE STRING "CUDA architectures for the generated kernel")
project(ww3_generated_cuda LANGUAGES CUDA)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(source "${CMAKE_CURRENT_SOURCE_DIR}/../src/ww_kokkos/pdlib_set_iobpa_pdlib.hpp")
set(generator "${CMAKE_CURRENT_SOURCE_DIR}/../../scripts/generate_cuda.py")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/set_iobpa_pdlib.cu")
add_custom_command(
  OUTPUT "${generated}"
  COMMAND Python3::Interpreter "${generator}" "${source}" "${generated}"
  DEPENDS "${source}" "${generator}"
  VERBATIM
)
add_library(ww3_generated_cuda STATIC "${generated}")
target_compile_options(ww3_generated_cuda PRIVATE --fmad=false)
set_target_properties(ww3_generated_cuda PROPERTIES CUDA_STANDARD 17 CUDA_STANDARD_REQUIRED ON)
