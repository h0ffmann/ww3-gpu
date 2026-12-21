#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Stage the integer subset of an extracted Berkeley SoftFloat 3e release.
set -euo pipefail
if [[ $# != 2 || ! -f "$1/source/include/softfloat.h" ]]; then
  echo "usage: $0 PATH_TO_EXTRACTED_SOFTFLOAT_3E OUTPUT_DIRECTORY" >&2
  exit 64
fi
src="$(cd "$1/source" && pwd)"
out="$2"
mkdir -p "$out"

cat > "$out/platform.h" <<'HEADER'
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
cat > "$out/softfloat_probe.inc" <<'HEADER'
#pragma once
#include "platform.h"
#include "internals.h"
#include "softfloat.h"
inline void softfloat_raiseFlags(uint_fast8_t) {}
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
  f64_lt f64_le f64_eq
)
for file in "${files[@]}"; do
  if [[ "$file" == f64_add ]]; then
    # Select the direct calls provided by upstream instead of device function pointers.
    printf '\n#undef INLINE_LEVEL\n#define INLINE_LEVEL 2\n' >> "$out/softfloat_probe.inc"
  fi
  sed -E -e 's/^(float(32|64)_t|uint(32|64)_t|uint_fast[0-9]+_t|bool|struct (uint128|exp16_sig(32|64))|const uint16_t)([[:space:]]|$)/inline &/' \
      -e 's/softfloat_roundingMode/softfloat_round_near_even/g' \
      -e 's/softfloat_detectTininess/softfloat_tininess_afterRounding/g' \
      -e 's/softfloat_exceptionFlags \|= softfloat_flag_inexact;/(void)0;/g' \
      "$src/$file.c" >> "$out/softfloat_probe.inc"
done
