// kokkos/src/ww_kokkos/st4_libmvec.hpp
// glibc's vector math (libmvec) where gfortran -O3 uses it in ST4, so the port
// computes the same bits. WW3's build vectorises five loops (w3src4md.F90:316,
// :317, :2315, :2500 with _ZGVbN4vv_powf; :2509 with _ZGVbN4v_expf) in groups
// of four from the first element, and calls scalar powf/expf for the last
// N mod 4 (gimple inventory of WW3@bb08623a, -O3, x86-64). libmvec and scalar
// libm differ by up to 3 ULP, so the grouping is part of the arithmetic. The
// owner chose to emulate it on the host (2026-10-15).
//
// On a device there is no libmvec: the lanes call ww::dm's copies of glibc's
// SSE4 _ZGVbN4vv_powf and _ZGVbN4v_expf, lane by lane (libm_device.hpp), with
// libmvec's tables and the build host's rcpps; libdevice without WW_KOKKOS_LIBM.
// The libmvec variant is chosen by glibc at run time from the CPU, for the
// Fortran and for this code alike; the copies are of the SSE4 variant ⚠ (the
// one this lab's hosts get: docs/GPU_LIBM_BITS_202610.md).
// SPDX-License-Identifier: MIT
#pragma once

#include <Kokkos_Core.hpp>
#include <cstdint>

#include "libm_device.hpp"
#include "real.hpp"

#if defined(__x86_64__) && defined(__SSE2__)
#include <xmmintrin.h>
extern "C" __m128 _ZGVbN4vv_powf(__m128, __m128);
extern "C" __m128 _ZGVbN4v_expf(__m128);
#define WW_ST4_HAVE_LIBMVEC 1
#endif

namespace ww::st4 {

namespace libmvec_detail {
// Bit-exact check for +0.0f ** y with y in (+0, +inf]: both glibc powf (glibc_mathf.hpp:406, :413)
// and libmvec mvec_powf (glibc_mathf.hpp:649-651, which delegates x == 0 to powf) return +0.0f.
// Skips the mvec_powf -> powf path on non-breaking W3SDS4 bins where max(B - coef1, 0) == +0.0f.
KOKKOS_INLINE_FUNCTION bool is_pos_zero_pow_pos(float x, float y) {
  std::uint32_t ux, uy;
  __builtin_memcpy(&ux, &x, sizeof(ux));
  __builtin_memcpy(&uy, &y, sizeof(uy));
  return ux == 0u && (uy - 1u) < 0x7f800000u;
}
}  // namespace libmvec_detail

/// out[i] = x[i]**y[i] for i < n, as gfortran -O3 computes the loop: lanes of
/// four through _ZGVbN4vv_powf, then scalar powf. Each array is read through
/// its accessor, so strided Fortran sections work.
template <class X, class Y, class Out>
KOKKOS_INLINE_FUNCTION void mvec_powf(int n, const X& x, const Y& y, const Out& out) {
  int i = 0;
#if defined(WW_ST4_HAVE_LIBMVEC)
  KOKKOS_IF_ON_HOST((for (; i + 4 <= n; i += 4) {
    alignas(16) float a[4], b[4], r[4];
    for (int l = 0; l < 4; ++l) { a[l] = x(i + l); b[l] = y(i + l); }
    _mm_store_ps(r, _ZGVbN4vv_powf(_mm_load_ps(a), _mm_load_ps(b)));
    for (int l = 0; l < 4; ++l) out(i + l, r[l]);
  }))
  KOKKOS_IF_ON_DEVICE((for (const int nvec = (n > 0) ? (n & ~3) : 0; i < nvec; ++i) {
    const Real xi = x(i), yi = y(i);
    out(i, libmvec_detail::is_pos_zero_pow_pos(xi, yi) ? static_cast<Real>(0)
                                                       : dm::dev::mvec_powf(xi, yi));
  }))
#endif
  for (; i < n; ++i) {
    const Real xi = x(i), yi = y(i);
    KOKKOS_IF_ON_DEVICE((
        if (libmvec_detail::is_pos_zero_pow_pos(xi, yi)) {
          out(i, static_cast<Real>(0));
          continue;
        }))
    out(i, dm::powf(xi, yi));
  }
}

/// Single-lane equivalent of mvec_powf(n, ...) for a device team loop parallelising across i:
/// matches mvec_powf's exact per-lane dispatch (mvec_powf while i < (n / 4) * 4, scalar powf for
/// the last n mod 4 lanes) so parallelising the loop changes no bit.
KOKKOS_INLINE_FUNCTION Real mvec_powf_lane(int i, int n, Real x, Real y) {
#if defined(WW_ST4_HAVE_LIBMVEC)
  KOKKOS_IF_ON_DEVICE((
      if (libmvec_detail::is_pos_zero_pow_pos(x, y)) return static_cast<Real>(0);
      const int nvec = (n > 0) ? (n & ~3) : 0;
      return (i < nvec) ? dm::dev::mvec_powf(x, y) : dm::powf(x, y);))
#endif
  (void)i;
  (void)n;
  return dm::powf(x, y);
}

/// out[i] = exp(x[i]) for i < n, as -O3 computes it: _ZGVbN4v_expf by four, then expf.
template <class X, class Out>
KOKKOS_INLINE_FUNCTION void mvec_expf(int n, const X& x, const Out& out) {
  int i = 0;
#if defined(WW_ST4_HAVE_LIBMVEC)
  KOKKOS_IF_ON_HOST((for (; i + 4 <= n; i += 4) {
    alignas(16) float a[4], r[4];
    for (int l = 0; l < 4; ++l) a[l] = x(i + l);
    _mm_store_ps(r, _ZGVbN4v_expf(_mm_load_ps(a)));
    for (int l = 0; l < 4; ++l) out(i + l, r[l]);
  }))
  KOKKOS_IF_ON_DEVICE((for (const int nvec = (n > 0) ? (n & ~3) : 0; i < nvec; ++i)
                           out(i, dm::dev::mvec_expf(x(i)));))
#endif
  for (; i < n; ++i) out(i, dm::expf(x(i)));
}

}  // namespace ww::st4
