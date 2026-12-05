// kokkos/src/ww_kokkos/st4_spr4.hpp
// W3SPR4, ported to Kokkos: mean wave parameters for the ST4 source terms.
// Phase 1, translated, not regtested.
//
// WW3 heritage: WW3/model/src/w3src4md.F90:142-384 at WW3@bb08623a; authors
// F. Ardhuin, H. L. Tolman. Only the #else branch of W3_FLX5 (:357-364):
// ww_st4_init refuses W3_FLX5. W3_S and W3_T output is not ported.
//
// Arithmetic checked against the -O3 GIMPLE inventory of w3src4md.F90: sums in
// IK/ITH order (the vectorised loop of section 2 uses in-order reductions), MAX as
// MAX_EXPR, (USTAR/UNZ)**2 as t*t. -O3 computes the powers of :316 and :317
// with libmvec's _ZGVbN4vv_powf on groups of four, emulated by mvec_powf on the
// host; ⚠ on a device those two sites fall back to scalar powf.
// SPDX-FileCopyrightText: 2009 National Weather Service (NWS), National Oceanic and Atmospheric Administration
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <Kokkos_Core.hpp>

#include "libm_device.hpp"
#include "real.hpp"
#include "st4_arrays.hpp"
#include "st4_params.hpp"
#include "st4_calc_ustar.hpp"
#include "st4_libmvec.hpp"

namespace ww::st4 {

/// Reals and ints of per-point work storage w3spr4_point needs (no allocation in a kernel).
/// Reals: EB(NK), EB2(NK) (w3src4md.F90:268-269), then the powers of :316 and :317,
/// computed before the sums (the libmvec sites, see section 2).
inline int spr4_work_reals(const Params& p) { return 4 * p.nk; }
inline int spr4_work_ints(const Params& p) { (void)p; return 0; }


/// W3SPR4 for one point. Arrays are the caller's, 0-based: a = A(NTH,NK) as
/// A(NSPEC), cg = CG(1:NK), wn = WN(1:NK), llws = LLWS(1:NSPEC) as 0/1.
/// ustar, usdir are INOUT; the other references are OUT and arrive holding the
/// caller's values, so a path that leaves one unassigned keeps it.
KOKKOS_INLINE_FUNCTION void w3spr4_point(const Params& p, const Fields& f, const Real* a,
                                         const Real* cg, const Real* wn, Real u, Real udir,
                                         Real tauwx, Real tauwy, const int* llws, Real& ustar,
                                         Real& usdir, Real& emean, Real& fmean, Real& fmean1,
                                         Real& wnmean, Real& amax, Real& cd, Real& z0,
                                         Real& charn, Real& fmeanws, Real& dlwmean, Real* work,
                                         int* iwork) {
  (void)iwork;
  const int nk = p.nk;
  const int nth = p.nth;
  const Real eps = static_cast<Real>(1.E-7);
  Real* eb = work;        // EB(IK)  = eb[IK-1]
  Real* eb2 = work + nk;  // EB2(IK) = eb2[IK-1]
  Real* pwsig = work + 2 * nk;  // SIG(IK)**(2.*WWNMEANPTAIL), :316 and :319
  Real* pwwn = work + 3 * nk;   // WN(IK)**WWNMEANP, :317

  Real unz = max_r(static_cast<Real>(0.01), u);  // :280
  ustar = max_r(static_cast<Real>(0.0001), ustar);  // :278

  emean = 0;
  Real emeanws = 0;
  fmeanws = 0;
  fmean = 0;
  fmean1 = 0;
  wnmean = 0;
  amax = 0;
  dlwmean = 0;
  Real elcs = 0;
  Real elsn = 0;

  // 1.  Integral over directions and maximum (:293-305).
  // Quirk 11 (:300-301): ELCS and ELSN run over IK, then ITH, into one scalar each.
  // EB(IK), EB2(IK) and AMAX are summed in locals and stored once per IK: through `work` and
  // the reference every term was a store and a reload (a Real* may alias them). Same order.
  Real amaxl = amax;
  for (int ik = 1; ik <= nk; ++ik) {
    Real ebk = 0;
    Real eb2k = 0;
    const Real sigfac = dm::powf(f.sig(ik), p.ssdsc[11]) * f.dden(ik - 1) / cg[ik - 1];
    for (int ith = 1; ith <= nth; ++ith) {
      const int is = ith + (ik - 1) * nth;
      const Real aa = a[(ik - 1) * nth + ith - 1];
      ebk = ebk + aa;
      elcs = elcs + aa * f.ecos(is - 1) * sigfac;
      elsn = elsn + aa * f.esin(is - 1) * sigfac;
      if (llws[is - 1] != 0) eb2k = eb2k + aa;
      amaxl = max_r(amaxl, aa);  // MAX(AMAX, A): -O3 MAX_EXPR <A, AMAX>
    }
    eb[ik - 1] = ebk;
    eb2[ik - 1] = eb2k;
  }
  amax = amaxl;

  dlwmean = dm::atan2f(elsn, elcs);  // :307

  // 2.  Integrate over directions (:311-320).
  // The powers are computed before the sum loop (mvec_powf); the values
  // are the same, and the sums below keep the IK order (in-order reductions at -O3).
  const Real two_wtail = static_cast<Real>(2.) * p.wwnmeanptail;
  // Lane l is IK = l+1.
  // LIBMVEC SITE: -O3 uses _ZGVbN4vv_powf here (INVENTORY.md), emulated on the host
  mvec_powf(
      nk, [&](int l) { return f.sig(l + 1); }, [&](int) { return two_wtail; },
      [&](int l, Real v) { pwsig[l] = v; });
  // LIBMVEC SITE: -O3 uses _ZGVbN4vv_powf here (INVENTORY.md), emulated on the host
  mvec_powf(
      nk, [&](int l) { return wn[l]; }, [&](int) { return p.wwnmeanp; },
      [&](int l, Real v) { pwwn[l] = v; });
  // The sums in locals, stored once after the loop, for the reason of section 1.
  Real emeanl = emean, fmeanl = fmean, fmean1l = fmean1, wnmeanl = wnmean, fmeanwsl = fmeanws;
  for (int ik = 1; ik <= nk; ++ik) {
    const Real ebk = eb[ik - 1] * f.dden(ik - 1) / cg[ik - 1];
    const Real eb2k = eb2[ik - 1] * f.dden(ik - 1) / cg[ik - 1];
    eb[ik - 1] = ebk;
    eb2[ik - 1] = eb2k;
    emeanl = emeanl + ebk;
    fmeanl = fmeanl + ebk / f.sig(ik);
    fmean1l = fmean1l + ebk * pwsig[ik - 1];
    wnmeanl = wnmeanl + ebk * pwwn[ik - 1];
    emeanws = emeanws + eb2k;
    fmeanwsl = fmeanwsl + eb2k * pwsig[ik - 1];  // :319 reuses :316 (CSE)
  }
  emean = emeanl;
  fmean = fmeanl;
  fmean1 = fmean1l;
  wnmean = wnmeanl;
  fmeanws = fmeanwsl;

  // 3.  Add tail beyond discrete spectrum and get mean pars (:325-331).
  Real eband = eb[nk - 1] / f.dden(nk - 1);
  emean = emean + eband * p.fte;
  fmean = fmean + eband * p.ftf;
  fmean1 = fmean1 + eband * p.sstxftftail;
  wnmean = wnmean + eband * p.sstxftwn;
  eband = eb2[nk - 1] / f.dden(nk - 1);
  emeanws = emeanws + eband * p.fte;
  fmeanws = fmeanws + eband * p.sstxftftail;

  // 4.  Final processing (:336-350).
  fmean = kTpiInv * emean / max_r(eps, fmean);
  if (fmean1 < eps) {
    fmean1 = kTpiInv * f.sig(nk);
  } else {
    fmean1 = kTpiInv * dm::powf(max_r(eps, fmean1) / max_r(eps, emean),
                                   static_cast<Real>(1) / (static_cast<Real>(2.) * p.wwnmeanptail));
  }
  wnmean = dm::powf(max_r(eps, wnmean) / max_r(eps, emean),
                       static_cast<Real>(1) / p.wwnmeanp);
  if (fmeanws < eps || emeanws < eps) {
    fmeanws = kTpiInv * f.sig(nk);
  } else {
    fmeanws = kTpiInv * dm::powf(max_r(eps, fmeanws) / max_r(eps, emeanws),
                                    static_cast<Real>(1) / (static_cast<Real>(2.) * p.wwnmeanptail));
  }

  // 5.  Cd and z0 (:355-364), the #else branch of W3_FLX5.
  const Real tauw = Kokkos::sqrt(tauwx * tauwx + tauwy * tauwy);  // TAUWX**2: x*x at -O3
  calc_ustar(p, f, u, tauw, ustar, z0, charn);
  unz = max_r(static_cast<Real>(0.01), u);
  const Real r = ustar / unz;
  cd = r * r;  // (USTAR/UNZ)**2: one division, squared, at -O3
  usdir = udir;
}

/// Team-uniform argument packet for w3spr4_team, stored once in L0 team scratch so all
/// 4 call sites in w3srce_team_device pass one pointer instead of 26 per-thread arguments.
struct Spr4TeamArgs {
  const Real* a;
  const Real* cg;
  const Real* wn;
  const int* llws;
  Real* work;
  Real u, udir;
  const Real* tauwx;
  const Real* tauwy;
  Real *ustar, *usdir, *emean, *fmean, *fmean1, *wnmean, *amax, *cd, *z0, *charn, *fmeanws,
      *dlwmean;
};

namespace spr4_detail {

/// Single-thread epilogue of w3spr4_team, outlined on CUDA so its libm calls (atan2f, 3x powf,
/// calc_ustar) do not inflate register pressure in the parallel nk/elcs loops.
#if defined(__CUDACC__)
__noinline__
#endif
KOKKOS_FUNCTION inline void spr4_single_epilogue(const Params& p, const Fields& f,
                                          const Spr4TeamArgs& arg, const Real* sh_amax,
                                          const Real* sh_el) {
  const int nk = p.nk;
  const Real eps = static_cast<Real>(1.E-7);
  const Real* const cg = arg.cg;
  Real* const eb = arg.work;
  Real* const eb2 = arg.work + nk;
  const Real* const pwsig = arg.work + 2 * nk;
  const Real* const pwwn = arg.work + 3 * nk;
  const Real u = arg.u;
  Real ustar = max_r(static_cast<Real>(0.0001), *arg.ustar);
  Real amaxl = 0;
  for (int ik = 0; ik < nk; ++ik) amaxl = max_r(amaxl, sh_amax[ik]);
  *arg.amax = amaxl;
  *arg.dlwmean = dm::atan2f(sh_el[1], sh_el[0]);

  Real emeanl = 0, emeanws = 0, fmeanl = 0, fmean1l = 0, wnmeanl = 0, fmeanwsl = 0;
  for (int ik = 1; ik <= nk; ++ik) {
    const Real ebk = eb[ik - 1] * f.dden(ik - 1) / cg[ik - 1];
    const Real eb2k = eb2[ik - 1] * f.dden(ik - 1) / cg[ik - 1];
    eb[ik - 1] = ebk;
    eb2[ik - 1] = eb2k;
    emeanl = emeanl + ebk;
    fmeanl = fmeanl + ebk / f.sig(ik);
    fmean1l = fmean1l + ebk * pwsig[ik - 1];
    wnmeanl = wnmeanl + ebk * pwwn[ik - 1];
    emeanws = emeanws + eb2k;
    fmeanwsl = fmeanwsl + eb2k * pwsig[ik - 1];
  }
  Real eband = eb[nk - 1] / f.dden(nk - 1);
  Real emean = emeanl + eband * p.fte;
  Real fmean = fmeanl + eband * p.ftf;
  Real fmean1 = fmean1l + eband * p.sstxftftail;
  Real wnmean = wnmeanl + eband * p.sstxftwn;
  eband = eb2[nk - 1] / f.dden(nk - 1);
  emeanws = emeanws + eband * p.fte;
  Real fmeanws = fmeanwsl + eband * p.sstxftftail;

  fmean = kTpiInv * emean / max_r(eps, fmean);
  if (fmean1 < eps) {
    fmean1 = kTpiInv * f.sig(nk);
  } else {
    fmean1 = kTpiInv * dm::powf(max_r(eps, fmean1) / max_r(eps, emean),
                                static_cast<Real>(1) / (static_cast<Real>(2.) * p.wwnmeanptail));
  }
  wnmean = dm::powf(max_r(eps, wnmean) / max_r(eps, emean), static_cast<Real>(1) / p.wwnmeanp);
  if (fmeanws < eps || emeanws < eps) {
    fmeanws = kTpiInv * f.sig(nk);
  } else {
    fmeanws = kTpiInv * dm::powf(max_r(eps, fmeanws) / max_r(eps, emeanws),
                                 static_cast<Real>(1) / (static_cast<Real>(2.) * p.wwnmeanptail));
  }
  const Real tauwx = *arg.tauwx;
  const Real tauwy = *arg.tauwy;
  const Real tauw = Kokkos::sqrt(tauwx * tauwx + tauwy * tauwy);
  Real z0 = *arg.z0;
  Real charn = *arg.charn;
  calc_ustar(p, f, u, tauw, ustar, z0, charn);
  const Real unz = max_r(static_cast<Real>(0.01), u);
  const Real r = ustar / unz;
  *arg.ustar = ustar;
  *arg.usdir = arg.udir;
  *arg.emean = emean;
  *arg.fmean = fmean;
  *arg.fmean1 = fmean1;
  *arg.wnmean = wnmean;
  *arg.cd = r * r;
  *arg.z0 = z0;
  *arg.charn = charn;
  *arg.fmeanws = fmeanws;
}

}  // namespace spr4_detail

/// Team-parallel W3SPR4 for CUDA: distributes the NK independent powf evaluations and per-IK
/// directional sums across team threads while keeping the cross-IK sums (elcs, elsn, amax,
/// emean, fmean, fmean1, wnmean, fmeanws) in the exact Fortran (IK, ITH) and IK order.
/// `sh` is level-0 team scratch of length at least 2*NK + 2*NTH + 4 (e.g. snl1 scratch ue).
template <class TeamMember>
#if defined(__CUDACC__)
__noinline__
#endif
KOKKOS_FUNCTION void w3spr4_team(const TeamMember& team, const Params& p, const Fields& f,
                                 const Spr4TeamArgs& arg, Real* sh) {
  const int nk = p.nk;
  const int nth = p.nth;
  const Real* const a = arg.a;
  const Real* const cg = arg.cg;
  const Real* const wn = arg.wn;
  const int* const llws = arg.llws;
  Real* const eb = arg.work;
  Real* const eb2 = arg.work + nk;
  Real* const pwsig = arg.work + 2 * nk;
  Real* const pwwn = arg.work + 3 * nk;
  Real* const sh_sigfac = sh;
  Real* const sh_amax = sh + nk;
  Real* const sh_ecos = sh + 2 * nk;
  Real* const sh_esin = sh + 2 * nk + nth;
  Real* const sh_el = sh + 2 * nk + 2 * nth;
  const Real two_wtail = static_cast<Real>(2.) * p.wwnmeanptail;

  Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nth), [&](const int ith) {
    sh_ecos[ith] = f.ecos(ith);
    sh_esin[ith] = f.esin(ith);
  });
  Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nk), [&](const int l) {
    const int ik = l + 1;
    sh_sigfac[l] = dm::powf(f.sig(ik), p.ssdsc[11]) * f.dden(l) / cg[l];
    pwsig[l] = mvec_powf_lane(l, nk, f.sig(ik), two_wtail);
    pwwn[l] = mvec_powf_lane(l, nk, wn[l], p.wwnmeanp);
    Real ebk = 0;
    Real eb2k = 0;
    Real amaxk = 0;
    const int base = l * nth;
    for (int ith = 0; ith < nth; ++ith) {
      const Real aa = a[base + ith];
      ebk = ebk + aa;
      if (llws[base + ith] != 0) eb2k = eb2k + aa;
      amaxk = max_r(amaxk, aa);
    }
    eb[l] = ebk;
    eb2[l] = eb2k;
    sh_amax[l] = amaxk;
  });
  team.team_barrier();

  // Fold elcs and elsn concurrently on two independent warps (CUDA: tid 0 and tid 32 when
  // team_size >= 64; host: tid 0 and tid 1) in exact (IK, ITH) order. Single-warp teams fuse
  // both sums on tid 0 to avoid intra-warp serialization and read a[] once.
#if defined(__CUDA_ARCH__)
  constexpr int kSecondLane = 32;
#else
  constexpr int kSecondLane = 1;
#endif
  if (team.team_size() > kSecondLane) {
    const int tid = team.team_rank();
    if (tid == 0) {
      Real elcs = 0;
      for (int ik = 0; ik < nk; ++ik) {
        const Real sigfac = sh_sigfac[ik];
        const int base = ik * nth;
        for (int ith = 0; ith < nth; ++ith) elcs = elcs + a[base + ith] * sh_ecos[ith] * sigfac;
      }
      sh_el[0] = elcs;
    } else if (tid == kSecondLane) {
      Real elsn = 0;
      for (int ik = 0; ik < nk; ++ik) {
        const Real sigfac = sh_sigfac[ik];
        const int base = ik * nth;
        for (int ith = 0; ith < nth; ++ith) elsn = elsn + a[base + ith] * sh_esin[ith] * sigfac;
      }
      sh_el[1] = elsn;
    }
    team.team_barrier();
  } else {
    Kokkos::single(Kokkos::PerTeam(team), [&]() {
      Real elcs = 0, elsn = 0;
      for (int ik = 0; ik < nk; ++ik) {
        const Real sigfac = sh_sigfac[ik];
        const int base = ik * nth;
        for (int ith = 0; ith < nth; ++ith) {
          const Real aa = a[base + ith];
          elcs = elcs + aa * sh_ecos[ith] * sigfac;
          elsn = elsn + aa * sh_esin[ith] * sigfac;
        }
      }
      sh_el[0] = elcs;
      sh_el[1] = elsn;
    });
    team.team_barrier();
  }

  Kokkos::single(Kokkos::PerTeam(team),
                 [&]() { spr4_detail::spr4_single_epilogue(p, f, arg, sh_amax, sh_el); });
  team.team_barrier();
}

}  // namespace ww::st4
