# kokkos/src/fortran_iface/CMakeLists.txt
# The boundary between WAVEWATCH III and the Kokkos kernels: the C ABI
# (ww_kokkos_c.hpp + snl1_shim.cpp) here, and the Fortran module that binds it
# (w3kokkosmd.F90), which lives in WW3 itself: the h0ffmann/WW3 branch
# ww3-gpu/m37-resident-mpi-outputs, at the commit the WW3-kokkos/ submodule pins. This repository keeps
# no WW3 Fortran; this build compiles the module from WW3-kokkos/model/src.
#
# The C++ half goes into ww_kokkos itself, so it is always built; the benchmark
# (tests/bench_snl1.cpp) calls the same entry points WW3 does, with no Fortran
# compiler in the loop. Only the Fortran module needs WW_ENABLE_FORTRAN. The shim
# has no tests of its own (the owner, 2026-10-14): WW3's regtests, through
# scripts/ww3-gpu.sh --ww3-gpu --cpu, exercise it.
#
# SPDX-License-Identifier: MIT
# Every shim by glob, so a wiring unit (PATCH.md section 9) adds its <unit>_shim.cpp and
# <unit>_c.hpp and edits no list here.
file(GLOB ww_kokkos_shims CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*_shim.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/*_c.hpp")
target_sources(ww_kokkos PRIVATE
    ${ww_kokkos_shims}
    shim_state.hpp
    part_flags.cpp
    timers.hpp
    timers.cpp)

# presets.txt, the one list of WW_KOKKOS_PRESET's presets (scripts/ww3-gpu.sh and the regtest
# matrix read the same file), as the initializer part_flags.cpp includes.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/presets.txt")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/presets.txt" _ww_preset_lines)
set(_ww_presets "")
foreach(_l IN LISTS _ww_preset_lines)
  if(_l MATCHES "^[ \t]*(#|$)")
    continue()
  elseif(_l MATCHES "^PRESET ([a-z][a-z0-9_]*) ([A-Z][A-Z0-9_]*(,[A-Z][A-Z0-9_]*)*)$")
    string(APPEND _ww_presets "    {\"${CMAKE_MATCH_1}\", \"${CMAKE_MATCH_2}\"},\n")
  else()
    message(FATAL_ERROR "presets.txt: unknown line '${_l}'")
  endif()
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ww_kokkos_presets.inc"
    CONTENT "// Generated from presets.txt by fortran_iface/CMakeLists.txt; do not edit.\n${_ww_presets}"
    @ONLY)
target_include_directories(ww_kokkos PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

set(WW_W3KOKKOSMD "${CMAKE_CURRENT_SOURCE_DIR}/../../../WW3-kokkos/model/src/w3kokkosmd.F90"
    CACHE FILEPATH "WW3's w3kokkosmd.F90 (the WW3-kokkos/ submodule, branch ww3-gpu/m37-resident-mpi-outputs)")

if(WW_ENABLE_FORTRAN)
  # Loud, not skipped: a missing module means the WW3-kokkos/ pin and this C ABI can drift
  # apart unseen.
  if(NOT EXISTS "${WW_W3KOKKOSMD}")
    message(FATAL_ERROR "No ${WW_W3KOKKOSMD}: run `git submodule update --init WW3-kokkos` "
        "(the ww3-gpu/m37-resident-mpi-outputs branch of h0ffmann/WW3), or set WW_W3KOKKOSMD, "
        "or configure with -DWW_ENABLE_FORTRAN=OFF")
  endif()
  # A separate target, not sources of ww_kokkos: WW3 compiles the module in its own
  # build, and keeping it out of the C++ library is what proves it has no other
  # dependency.
  add_library(ww_kokkos_f STATIC "${WW_W3KOKKOSMD}")
  set_target_properties(ww_kokkos_f PROPERTIES
      Fortran_MODULE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/mod)
  target_include_directories(ww_kokkos_f PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/mod)
  target_link_libraries(ww_kokkos_f PUBLIC ww_kokkos)
  ww_apply_warnings(ww_kokkos_f)
endif()
