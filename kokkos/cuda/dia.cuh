// SPDX-FileCopyrightText: 2009 National Weather Service (NWS), National Oceanic and Atmospheric Administration
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "source_grid.cuh"
#include "ww_libm_tables.hpp"
#include "glibc_mathf.hpp"

namespace full_case {
// INSNL1, WW3 cd057c92 w3snl1md.F90:483-786. Same address convention
// as snl1_tables.cpp. Build once on the device, without host mirrors.
struct DiaTables {
  int nfr, nfrhgh, nfrchg, nspecx, nspecy, nspec;
  float dal1, dal2, dal3, awg[8], swg[8];
  int ip[2][4][shape::change * shape::nth], im[2][4][shape::change * shape::nth], ic[8][2][shape::bins];
  float af11[shape::change * shape::nth];
};

__device__ inline Real powi(Real x, int n) {
  unsigned int m = (n < 0) ? static_cast<unsigned int>(-n) : static_cast<unsigned int>(n);
  Real y = (m & 1u) ? x : static_cast<Real>(1);
  while ((m >>= 1u) != 0u) {
    x = x * x;
    if ((m & 1u) != 0u) y = y * x;
  }
  return (n < 0) ? static_cast<Real>(1) / y : y;
}

/// x**11 as the WW3 executable computes it. WW3 builds at -O3, where GCC expands
/// a literal integer power with its power tree (powi_table in
/// tree-ssa-math-opts.cc): x^2, x^3 = x^2*x, x^5 = x^2*x^3, x^6 = x^3*x^3,
/// x^11 = x^5*x^6 (v) (-fdump-tree-optimized of w3snl1md.F90, INSNL1 section 8,
/// gfortran 15.3.0, 2026-10-14). At -O0 the same source calls __powisf2, whose
/// binary chain ends x^3*x^8 instead: the two differ in the last bit for about
/// 64 % of inputs, which is why a fixture built at -g matched x^3*x^8 and WW3 did
/// not (docs/log/2026-10-14-snl1-bitwise-af11.md).
__device__ inline Real pow11(Real x) {
  const Real x2 = x * x;
  const Real x3 = x2 * x;
  const Real x5 = x2 * x3;
  const Real x6 = x3 * x3;
  return x5 * x6;
}


__global__ void initialize_dia(const SourceGrid* src, const float* sig, DiaTables* out) {
  auto& t = *out;
  const auto& c = src->q;
  constexpr bool fma = WW_LIBM_HOST_FMA != 0;
  constexpr float kTpiInv = ww::st4::kTpiInv;
  const int nth = c.nth;
  const int nspec = c.nspec;

  t.nfr = c.nk;  // NFR = NK

  // 1.  Internal angles of quadruplet.
  const Real one = static_cast<Real>(1);
  const Real lamm2_b = one - src->lam;
  const Real lamp2_b = one + src->lam;
  const Real lamm2 = lamm2_b * lamm2_b;
  const Real lamp2 = lamp2_b * lamp2_b;
  const Real delth3 = ww::libm::acosf((lamm2 * lamm2 + static_cast<Real>(4) - lamp2 * lamp2) /
                                (static_cast<Real>(4) * lamm2));
  float sine, cosine;
  ww::libm::sincosf<fma>(delth3, &sine, &cosine);
  const Real delth4 = ww::libm::asinf(-sine * lamm2 / lamp2);

  // 2.  Lambda dependend weight factors.
  const Real p2 = lamp2_b * lamp2_b;
  const Real m2 = lamm2_b * lamm2_b;
  t.dal1 = one / (p2 * p2);  // 1. / (1.+LAM)**4
  t.dal2 = one / (m2 * m2);  // 1. / (1.-LAM)**4
  t.dal3 = static_cast<Real>(2) * t.dal1 * t.dal2;

  // 3.  Directional indices. INT() truncates toward zero, like a C cast.
  const Real cthp = fabsf(delth4 / c.dth);
  const int ithp = static_cast<int>(cthp);
  const int ithp1 = ithp + 1;
  const Real wthp = cthp - static_cast<Real>(ithp);
  const Real wthp1 = one - wthp;

  const Real cthm = fabsf(delth3 / c.dth);
  const int ithm = static_cast<int>(cthm);
  const int ithm1 = ithm + 1;
  const Real wthm = cthm - static_cast<Real>(ithm);
  const Real wthm1 = one - wthm;

  // 4.  Frequency indices.
  const Real xfrln = ww::libm::logf<fma>(c.xfr);

  const int ifrp = static_cast<int>(ww::libm::logf<fma>(one + src->lam) / xfrln);
  const int ifrp1 = ifrp + 1;
  const Real wfrp = (one + src->lam - powi(c.xfr, ifrp)) / (powi(c.xfr, ifrp1) - powi(c.xfr, ifrp));
  const Real wfrp1 = one - wfrp;

  const int ifrm = static_cast<int>(ww::libm::logf<fma>(one - src->lam) / xfrln);
  const int ifrm1 = ifrm - 1;
  const Real wfrm = (powi(c.xfr, ifrm) - (one - src->lam)) / (powi(c.xfr, ifrm) - powi(c.xfr, ifrm1));
  const Real wfrm1 = one - wfrm;

  // 5.  Range of calculations.
  t.nfrhgh = t.nfr + ifrp1 - ifrm1;
  t.nfrchg = t.nfr - ifrm1;
  t.nspecy = t.nfrhgh * nth;
  t.nspecx = t.nfrchg * nth;
  t.nspec = nspec;

  if (t.nfrchg != shape::change || t.nfrhgh != shape::high) {
    t.nfrhgh = 0;
    return;
  }
  // 7.  Spectral addresses. IF*/IT* stay in WW3's 1-based world for the whole
  //     section -- they are the Fortran's own scratch -- and only the values
  //     written into the tables are shifted to 0-based, once, at the end.
  int if_[8 * shape::change];
  const auto IFn = [&](int n, int ifr1) -> int& {
    return if_[static_cast<std::size_t>((n - 1) * t.nfrchg + (ifr1 - 1))];
  };
  for (int ifr = 1; ifr <= t.nfrchg; ++ifr) {
    IFn(1, ifr) = ifr + ifrp;
    IFn(2, ifr) = ifr + ifrp1;
    IFn(3, ifr) = max(0, ifr + ifrm);
    IFn(4, ifr) = max(0, ifr + ifrm1);
    IFn(5, ifr) = max(0, ifr - ifrp);
    IFn(6, ifr) = max(0, ifr - ifrp1);
    IFn(7, ifr) = ifr - ifrm;
    IFn(8, ifr) = ifr - ifrm1;
  }

  int it_[8 * shape::nth];
  const auto ITn = [&](int n, int ith1) -> int& {
    return it_[static_cast<std::size_t>((n - 1) * nth + (ith1 - 1))];
  };
  for (int ith = 1; ith <= nth; ++ith) {
    ITn(1, ith) = ith + ithp;
    ITn(2, ith) = ith + ithp1;
    ITn(3, ith) = ith + ithm;
    ITn(4, ith) = ith + ithm1;
    ITn(5, ith) = ith - ithp;
    ITn(6, ith) = ith - ithp1;
    ITn(7, ith) = ith - ithm;
    ITn(8, ith) = ith - ithm1;
    for (int n = 1; n <= 4; ++n) {
      if (ITn(n, ith) > nth) ITn(n, ith) -= nth;  // directions wrap, frequencies do not
    }
    for (int n = 5; n <= 8; ++n) {
      if (ITn(n, ith) < 1) ITn(n, ith) += nth;
    }
  }

  // Fortran writes IP11(ISP) = IT2(ITH) + (IF2(IFR)-1)*NTH, a 1-based address.
  // The port stores that address minus one; see the index-convention note in
  // snl1_tables.hpp for why the result may legitimately be negative.
  const auto addr = [&](int itn, int ifn, int ith1, int ifr1) -> int {
    return ITn(itn, ith1) + (IFn(ifn, ifr1) - 1) * nth - 1;
  };

  for (int isp = 0; isp < t.nspecx; ++isp) {
    const int ifr = 1 + isp / nth;      // Fortran IFR = 1 + (ISP-1)/NTH
    const int ith = 1 + (isp % nth);    // Fortran ITH = 1 + MOD(ISP-1,NTH)
    t.ip[0][0][isp] = addr(2, 2, ith, ifr);  // IP11
    t.ip[0][1][isp] = addr(1, 2, ith, ifr);  // IP12
    t.ip[0][2][isp] = addr(2, 1, ith, ifr);  // IP13
    t.ip[0][3][isp] = addr(1, 1, ith, ifr);  // IP14
    t.im[0][0][isp] = addr(8, 4, ith, ifr);  // IM11
    t.im[0][1][isp] = addr(7, 4, ith, ifr);  // IM12
    t.im[0][2][isp] = addr(8, 3, ith, ifr);  // IM13
    t.im[0][3][isp] = addr(7, 3, ith, ifr);  // IM14
    t.ip[1][0][isp] = addr(6, 2, ith, ifr);  // IP21
    t.ip[1][1][isp] = addr(5, 2, ith, ifr);  // IP22
    t.ip[1][2][isp] = addr(6, 1, ith, ifr);  // IP23
    t.ip[1][3][isp] = addr(5, 1, ith, ifr);  // IP24
    t.im[1][0][isp] = addr(4, 4, ith, ifr);  // IM21
    t.im[1][1][isp] = addr(3, 4, ith, ifr);  // IM22
    t.im[1][2][isp] = addr(4, 3, ith, ifr);  // IM23
    t.im[1][3][isp] = addr(3, 3, ith, ifr);  // IM24
  }

  for (int isp = 0; isp < nspec; ++isp) {
    const int ifr = 1 + isp / nth;
    const int ith = 1 + (isp % nth);
    t.ic[0][0][isp] = addr(6, 6, ith, ifr);  // IC11
    t.ic[1][0][isp] = addr(5, 6, ith, ifr);  // IC21
    t.ic[2][0][isp] = addr(6, 5, ith, ifr);  // IC31
    t.ic[3][0][isp] = addr(5, 5, ith, ifr);  // IC41
    t.ic[4][0][isp] = addr(4, 8, ith, ifr);  // IC51
    t.ic[5][0][isp] = addr(3, 8, ith, ifr);  // IC61
    t.ic[6][0][isp] = addr(4, 7, ith, ifr);  // IC71
    t.ic[7][0][isp] = addr(3, 7, ith, ifr);  // IC81
    t.ic[0][1][isp] = addr(2, 6, ith, ifr);  // IC12
    t.ic[1][1][isp] = addr(1, 6, ith, ifr);  // IC22
    t.ic[2][1][isp] = addr(2, 5, ith, ifr);  // IC32
    t.ic[3][1][isp] = addr(1, 5, ith, ifr);  // IC42
    t.ic[4][1][isp] = addr(8, 8, ith, ifr);  // IC52
    t.ic[5][1][isp] = addr(7, 8, ith, ifr);  // IC62
    t.ic[6][1][isp] = addr(8, 7, ith, ifr);  // IC72
    t.ic[7][1][isp] = addr(7, 7, ith, ifr);  // IC82
  }
  // 8.  Fill scaling array (f**11).
  for (int ifr = 0; ifr < t.nfr; ++ifr) {
    const Real af11a = pow11(sig[ifr + 1] * kTpiInv);
    for (int ith = 0; ith < nth; ++ith) t.af11[ith + ifr * nth] = af11a;
  }
  Real fr = sig[t.nfr] * kTpiInv;
  for (int ifr = t.nfr; ifr < t.nfrchg; ++ifr) {
    fr = fr * c.xfr;
    const Real af11a = pow11(fr);
    for (int ith = 0; ith < nth; ++ith) t.af11[ith + ifr * nth] = af11a;
  }

  // 9.  Interpolation weights.
  t.awg[0] = wthp * wfrp;
  t.awg[1] = wthp1 * wfrp;
  t.awg[2] = wthp * wfrp1;
  t.awg[3] = wthp1 * wfrp1;
  t.awg[4] = wthm * wfrm;
  t.awg[5] = wthm1 * wfrm;
  t.awg[6] = wthm * wfrm1;
  t.awg[7] = wthm1 * wfrm1;
  for (int j = 0; j < 8; ++j) t.swg[j] = t.awg[j] * t.awg[j];

}
}  // namespace full_case
