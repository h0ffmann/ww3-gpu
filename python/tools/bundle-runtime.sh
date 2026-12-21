#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail

fail() { echo "bundle-runtime: $*" >&2; exit 1; }

[[ $(uname -s) == Linux ]] || fail "a Linux host or container is required"
if [[ $# == 3 && $1 == pack ]]; then
  mode=pack
elif [[ $# == 2 && $1 == check ]]; then
  mode=check
else
  fail "usage: $0 pack RUNTIME OUTPUT.tar.gz | check RUNTIME"
fi
root="$(cd -- "$2" && pwd -P)"
export LC_ALL=C

metadata=(
  BUILD_INFO runtime-packages.txt scripts/ww3-gpu.sh
  switches/switch_lab_ompg
  kokkos/src/fortran_iface/parts.d kokkos/src/fortran_iface/presets.txt
  prebuilt/share/tolerances.txt prebuilt/cases/ww3_ts1/input prebuilt/cases/bench_small
)
for path in "${metadata[@]}"; do
  [[ -e "$root/$path" ]] || fail "missing $path"
done
programs=(prebuilt/bin/nccmp-tol)
if [[ -x "$root/prebuilt/bin/ww3_cuda" ]]; then
  programs+=(prebuilt/bin/ww3_cuda)
fi
for flavor in ww3 ww3-gpu-cuda; do
  for program in ww3_grid ww3_strt ww3_shel ww3_ounf ww3_ounp ww3_prnc ww3_bounc; do
    [[ -x "$root/prebuilt/$flavor/bin/$program" ]] || fail "missing $flavor/bin/$program"
  done
  for program in "$root/prebuilt/$flavor/bin/"*; do
    [[ -f "$program" && -x "$program" ]] && programs+=("${program#"$root/"}")
  done
done

driver_lib() {
  [[ $1 == libcuda.so* || $1 == libnvidia-*.so* ]]
}

host_lib() {
  case "$1" in
    libc.so.6|libm.so.6|libmvec.so.1|libpthread.so.0|libdl.so.2|librt.so.1|libresolv.so.2|libanl.so.1|libutil.so.1|libBrokenLocale.so.1|libnss_*.so.2|ld-linux*.so.*) return 0 ;;
  esac
  driver_lib "$1"
}

if [[ $mode == pack ]]; then
  scratch="$(mktemp -d)"
  trap 'rm -rf -- "$scratch"' EXIT
  bundle="$scratch/ww3-gpu"
  mkdir -p -- "$bundle/prebuilt/lib"
  for path in "${metadata[@]}" "${programs[@]}"; do
    mkdir -p -- "$bundle/$(dirname -- "$path")"
    cp -RLp -- "$root/$path" "$bundle/$path"
  done
  cp -- "${BASH_SOURCE[0]}" "$bundle/bundle-runtime.sh"
  uname -m > "$bundle/ARCH"
  getconf GNU_LIBC_VERSION > "$bundle/BUILD_GLIBC"
else
  [[ -r "$root/ARCH" && $(<"$root/ARCH") == "$(uname -m)" ]] || fail "bundle architecture differs from the host"
  [[ -d "$root/prebuilt/lib" ]] || fail "bundle library directory is missing"
  [[ "$root" != *:* && "$root" != *';'* ]] || fail "runtime path contains a library search separator"
  export LD_LIBRARY_PATH="$root/prebuilt/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

for path in "${programs[@]}"; do
  exe="$root/$path"
  if ! links="$(ldd "$exe" 2>&1)"; then
    fail "$path: $links"
  fi
  while IFS= read -r line; do
    if [[ $line =~ ^[[:space:]]*([^[:space:]/]+)[[:space:]]+=\>[[:space:]]+not[[:space:]]found ]]; then
      name="${BASH_REMATCH[1]}"
      if [[ $mode == pack ]] && driver_lib "$name"; then
        continue
      fi
      fail "$path: $name was not found"
    fi
    [[ $line != *"not found"* ]] || fail "$path: $line"
    if [[ $mode == pack && $line =~ ^[[:space:]]*([^[:space:]/]+)[[:space:]]+=\>[[:space:]]+(/.+)[[:space:]]+\(0x[[:xdigit:]]+\)$ ]]; then
      name="${BASH_REMATCH[1]}"
      library="${BASH_REMATCH[2]}"
      host_lib "$name" && continue
      [[ $name != . && $name != .. ]] || fail "$path: invalid library name"
      dest="$bundle/prebuilt/lib/$name"
      if [[ -f "$dest" ]]; then
        cmp -s -- "$library" "$dest" || fail "conflicting libraries named $name"
      else
        cp -Lp -- "$library" "$dest"
      fi
    fi
  done <<< "$links"
done

if [[ $mode == pack ]]; then
  tar -C "$scratch" -czf "$scratch/runtime.tar.gz" ww3-gpu
  (set -o noclobber; cat "$scratch/runtime.tar.gz" > "$3")
  echo "Wrote $3"
else
  command -v nvidia-smi >/dev/null || fail "nvidia-smi is missing"
  nvidia-smi -L || fail "the NVIDIA driver cannot enumerate a GPU"
  echo "WW3-GPU executable dependencies resolved on $(uname -m)"
fi
