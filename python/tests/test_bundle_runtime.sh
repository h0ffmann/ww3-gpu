#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux archive/loader fixture. It contains standard tools in place of model programs.
set -euo pipefail
tool="$(cd "$(dirname "${BASH_SOURCE[0]}")/../tools" && pwd)/bundle-runtime.sh"
tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT
root="$tmp/source runtime"
mkdir -p "$root"/{scripts,switches,kokkos/src/fortran_iface/parts.d}
mkdir -p "$root"/prebuilt/{bin,share,ww3/bin,ww3-gpu-cuda/bin,cases/ww3_ts1/input,cases/bench_small}
touch "$root"/{BUILD_INFO,runtime-packages.txt,scripts/ww3-gpu.sh,switches/switch_lab_ompg}
touch "$root"/{kokkos/src/fortran_iface/presets.txt,prebuilt/share/tolerances.txt}
mkdir "$tmp/tools"
printf "#!/bin/bash\n[[ \$1 == -L ]]\n" > "$tmp/tools/nvidia-smi"
chmod +x "$tmp/tools/nvidia-smi"
export PATH="$tmp/tools:$PATH"

cp /bin/ls "$root/prebuilt/bin/nccmp-tol"
for flavor in ww3 ww3-gpu-cuda; do
  for program in grid strt shel ounf ounp prnc bounc; do
    cp /bin/true "$root/prebuilt/$flavor/bin/ww3_$program"
  done
done
bash "$tool" pack "$root" "$tmp/runtime.tar.gz"
mkdir "$tmp/relocated runtime"
tar -xzf "$tmp/runtime.tar.gz" -C "$tmp/relocated runtime"
bundle="$tmp/relocated runtime/ww3-gpu"
test -f "$bundle/prebuilt/lib/libselinux.so.1"
test ! -e "$bundle/prebuilt/lib/libc.so.6"
bash "$bundle/bundle-runtime.sh" check "$bundle"
if bash "$tool" pack "$root" "$tmp/runtime.tar.gz"; then
  echo "pack overwrote an existing artifact" >&2
  exit 1
fi
printf 'incompatible\n' > "$bundle/ARCH"
if bash "$tool" check "$bundle"; then
  echo "check accepted an incompatible architecture" >&2
  exit 1
fi
rm "$root/prebuilt/ww3-gpu-cuda/bin/ww3_shel"
if bash "$tool" pack "$root" "$tmp/incomplete.tar.gz"; then
  echo "pack accepted a missing executable" >&2
  exit 1
fi
test ! -e "$tmp/incomplete.tar.gz"
