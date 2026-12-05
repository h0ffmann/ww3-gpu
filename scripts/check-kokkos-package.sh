#!/usr/bin/env bash
set -euo pipefail

usage() {
  cat <<'EOF'
Usage:
  scripts/check-kokkos-package.sh <install-prefix> <kokkos-cmake-dir>
  scripts/check-kokkos-package.sh --self-test

Checks a ww_kokkos CMake export, its Kokkos dependency metadata, and the static archive for MPI dependencies.
EOF
}

fail() {
  printf 'check-kokkos-package: %s\n' "$*" >&2
  return 1
}

inspect_package() {
  local prefix="$1"
  local kokkos_dir="$2"
  local targets archive cmake_dir cmake_matches mpi_symbols

  [[ -d "$prefix" ]] || { fail "install prefix does not exist: $prefix"; return 1; }
  targets="$(find "$prefix" -type f -path '*/cmake/ww_kokkos/ww_kokkosTargets.cmake' -print -quit)"
  [[ -n "$targets" ]] || { fail "ww_kokkosTargets.cmake not found under $prefix"; return 1; }
  archive="$(find "$prefix" -type f -name libww_kokkos.a -print -quit)"
  [[ -n "$archive" ]] || { fail "libww_kokkos.a not found under $prefix"; return 1; }
  [[ -d "$kokkos_dir" && -f "$kokkos_dir/KokkosConfig.cmake" ]] || {
    fail "Kokkos CMake package directory is missing KokkosConfig.cmake: $kokkos_dir"
    return 1
  }
  command -v nm >/dev/null || { fail "nm is required"; return 1; }

  cmake_dir="$(dirname "$targets")"
  cmake_matches="$(grep -RInE \
    '(find_package|find_dependency)[[:space:]]*\([[:space:]]*MPI(_[[:alnum:]_]+)?([[:space:])]|$)|MPI::MPI(_[[:alnum:]_]+)?|-lmpi[[:alnum:]_]*|[^[:space:];"()]*libmpi[[:alnum:]_.+-]*' \
    "$cmake_dir" "$kokkos_dir" --include='*.cmake' || true)"
  mpi_symbols="$(nm -A -u "$archive" | awk '$NF ~ /^(MPI_|PMPI_|mpi_|pmpi_)/ { print }')"

  if [[ -n "$cmake_matches" || -n "$mpi_symbols" ]]; then
    [[ -z "$cmake_matches" ]] || printf 'MPI CMake dependency found:\n%s\n' "$cmake_matches" >&2
    [[ -z "$mpi_symbols" ]] || printf 'MPI undefined symbol found:\n%s\n' "$mpi_symbols" >&2
    return 1
  fi

  printf 'No MPI dependency in package/Kokkos CMake exports: %s %s\n' "$cmake_dir" "$kokkos_dir"
  printf 'No MPI API undefined symbols in archive: %s\n' "$archive"
}

self_test() {
  local tmp clean_prefix fake_kokkos target_file archive output
  command -v cc >/dev/null || { fail "cc is required for --self-test"; return 1; }
  command -v ar >/dev/null || { fail "ar is required for --self-test"; return 1; }
  tmp="$(mktemp -d)"
  trap 'rm -rf "$tmp"' RETURN
  clean_prefix="$tmp/prefix"
  fake_kokkos="$tmp/kokkos/lib/cmake/Kokkos"
  mkdir -p "$clean_prefix/lib64/cmake/ww_kokkos" "$fake_kokkos" "$tmp/obj"
  target_file="$clean_prefix/lib64/cmake/ww_kokkos/ww_kokkosTargets.cmake"
  archive="$clean_prefix/lib64/libww_kokkos.a"
  cat > "$clean_prefix/lib64/cmake/ww_kokkos/ww_kokkosConfig.cmake" <<'EOF'
include(CMakeFindDependencyMacro)
find_dependency(Kokkos 5.2.2 EXACT)
include("${CMAKE_CURRENT_LIST_DIR}/ww_kokkosTargets.cmake")
EOF
  cat > "$fake_kokkos/KokkosConfig.cmake" <<'EOF'
include(CMakeFindDependencyMacro)
find_dependency(OpenMP COMPONENTS CXX)
include("${CMAKE_CURRENT_LIST_DIR}/KokkosTargets.cmake")
EOF
  cat > "$fake_kokkos/KokkosTargets.cmake" <<'EOF'
add_library(Kokkos::kokkos INTERFACE IMPORTED)
set_target_properties(Kokkos::kokkos PROPERTIES INTERFACE_LINK_LIBRARIES "OpenMP::OpenMP_CXX;dl")
EOF
  cat > "$target_file" <<EOF
add_library(ww_kokkos::ww_kokkos STATIC IMPORTED)
set_target_properties(ww_kokkos::ww_kokkos PROPERTIES
  INTERFACE_LINK_LIBRARIES "Kokkos::kokkos;mvec")
EOF
  printf 'void package_stub(void) {}\n' | cc -x c -c -o "$tmp/obj/stub.o" -
  ar rcs "$archive" "$tmp/obj/stub.o"

  inspect_package "$clean_prefix" "$fake_kokkos" >/dev/null
  printf 'clean fixture: passed\n'

  cat > "$target_file" <<EOF
add_library(ww_kokkos::ww_kokkos STATIC IMPORTED)
set_target_properties(ww_kokkos::ww_kokkos PROPERTIES
  INTERFACE_LINK_LIBRARIES "Kokkos::kokkos;MPI::MPI_CXX")
EOF
  if output="$(inspect_package "$clean_prefix" "$fake_kokkos" 2>&1)"; then
    fail 'self-test missed MPI::MPI_CXX in target metadata'
    return 1
  fi
  grep -q 'MPI CMake dependency found' <<<"$output" || {
    fail 'self-test rejected target metadata for an unexpected reason'
    return 1
  }
  printf 'MPI target fixture: rejected\n'

  cat > "$clean_prefix/lib64/cmake/ww_kokkos/ww_kokkosConfig.cmake" <<'EOF'
include(CMakeFindDependencyMacro)
find_package(MPI REQUIRED)
include("${CMAKE_CURRENT_LIST_DIR}/ww_kokkosTargets.cmake")
EOF
  if output="$(inspect_package "$clean_prefix" "$fake_kokkos" 2>&1)"; then
    fail 'self-test missed find_package(MPI) in package config'
    return 1
  fi
  grep -q 'MPI CMake dependency found' <<<"$output" || {
    fail 'self-test rejected package config for an unexpected reason'
    return 1
  }
  printf 'MPI package config fixture: rejected\n'

  cat > "$clean_prefix/lib64/cmake/ww_kokkos/ww_kokkosConfig.cmake" <<'EOF'
include(CMakeFindDependencyMacro)
find_dependency(Kokkos 5.2.2 EXACT)
include("${CMAKE_CURRENT_LIST_DIR}/ww_kokkosTargets.cmake")
EOF
  cat > "$fake_kokkos/KokkosTargets.cmake" <<'EOF'
add_library(Kokkos::kokkos INTERFACE IMPORTED)
set_target_properties(Kokkos::kokkos PROPERTIES INTERFACE_LINK_LIBRARIES "MPI::MPI_CXX")
EOF
  if output="$(inspect_package "$clean_prefix" "$fake_kokkos" 2>&1)"; then
    fail 'self-test missed MPI::MPI_CXX in the Kokkos dependency metadata'
    return 1
  fi
  grep -q 'MPI CMake dependency found' <<<"$output" || {
    fail 'self-test rejected Kokkos dependency metadata for an unexpected reason'
    return 1
  }
  printf 'MPI Kokkos dependency fixture: rejected\n'
  cat > "$target_file" <<EOF
add_library(ww_kokkos::ww_kokkos STATIC IMPORTED)
set_target_properties(ww_kokkos::ww_kokkos PROPERTIES
  INTERFACE_LINK_LIBRARIES "Kokkos::kokkos;-lmpi;/fake/lib/libmpi.so.40")
EOF
  if output="$(inspect_package "$clean_prefix" "$fake_kokkos" 2>&1)"; then
    fail 'self-test missed raw MPI library names in target metadata'
    return 1
  fi
  grep -q 'MPI CMake dependency found' <<<"$output" || {
    fail 'self-test rejected raw library metadata for an unexpected reason'
    return 1
  }
  printf 'MPI raw library fixture: rejected\n'
  cat > "$fake_kokkos/KokkosTargets.cmake" <<'EOF'
add_library(Kokkos::kokkos INTERFACE IMPORTED)
set_target_properties(Kokkos::kokkos PROPERTIES INTERFACE_LINK_LIBRARIES "OpenMP::OpenMP_CXX;dl")
EOF
  cat > "$target_file" <<EOF
add_library(ww_kokkos::ww_kokkos STATIC IMPORTED)
set_target_properties(ww_kokkos::ww_kokkos PROPERTIES
  INTERFACE_LINK_LIBRARIES "Kokkos::kokkos;mvec")
EOF
  printf 'extern void MPI_Init(void);\nvoid package_stub(void) { MPI_Init(); }\n' \
    | cc -x c -c -o "$tmp/obj/mpi.o" -
  rm -f "$archive"
  ar rcs "$archive" "$tmp/obj/mpi.o"
  if output="$(inspect_package "$clean_prefix" "$fake_kokkos" 2>&1)"; then
    fail 'self-test missed the MPI_Init undefined symbol'
    return 1
  fi
  grep -q 'MPI undefined symbol found' <<<"$output" || {
    fail 'self-test rejected archive symbols for an unexpected reason'
    return 1
  }
  printf 'MPI archive fixture: rejected\n'
}

if [[ "${1:-}" == --self-test ]]; then
  [[ "$#" -eq 1 ]] || { usage >&2; exit 2; }
  self_test
elif [[ "$#" -eq 1 ]]; then
  usage >&2
  exit 2
elif [[ "$#" -eq 2 ]]; then
  inspect_package "$1" "$2"
else
  usage >&2
  exit 2
fi
