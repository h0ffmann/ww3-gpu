// SPDX-License-Identifier: MIT
#pragma once

#include <bit>
#include <cstdint>

#include <Kokkos_Core.hpp>

#include "real.hpp"

#if defined(WW_SYCL_SOFTFLOAT_SRCE)
#include "srce_softfloat_ops.hpp"
#endif

namespace ww::srce {

#if defined(WW_SYCL_SOFTFLOAT_SRCE)
using ReflectionArea = std::uint64_t;
#else
using ReflectionArea = double;
#endif

// W3SDB1 uses REAL*8 for its depth, moments and coefficients.
#if defined(WW_SYCL_SOFTFLOAT_SRCE)
struct Db1Real {
  float64_t value{};
  constexpr Db1Real() = default;
  consteval Db1Real(double literal) : value{std::bit_cast<std::uint64_t>(literal)} {}
  explicit Db1Real(float x) : value(f32_to_f64({std::bit_cast<std::uint32_t>(x)})) {}

  explicit operator float() const { return std::bit_cast<float>(f64_to_f32(value).v); }
  friend Db1Real operator+(Db1Real a, Db1Real b) { return from(f64_add(a.value, b.value)); }
  friend Db1Real operator-(Db1Real a, Db1Real b) { return from(f64_sub(a.value, b.value)); }
  friend Db1Real operator*(Db1Real a, Db1Real b) { return from(f64_mul(a.value, b.value)); }
  friend Db1Real operator/(Db1Real a, Db1Real b) { return from(f64_div(a.value, b.value)); }
  friend Db1Real operator-(Db1Real a) { return from({a.value.v ^ 0x8000000000000000ULL}); }
  friend bool operator==(Db1Real a, Db1Real b) { return f64_eq(a.value, b.value); }
  friend bool operator<(Db1Real a, Db1Real b) { return f64_lt(a.value, b.value); }
  friend bool operator>(Db1Real a, Db1Real b) { return b < a; }
  friend bool operator<=(Db1Real a, Db1Real b) { return f64_le(a.value, b.value); }

  static Db1Real from(float64_t bits) {
    Db1Real result;
    result.value = bits;
    return result;
  }
};
#else
using Db1Real = double;
#endif

static_assert(sizeof(Db1Real) == sizeof(double));

KOKKOS_INLINE_FUNCTION Db1Real db1_sqrt(Db1Real x) {
#if defined(WW_SYCL_SOFTFLOAT_SRCE)
  return Db1Real::from(f64_sqrt(x.value));
#else
  return Kokkos::sqrt(x);
#endif
}

KOKKOS_INLINE_FUNCTION Db1Real db1_abs(Db1Real x) {
#if defined(WW_SYCL_SOFTFLOAT_SRCE)
  return Db1Real::from({x.value.v & 0x7fffffffffffffffULL});
#else
  return Kokkos::fabs(x);
#endif
}

inline ReflectionArea make_reflection_area(double value) {
#if defined(WW_SYCL_SOFTFLOAT_SRCE)
  return std::bit_cast<ReflectionArea>(value);
#else
  return value;
#endif
}

KOKKOS_INLINE_FUNCTION Real reflection_length(ReflectionArea area) {
#if defined(WW_SYCL_SOFTFLOAT_SRCE)
  return softfloat_ops::reflection_length(area);
#else
  constexpr double dera_radius = 0x1.b2071cp+16;
  return static_cast<Real>(5. * Kokkos::sqrt(area) * dera_radius);
#endif
}

// W3SRCE's ATT is binary64, but its value is an EXP result in REAL or
// exactly one. Widen both operands, multiply, then narrow once.
KOKKOS_INLINE_FUNCTION Real attenuated_spectrum(Real attenuation, Real spectrum) {
#if defined(WW_SYCL_SOFTFLOAT_SRCE)
  return softfloat_ops::attenuated_spectrum(attenuation, spectrum);
#else
  return static_cast<Real>(static_cast<double>(attenuation) * static_cast<double>(spectrum));
#endif
}

}  // namespace ww::srce
