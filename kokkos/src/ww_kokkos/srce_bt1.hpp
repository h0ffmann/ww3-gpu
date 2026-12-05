// kokkos/src/ww_kokkos/srce_bt1.hpp
// W3SBT1, ported to Kokkos: bottom friction after JONSWAP, one spectral point.
// Phase 1, translated, not regtested.
//
// WW3 heritage: WW3-noaa/model/src/w3sbt1md.F90:88-285 at NOAA-EMC/WW3 03adda91;
// author H. L. Tolman. W3_T output is not ported: a kernel never prints.
//
// Arithmetic checked against gfortran 16.2 -O3 GIMPLE of w3sbt1md.F90 (WW3's own
// flags, switch_lab_shrd): no libm call, MAX as MAX_EXPR, the CBETA loop scalar,
// S = D*A vectorised element by element (no bits change).
// SPDX-FileCopyrightText: 2009 National Weather Service (NWS), National Oceanic and Atmospheric Administration
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <Kokkos_Core.hpp>

#include "real.hpp"
#include "srce_params.hpp"

namespace ww::srce {

/// W3SBT1(A, CG, WN, DEPTH, S, D) for one point.
/// sig = SIG(1:NK), cg = CG(1:NK), wn = WN(1:NK), a/s/d = A/S/D(1:NSPEC), all
/// 0-based. mapwn = MAPWN(1:NSPEC), whose values are 1-based IK. cbeta (NK) is
/// caller-provided work for the Fortran local CBETA (w3sbt1md.F90:205).
KOKKOS_INLINE_FUNCTION void w3sbt1_point(const Params& p, const Real* sig, const int* mapwn,
                                         const Real* a, const Real* cg, const Real* wn,
                                         Real depth, Real* s, Real* d, Real* cbeta) {
  const int nk = p.nk;
  const int nth = p.nth;
  const int nspec = p.nspec;

  // :218-221. The INTEGER 6 is compared as REAL 6.
  if (depth * wn[0] > static_cast<Real>(6)) {
    for (int is = 0; is < nspec; ++is) d[is] = 0;
    for (int is = 0; is < nspec; ++is) s[is] = 0;
    return;
  }

  const Real factor = p.sbtc1 / depth;  // :229

  // :237-241. After the EXIT, IK is the first IK with WN(IK)*DEPTH > 6.;
  // when the loop runs to its end, IK = NK+1 (Fortran DO semantics).
  int ik = 1;
  for (; ik <= nk; ++ik) {
    if (wn[ik - 1] * depth > static_cast<Real>(6.)) break;
    const Real x = cg[ik - 1] * wn[ik - 1] / sig[ik - 1] - static_cast<Real>(0.5);
    cbeta[ik - 1] = factor * (x > static_cast<Real>(0.) ? x : static_cast<Real>(0.));  // MAX_EXPR <x, 0.>
  }

  const int nscut = (ik - 1) * nth;  // :245

  // :247-253. MAPWN holds 1-based IK.
  for (int is = 1; is <= nscut; ++is) d[is - 1] = cbeta[mapwn[is - 1] - 1];
  for (int is = nscut + 1; is <= nspec; ++is) d[is - 1] = 0;

  for (int is = 0; is < nspec; ++is) s[is] = d[is] * a[is];  // :255
}

namespace bt1_detail {
template <class T>
KOKKOS_INLINE_FUNCTION T ldg(const T* ptr) {
#if defined(__CUDA_ARCH__)
  return __ldg(ptr);
#else
  return *ptr;
#endif
}
}  // namespace bt1_detail

/// Team-parallel W3SBT1 for CUDA: deep-water fast path skips single/barrier and a[is] loads
/// (exact match to w3sbt1_point :218-221); shallow-water path computes cbeta[0..nk-1] in parallel
/// in sh_cbeta and fills d/s coalesced across NSPEC. Exact same arithmetic as w3sbt1_point.
template <class TeamMember>
KOKKOS_INLINE_FUNCTION void w3sbt1_team(const TeamMember& team, const Params& p, const Real* sig,
                                        const int* mapwn, const Real* a, const Real* cg,
                                        const Real* wn, Real depth, Real* s, Real* d,
                                        Real* sh_cbeta, Real* sh_nscut) {
  const int nk = p.nk;
  const int nth = p.nth;
  const int nspec = p.nspec;

  if (depth * bt1_detail::ldg(wn) > static_cast<Real>(6)) {
    Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nspec), [&](const int is) {
      d[is] = static_cast<Real>(0);
      s[is] = static_cast<Real>(0);
    });
    team.team_barrier();
    return;
  }

  const Real factor = p.sbtc1 / depth;
  Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nk), [&](const int ik0) {
    const Real w = bt1_detail::ldg(wn + ik0);
    if (!(w * depth > static_cast<Real>(6.))) {
      const Real x =
          bt1_detail::ldg(cg + ik0) * w / bt1_detail::ldg(sig + ik0) - static_cast<Real>(0.5);
      sh_cbeta[ik0] = factor * (x > static_cast<Real>(0.) ? x : static_cast<Real>(0.));
    }
  });
  Kokkos::single(Kokkos::PerTeam(team), [&]() {
    int ik = 1;
    for (; ik <= nk; ++ik) {
      if (bt1_detail::ldg(wn + (ik - 1)) * depth > static_cast<Real>(6.)) break;
    }
    sh_nscut[0] = static_cast<Real>((ik - 1) * nth);
  });
  team.team_barrier();

  const int nscut = static_cast<int>(sh_nscut[0]);
  Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nspec), [&](const int is) {
    const Real di = (is < nscut) ? sh_cbeta[bt1_detail::ldg(mapwn + is) - 1] : static_cast<Real>(0);
    d[is] = di;
    s[is] = di * a[is];
  });
  team.team_barrier();
}

}  // namespace ww::srce
