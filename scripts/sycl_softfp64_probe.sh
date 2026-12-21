#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Probe integer-backed binary64 on an Intel Level Zero GPU without native FP64.
set -euo pipefail
if [[ $# != 1 || ! -f "$1/source/include/softfloat.h" ]]; then
  echo "usage: $0 PATH_TO_EXTRACTED_SOFTFLOAT_3E" >&2
  exit 64
fi

src="$(cd "$1/source" && pwd)"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -r -- "$tmp"' EXIT

bash "$root/scripts/stage_sycl_softfloat.sh" "$1" "$tmp"

probe="$root/kokkos/tools/libm_bits/sycl_softfp64_probe.cpp"
flags=(-std=c++20 -O2 -ffp-contract=off -fsycl "-I$root/kokkos/src/ww_kokkos" "-I$tmp" "-I$src/include" "-I$src/8086-SSE")
"${CXX:-icpx}" "${flags[@]}" -fsycl-device-only -S -emit-llvm "$probe" -o "$tmp/device.ll"
if grep -nw double "$tmp/device.ll"; then
  echo "Unexpected binary64 type in the device IR." >&2
  exit 1
fi

"${CXX:-icpx}" "${flags[@]}" "$probe" -o "$tmp/probe"
env -u IGC_EnableDPEmulation -u OverrideDefaultFP64Settings \
  ONEAPI_DEVICE_SELECTOR=level_zero:gpu "$tmp/probe"
