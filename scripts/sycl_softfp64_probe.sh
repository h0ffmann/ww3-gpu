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

cat > "$tmp/platform.h" <<'HEADER'
#pragma once
#define LITTLEENDIAN 1
#define INLINE inline
#define SOFTFLOAT_FAST_INT64 1
#define SOFTFLOAT_BUILTIN_CLZ 1
#define INLINE_LEVEL 0
#include "opts-GCC.h"
HEADER

# Use SoftFloat's round-to-nearest-even mode. This probe compares result bits
# and has no shared floating-point exception state across device work-items.
# The upstream source and all license headers remain in the generated file.
cat > "$tmp/softfloat_probe.inc" <<'HEADER'
#include "platform.h"
#include "internals.h"
#include "softfloat.h"
void softfloat_raiseFlags(uint_fast8_t) {}
HEADER

files=(
  s_countLeadingZeros32 s_countLeadingZeros64 s_shiftRightJam32
  s_shiftRightJam64 s_shortShiftRightJam64 s_mul64To128
  s_normSubnormalF32Sig s_normSubnormalF64Sig
  8086-SSE/s_f32UIToCommonNaN 8086-SSE/s_commonNaNToF64UI
  8086-SSE/s_f64UIToCommonNaN 8086-SSE/s_commonNaNToF32UI
  8086-SSE/s_propagateNaNF64UI s_roundPackToF64 s_roundPackToF32
  f32_to_f64 f64_mul f64_to_f32
  s_approxRecip_1Ks s_approxRecipSqrt_1Ks s_approxRecip32_1 s_approxRecipSqrt32_1
  s_normRoundPackToF64 s_addMagsF64 s_subMagsF64 f64_add f64_sub f64_div f64_sqrt
  f64_lt f64_eq
)
for file in "${files[@]}"; do
  if [[ "$file" == f64_add ]]; then
    # Select the direct calls provided by upstream instead of device function pointers.
    printf '\n#undef INLINE_LEVEL\n#define INLINE_LEVEL 2\n' >> "$tmp/softfloat_probe.inc"
  fi
  sed -e 's/softfloat_roundingMode/softfloat_round_near_even/g' \
      -e 's/softfloat_detectTininess/softfloat_tininess_afterRounding/g' \
      -e 's/softfloat_exceptionFlags |= softfloat_flag_inexact;/(void)0;/g' \
      "$src/$file.c" >> "$tmp/softfloat_probe.inc"
done

probe="$root/kokkos/tools/libm_bits/sycl_softfp64_probe.cpp"
flags=(-std=c++20 -O2 -ffp-contract=off -fsycl "-I$tmp" "-I$src/include" "-I$src/8086-SSE")
"${CXX:-icpx}" "${flags[@]}" -fsycl-device-only -S -emit-llvm "$probe" -o "$tmp/device.ll"
if grep -nw double "$tmp/device.ll"; then
  echo "Unexpected binary64 type in the device IR." >&2
  exit 1
fi

"${CXX:-icpx}" "${flags[@]}" "$probe" -o "$tmp/probe"
env -u IGC_EnableDPEmulation -u OverrideDefaultFP64Settings \
  ONEAPI_DEVICE_SELECTOR=level_zero:gpu "$tmp/probe"
