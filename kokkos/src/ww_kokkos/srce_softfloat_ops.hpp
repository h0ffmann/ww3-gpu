// SPDX-License-Identifier: MIT
#pragma once

#include <bit>
#include <cstdint>

#include "softfloat_probe.inc"

namespace ww::srce::softfloat_ops {

inline constexpr double dera_radius = 0x1.b2071cp+16;

inline float reflection_length(std::uint64_t area) {
  constexpr float64_t five{std::bit_cast<std::uint64_t>(5.0)};
  constexpr float64_t radius{std::bit_cast<std::uint64_t>(dera_radius)};
  const auto length = f64_mul(five, f64_sqrt({area}));
  return std::bit_cast<float>(f64_to_f32(f64_mul(length, radius)).v);
}

inline float attenuated_spectrum(float attenuation, float spectrum) {
  const auto a = f32_to_f64({std::bit_cast<std::uint32_t>(attenuation)});
  const auto s = f32_to_f64({std::bit_cast<std::uint32_t>(spectrum)});
  return std::bit_cast<float>(f64_to_f32(f64_mul(a, s)).v);
}

}  // namespace ww::srce::softfloat_ops
