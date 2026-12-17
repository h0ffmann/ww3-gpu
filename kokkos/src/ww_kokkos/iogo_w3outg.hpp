// kokkos/src/ww_kokkos/iogo_w3outg.hpp
// W3OUTG: the gridded output parameters of every local sea point from its action spectrum A:
// Hs, mean periods and wavelength, mean and peak frequency and direction, directional spread,
// near-bottom orbital amplitude and velocity, radiation stresses, Stokes drift and transport, mean
// square slopes, the second-order microseism pressure source, the space-time extremes, and the
// copy of the partition table into the partition fields. Phase 1, translated, not regtested.
// WW3 heritage: WW3/model/src/w3iogomd.F90:1201-2380 at h0ffmann/WW3 8e433f99; author H. L. Tolman
// and the authors of its history block. Evidence: kokkos/port_report/W3OUTG_KOKKOS.md.
// SPDX-FileCopyrightText: 2009 National Weather Service (NWS), National Oceanic and Atmospheric Administration
// SPDX-License-Identifier: LGPL-3.0-or-later
//
// Ported: every statement switches/switch_lab_shrd and switch_lab_ompg compile (SHRD, with or
// without OMPG; no O8, O9, IG1, T, S): sections 1-4 and 6, the space-time extremes (:1694-1931)
// and the calls of :2347-2362, SKEWNESS through iogo_skewness.hpp. Not ported, by switch: the
// W3_IG1 HSIG (:1556-1558), the W3_O9 negative Hs (:1995-2003), the W3_O8 low-Hs filter
// (:2058-2068), the W3_T prints (:2219-2237, :2368-2375), W3_S STRACE. The W3_OMPG directives
// change no point's arithmetic, but they change two choices of the object, which W3OutgScalars::
// ompg selects: the libmvec split of :1733-1745 (thmp_sincos) and the MAXSS operand order of
// MAX(1E-20,AB) at :1678 and :1683.
// Not translated: CALC_U3STOKES (:4112-4341) and CALC_WBT (:4367-4607) are hooks the caller
// provides (W3OutgHooks); a requested hook that is missing aborts. CALC_WBTv2 of W3SNL5
// (snl5_calc_wbtv2.hpp) is a different routine (fixed BETA, no DMIN, another SIGP threshold).
// Locals whose value reaches no output are not computed: NKH (:1512-1513), FXPMC (:1388),
// ETMSSL and ETMSSCL (:1577-1589), ETUSCX and ETUSCY (:1617-1618), UBS (:1590, :1975),
// SCREST (:1809-1811).
#pragma once

#include <cstdint>

#include <Kokkos_Core.hpp>

#include "iogo_skewness.hpp"
#include "prop_params.hpp"
#include "libm_device.hpp"
#include "real.hpp"
#include "st4_libmvec.hpp"
#include "st4_params.hpp"

#if defined(WW_ST4_HAVE_LIBMVEC)
extern "C" __m128 _ZGVbN4v_sinf(__m128);
extern "C" __m128 _ZGVbN4v_cosf(__m128);
#endif

#if defined(WW_NATIVE_CUDA_PROP)
#include <stdexcept>
#endif
namespace ww::iogo {

namespace w3outg_detail {
using ww::prop::kDera;
using ww::st4::kDwat;
using ww::st4::kGrav;
using ww::st4::kPi;
using ww::st4::kRade;
using ww::st4::kTpi;
using ww::st4::kTpiInv;

// W3ODATMD PARAMETER NOGRP (w3odatmd.F90:330).
inline constexpr int kNogrp = 10;

// Products of PARAMETERs that gfortran folds, checked against the object's bits.
inline constexpr Real k04Tpi = static_cast<Real>(0.4) * kTpi;     // 0.4*TPI :1577
inline constexpr Real kTpi2 = kTpi * kTpi;                         // TPI**2 :1597
inline constexpr Real kGrav2 = kGrav * kGrav;                      // GRAV**2 :1616
inline constexpr Real kRadeHalf = kRade * static_cast<Real>(0.5);  // RADE*0.5 :1682
inline constexpr Real kRade001 = static_cast<Real>(0.01) * kRade;  // 0.01*RADE :2010
inline constexpr Real kDwatGrav = kDwat * kGrav;                   // DWAT*GRAV :2038
inline constexpr Real kSqrtTpi = 0x1.40d932p+1f;                   // SQRT(TPI) :1836
inline constexpr Real kSqrt6 = 0x1.3988e2p+1f;                     // SQRT(6.) :1883
inline constexpr Real kPiSqrt6 = kPi / kSqrt6;                     // PI/SQRT(6.) :1914
static_assert(k04Tpi == 2.51327419281005859375f);
static_assert(kTpi2 == 3.9478420257568359375e+1f);
static_assert(kGrav2 == 9.615763092041015625e+1f);
static_assert(kRade == 5.72957763671875e+1f && kRadeHalf == 2.864788818359375e+1f);
static_assert(kRade001 == 5.729577541351318359375e-1f);
static_assert(kDwatGrav == 9.806e+3f);
static_assert(kSqrtTpi == 2.5066282749176025390625f && kSqrt6 == 2.4494898319244384765625f);
static_assert(kPiSqrt6 == 1.28254985809326171875f);
static_assert(kDera == 1.745329238474369049072265625e-2f);

/// MAX/MIN of two REALs as the object computes them: maxss (minss) with `a` the destination, so a
/// NaN or a tie of signed zeros gives `b`. Each call site passes the object's operand order.
KOKKOS_INLINE_FUNCTION Real gt_sel(Real a, Real b) { return a > b ? a : b; }
KOKKOS_INLINE_FUNCTION Real lt_sel(Real a, Real b) { return a < b ? a : b; }

/// Read-only global load: routes through the CUDA read-only data cache (__ldg) on device.
template <class T>
KOKKOS_INLINE_FUNCTION T ld_ro(const T* p) {
#if defined(__CUDA_ARCH__)
  return __ldg(p);
#else
  return *p;
#endif
}

// Keep heavy software glibc device math out-of-line on CUDA so 5x atan2f + 2x sincosf + 2x sinhf
// + coshf do not duplicate their register/stack footprints inside the main W3OUTG kernel.
#if defined(__CUDA_ARCH__)
__device__ __noinline__ inline Real outg_atan2f(Real y, Real x) { return dm::dev::atan2f(y, x); }
__device__ __noinline__ inline void outg_sincosf(Real x, Real& s, Real& c) { dm::dev::sincosf(x, &s, &c); }
__device__ __noinline__ inline Real outg_sinhf(Real x) { return dm::dev::sinhf(x); }
__device__ __noinline__ inline Real outg_coshf(Real x) { return dm::dev::coshf(x); }
#else
KOKKOS_INLINE_FUNCTION Real outg_atan2f(Real y, Real x) { return dm::atan2f(y, x); }
KOKKOS_INLINE_FUNCTION void outg_sincosf(Real x, Real& s, Real& c) { dm::sincosf(x, s, c); }
KOKKOS_INLINE_FUNCTION Real outg_sinhf(Real x) { return dm::sinhf(x); }
KOKKOS_INLINE_FUNCTION Real outg_coshf(Real x) { return dm::coshf(x); }
#endif

/// SIN/COS(THMP(JSEA)) of :1733-1745. Under switch_lab_shrd the object vectorises that JSEA loop
/// by fours with _ZGVbN4v_sinf/_ZGVbN4v_cosf when NSEAL >= 4, for JSEA <= 4*(NSEAL/4), and calls
/// the scalar sincosf for the rest; `lane` says which. A lane's result depends on its own input
/// only, so the value is broadcast to the four lanes. Under switch_lab_ompg the loop is the body
/// of an !$OMP PARALLEL DO (_omp_fn.2 of the object), which calls the scalar sincosf for every
/// point (no _ZGV symbol in the object): the caller passes lane = false.
KOKKOS_INLINE_FUNCTION void thmp_sincos(Real x, bool lane, Real& s, Real& c) {
  (void)lane;
  bool done = false;
#if defined(WW_ST4_HAVE_LIBMVEC)
  KOKKOS_IF_ON_HOST((if (lane) {
    alignas(16) float rs[4], rc[4];
    _mm_store_ps(rs, _ZGVbN4v_sinf(_mm_set1_ps(x)));
    _mm_store_ps(rc, _ZGVbN4v_cosf(_mm_set1_ps(x)));
    s = rs[0];
    c = rc[0];
    done = true;
  }))
  KOKKOS_IF_ON_DEVICE((if (lane) {
    s = dm::dev::mvec_sinf(x);
    c = dm::dev::mvec_cosf(x);
    done = true;
  }))
#endif
  if (!done) {
    KOKKOS_IF_ON_HOST((s = Kokkos::sin(x); c = Kokkos::cos(x);))
    KOKKOS_IF_ON_DEVICE((dm::dev::sincosf(x, &s, &c);))
  }
}
}  // namespace w3outg_detail

/// The scalars W3OUTG reads (W3GDATMD, W3ODATMD, CONSTANTS' UNDEF).
struct W3OutgScalars {
  int nk;        ///< NK
  int nth;       ///< NTH
  int nseal;     ///< NSEAL, this rank's local sea points
  int iaproc;    ///< IAPROC in INIT_GET_ISEA; 1 under W3_SHRD
  int naproc;    ///< NAPROC in INIT_GET_ISEA; 1 under W3_SHRD
  int noswll;    ///< NOSWLL
  Real dth;      ///< DTH
  Real xfr;      ///< XFR
  Real fte;      ///< FTE
  Real ftwl;     ///< FTWL
  Real fttr;     ///< FTTR
  Real undef;    ///< UNDEF, a variable of CONSTANTS (constants.F90:85), not a PARAMETER
  Real stexu;    ///< STEXU
  Real steyu;    ///< STEYU
  Real stedu;    ///< STEDU
  Real wscut;    ///< WSCUT
  int p2msf2;    ///< P2MSF(2)
  int p2msf3;    ///< P2MSF(3)
  int e3df2[5];  ///< E3DF(2,1:5)
  int e3df3[5];  ///< E3DF(3,1:5)
  bool ompg;     ///< WW3 built with W3_OMPG: the object's choices of thmp_sincos and of :1678, :1683
};

/// The flags of the argument list and of W3ODATMD, on the host. flogrd and flogr2 are
/// FLOGRD(NOGRP,NGRPP) and FLOGR2(NOGRP,NGRPP), LOGICAL(4), column-major; true is nonzero.
struct W3OutgFlags {
  bool flpart;
  bool floutg;
  bool floutg2;
  const std::int32_t* flogrd;
  const std::int32_t* flogr2;
};

/// The routines W3OUTG calls that are not translated here. They run on the host after a fence, in
/// the Fortran's order: CALC_U3STOKES(A,1) if FLOLOC(6,8) (:2347-2349), CALC_U3STOKES(A,2) if
/// FLOLOC(6,12) (:2351-2353), SKEWNESS (translated, :2355-2357), CALC_WBT(A) if FLOLOC(2,17)
/// (:2362). A null hook whose flag is set aborts.
struct W3OutgHooks {
  void (*calc_u3stokes)(void* ctx, int uss_switch) = nullptr;
  void (*calc_wbt)(void* ctx) = nullptr;
  void* ctx = nullptr;
};

/// The arrays. Each view is the Fortran array with index 0 at its lower bound, LayoutLeft:
///   a           A(NTH,NK,0:NSEAL)              a(ith-1, ik-1, jsea)
///   cg, wn      CG, WN(0:NK+1,0:NSEA)          cg(ik, isea)
///   dw          DW(0:NSEA)                     dw(isea)
///   sig         SIG(0:NK+1)                    sig(ik)
///   dden, dsii  DDEN, DSII(NK)                 dsii(ik-1)
///   ecos, esin, ec2, es2, esc                  ecos(ith-1)
///   mapsf       MAPSF(NSEA,3); mapsta MAPSTA(NY,NX)
///   icprt       ICPRT(NSEALM+1,2); dtprt DTPRT(DIMP,:)
///   ebd         work, the local EBD(NK,NSEAL)  ebd(ik-1, jsea-1)
///   1-D fields  (NSEALM), field(jsea-1); all of the same extent
///   ef .. sth2m EF..STH2M(NSEALM,E3DF(2,k):E3DF(3,k)), ef(jsea-1, ik-E3DF(2,1))
///   p2sms       P2SMS(NSEALM,P2MSF(2):P2MSF(3)), p2sms(jsea-1, ik-P2MSF(2))
///   phs .. pep  P*(NSEALM,0:NOSWLL), phs(jsea-1, j); pwst, pnr (NSEALM)
///   skew, embia1, embia2 (NSEALM); fac0..fac3 SECONDHH's FAC0..FAC3 for NKHF = NK+13, which the
///   Fortran SKEWNESS rebuilds on every call (iogo_skewness.hpp); skw_* its work, one column per
///   point: skw_f2 (NTH*NKHF, NSEAL), skw_sighf, skw_dfimhf, skw_fak (NKHF, NSEAL).
template <class ExecSpace>
struct W3OutgArgs {
  using mem = typename ExecSpace::memory_space;
  template <class T>
  using V1 = Kokkos::View<T*, Kokkos::LayoutLeft, mem>;
  template <class T>
  using V2 = Kokkos::View<T**, Kokkos::LayoutLeft, mem>;
  template <class T>
  using V3 = Kokkos::View<T***, Kokkos::LayoutLeft, mem>;

  V3<const Real> a;
  V2<const Real> cg, wn;
  V1<const Real> dw, sig, dden, dsii, ecos, esin, ec2, es2, esc;
  V2<const int> mapsf, mapsta, icprt;
  V2<const Real> dtprt;

  V2<Real> ebd;

  V1<Real> hs, wlm, t02, t0m1, t01, fp0, thm, ths, thp0, hsig, qkk, qp, wbt;
  V1<Real> stmaxe, stmaxd, hcmaxe, hmaxe, hcmaxd, hmaxd;
  V1<Real> aba, abd, uba, ubd, sxx, syy, sxy, ussx, ussy, tusx, tusy;
  V1<Real> mssx, mssy, mssd, mscx, mscy, mscd, prms, tpms, bhd, cge;
  V2<Real> ef, th1m, sth1m, th2m, sth2m, p2sms;

  V2<Real> phs, ptp, plp, pdir, psi, pws, pthp0, pqp, ppe, pgw, psw, ptm1, pt1, pt2, pep;
  V1<Real> pwst, pnr;

  V1<Real> skew, embia1, embia2;
  V1<const Real> fac0, fac1, fac2, fac3;
  V2<Real> skw_f2, skw_sighf, skw_dfimhf, skw_fak;
};

/// The FLOLOC entries the point kernel tests, and the space-time test of :1695-1696.
struct W3OutgLoc {
  bool f3[5];  ///< FLOLOC(3,1:5): EF, TH1M, STH1M, TH2M, STH2M
  bool f69;    ///< FLOLOC(6,9): P2SMS
  bool ste;    ///< (STEXU > 0 .AND. STEYU > 0) .OR. STEDU > 0
};

namespace w3outg_detail {

/// Lean POD pointer pack for the core W3OUTG kernel (avoids copying 91 Kokkos::Views into CUDA
/// constant memory and eliminates per-launch View reference-count atomics).
struct OutgCorePtrs {
  const Real* a;
  const Real* cg;
  const Real* wn;
  const Real* dw;
  const Real* sig;
  const Real* dden;
  const Real* dsii;
  const Real* ecos;
  const Real* esin;
  const Real* ec2;
  const Real* es2;
  const Real* esc;
  const int* mapsf;
  const int* mapsta;
  std::size_t a_s1, a_s2;
  std::size_t cg_s1, wn_s1, mapsf_s1, mapsta_s1, ebd_s1;
  Real* ebd;

  Real *hs, *wlm, *t02, *t0m1, *t01, *fp0, *thm, *ths, *thp0, *hsig, *qkk, *qp, *wbt;
  Real *stmaxe, *stmaxd, *hcmaxe, *hmaxe, *hcmaxd, *hmaxd;
  Real *aba, *abd, *uba, *ubd, *sxx, *syy, *sxy, *ussx, *ussy, *tusx, *tusy;
  Real *mssx, *mssy, *mssd, *mscx, *mscy, *mscd, *prms, *tpms, *bhd, *cge;
};

struct OutgOptPtrs {
  Real *ef, *th1m, *sth1m, *th2m, *sth2m, *p2sms;
  std::size_t ef_s1, th1m_s1, sth1m_s1, th2m_s1, sth2m_s1, p2sms_s1;
};

struct OutgPartPtrs {
  const int* mapsf;
  const int* mapsta;
  const int* icprt;
  const Real* dtprt;
  std::size_t mapsf_s1, mapsta_s1, icprt_s1, dtprt_s1;
  Real* p2d[15];
  std::size_t p2d_s1[15];
  Real* pwst;
  Real* pnr;
};

struct OutgSkwPtrs {
  const Real* a;
  const Real* cg;
  const Real* sig;
  const Real* ecos;
  const Real* esin;
  const Real* fac0;
  const Real* fac1;
  const Real* fac2;
  const Real* fac3;
  std::size_t a_s2, cg_s1, f2_s1, sighf_s1, dfimhf_s1, fak_s1;
  Real* skew;
  Real* embia1;
  Real* embia2;
  Real* skw_f2;
  Real* skw_sighf;
  Real* skw_dfimhf;
  Real* skw_fak;
};

template <class ExecSpace>
inline OutgCorePtrs make_core_ptrs(const W3OutgArgs<ExecSpace>& g) {
  OutgCorePtrs p{};
  p.a = g.a.data();
  p.cg = g.cg.data();
  p.wn = g.wn.data();
  p.dw = g.dw.data();
  p.sig = g.sig.data();
  p.dden = g.dden.data();
  p.dsii = g.dsii.data();
  p.ecos = g.ecos.data();
  p.esin = g.esin.data();
  p.ec2 = g.ec2.data();
  p.es2 = g.es2.data();
  p.esc = g.esc.data();
  p.mapsf = g.mapsf.data();
  p.mapsta = g.mapsta.data();
  p.a_s1 = g.a.stride(1);
  p.a_s2 = g.a.stride(2);
  p.cg_s1 = g.cg.stride(1);
  p.wn_s1 = g.wn.stride(1);
  p.mapsf_s1 = g.mapsf.stride(1);
  p.mapsta_s1 = g.mapsta.stride(1);
  p.ebd_s1 = g.ebd.stride(1);
  p.ebd = g.ebd.data();
  p.hs = g.hs.data(); p.wlm = g.wlm.data(); p.t02 = g.t02.data(); p.t0m1 = g.t0m1.data();
  p.t01 = g.t01.data(); p.fp0 = g.fp0.data(); p.thm = g.thm.data(); p.ths = g.ths.data();
  p.thp0 = g.thp0.data(); p.hsig = g.hsig.data(); p.qkk = g.qkk.data(); p.qp = g.qp.data();
  p.wbt = g.wbt.data();
  p.stmaxe = g.stmaxe.data(); p.stmaxd = g.stmaxd.data(); p.hcmaxe = g.hcmaxe.data();
  p.hmaxe = g.hmaxe.data(); p.hcmaxd = g.hcmaxd.data(); p.hmaxd = g.hmaxd.data();
  p.aba = g.aba.data(); p.abd = g.abd.data(); p.uba = g.uba.data(); p.ubd = g.ubd.data();
  p.sxx = g.sxx.data(); p.syy = g.syy.data(); p.sxy = g.sxy.data();
  p.ussx = g.ussx.data(); p.ussy = g.ussy.data(); p.tusx = g.tusx.data(); p.tusy = g.tusy.data();
  p.mssx = g.mssx.data(); p.mssy = g.mssy.data(); p.mssd = g.mssd.data();
  p.mscx = g.mscx.data(); p.mscy = g.mscy.data(); p.mscd = g.mscd.data();
  p.prms = g.prms.data(); p.tpms = g.tpms.data(); p.bhd = g.bhd.data(); p.cge = g.cge.data();
  return p;
}

template <class ExecSpace>
inline OutgOptPtrs make_opt_ptrs(const W3OutgArgs<ExecSpace>& g) {
  OutgOptPtrs o{};
  o.ef = g.ef.data(); o.ef_s1 = g.ef.stride(1);
  o.th1m = g.th1m.data(); o.th1m_s1 = g.th1m.stride(1);
  o.sth1m = g.sth1m.data(); o.sth1m_s1 = g.sth1m.stride(1);
  o.th2m = g.th2m.data(); o.th2m_s1 = g.th2m.stride(1);
  o.sth2m = g.sth2m.data(); o.sth2m_s1 = g.sth2m.stride(1);
  o.p2sms = g.p2sms.data(); o.p2sms_s1 = g.p2sms.stride(1);
  return o;
}

template <class ExecSpace>
inline OutgPartPtrs make_part_ptrs(const W3OutgArgs<ExecSpace>& g) {
  OutgPartPtrs p{};
  p.mapsf = g.mapsf.data(); p.mapsf_s1 = g.mapsf.stride(1);
  p.mapsta = g.mapsta.data(); p.mapsta_s1 = g.mapsta.stride(1);
  p.icprt = g.icprt.data(); p.icprt_s1 = g.icprt.stride(1);
  p.dtprt = g.dtprt.data(); p.dtprt_s1 = g.dtprt.stride(1);
  const decltype(&g.phs) v[15] = {&g.phs, &g.ptp, &g.plp, &g.pdir, &g.psi,
                                  &g.pws, &g.pthp0, &g.psw, &g.ppe, &g.pqp,
                                  &g.pgw, &g.ptm1, &g.pt1, &g.pt2, &g.pep};
  for (int k = 0; k < 15; ++k) {
    p.p2d[k] = v[k]->data();
    p.p2d_s1[k] = v[k]->stride(1);
  }
  p.pwst = g.pwst.data();
  p.pnr = g.pnr.data();
  return p;
}

template <class ExecSpace>
inline OutgSkwPtrs make_skw_ptrs(const W3OutgArgs<ExecSpace>& g) {
  OutgSkwPtrs p{};
  p.a = g.a.data(); p.a_s2 = g.a.stride(2);
  p.cg = g.cg.data(); p.cg_s1 = g.cg.stride(1);
  p.sig = g.sig.data();
  p.ecos = g.ecos.data(); p.esin = g.esin.data();
  p.fac0 = g.fac0.data(); p.fac1 = g.fac1.data(); p.fac2 = g.fac2.data(); p.fac3 = g.fac3.data();
  p.skew = g.skew.data(); p.embia1 = g.embia1.data(); p.embia2 = g.embia2.data();
  p.skw_f2 = g.skw_f2.data(); p.f2_s1 = g.skw_f2.stride(1);
  p.skw_sighf = g.skw_sighf.data(); p.sighf_s1 = g.skw_sighf.stride(1);
  p.skw_dfimhf = g.skw_dfimhf.data(); p.dfimhf_s1 = g.skw_dfimhf.stride(1);
  p.skw_fak = g.skw_fak.data(); p.fak_s1 = g.skw_fak.stride(1);
  return p;
}

/// Tail initialisation of section 1 (:1394-1481) for padding indices j >= s.nseal.
KOKKOS_INLINE_FUNCTION void w3outg_init_tail(const OutgCorePtrs& p, Real undef, int j) {
  const Real z = static_cast<Real>(0.);
  p.aba[j] = z; p.abd[j] = z; p.uba[j] = z; p.ubd[j] = z;
  p.sxx[j] = z; p.syy[j] = z; p.sxy[j] = z;
  p.ussx[j] = z; p.ussy[j] = z; p.tusx[j] = z; p.tusy[j] = z;
  p.mssx[j] = z; p.mssy[j] = z; p.mssd[j] = z; p.mscx[j] = z; p.mscy[j] = z; p.mscd[j] = z;
  p.prms[j] = z; p.tpms[j] = z; p.bhd[j] = z;
  p.hs[j] = undef; p.wlm[j] = undef; p.t0m1[j] = undef; p.t01[j] = undef; p.t02[j] = undef;
  p.fp0[j] = undef; p.thm[j] = undef; p.ths[j] = undef; p.thp0[j] = undef; p.hsig[j] = undef;
  p.qkk[j] = undef; p.stmaxe[j] = undef; p.stmaxd[j] = undef; p.hcmaxe[j] = undef;
  p.hmaxe[j] = undef; p.hcmaxd[j] = undef; p.hmaxd[j] = undef; p.qp[j] = undef; p.wbt[j] = undef;
}

/// Core point kernel for sections 2-4 (plus fused section 1 init when kInitUndef is true).
/// Compile-time specialization on kSte and kHasOpt removes dead STE/3-D code and its device libm
/// stack/register footprint from the common path while keeping identical arithmetic and bits.
template <bool kSte, bool kHasOpt, bool kInitUndef>
KOKKOS_INLINE_FUNCTION void w3outg_point_impl(const OutgCorePtrs& p, const OutgOptPtrs& opt,
                                              const W3OutgScalars& s, const W3OutgLoc& l,
                                              int jsea) {
  const Real zero = static_cast<Real>(0.);
  const Real half = static_cast<Real>(0.5);
  const Real one = static_cast<Real>(1.);
  const Real two = static_cast<Real>(2.);
  const Real k1em7 = static_cast<Real>(1.E-7);
  const Real undef = s.undef;
  const int nk = s.nk;
  const int nth = s.nth;
  const int nth_half = nth / 2;
  const int j0 = jsea - 1;
  const int isea = s.iaproc + j0 * s.naproc;  // INIT_GET_ISEA (w3parall.F90:1484-1488)
  const int ix = ld_ro(p.mapsf + static_cast<std::size_t>(isea - 1));
  const int iy = ld_ro(p.mapsf + static_cast<std::size_t>(isea - 1) + p.mapsf_s1);
  const bool sea = ld_ro(p.mapsta + static_cast<std::size_t>(iy - 1) +
                         static_cast<std::size_t>(ix - 1) * p.mapsta_s1) > 0;
  const Real dw_isea = ld_ro(p.dw + isea);
  const Real* const a_jsea = p.a + static_cast<std::size_t>(jsea) * p.a_s2;
  const Real* const cg_isea = p.cg + static_cast<std::size_t>(isea) * p.cg_s1;
  const Real* const wn_isea = p.wn + static_cast<std::size_t>(isea) * p.wn_s1;
  Real* const ebd_j0 = p.ebd + static_cast<std::size_t>(j0) * p.ebd_s1;

  // 1. (:1392-1481), this point's share.
  Real et = zero, et02 = zero, ewn = zero, etr = zero, et1 = zero, eet1 = zero;
  Real etx = zero, ety = zero, etxx = zero, etyy = zero, etxy = zero;
  Real abr = zero, aba = zero, abd = zero, ubr = zero, uba = zero, ubd = zero;
  Real sxx = zero, syy = zero, sxy = zero, ussx = zero, ussy = zero, tusx = zero, tusy = zero;
  Real prms = zero, tpms = zero, ettpmm = zero;
  Real etf = zero, qk2 = zero, bhd = zero;
  // The band sums of 2.a; section 3 and the IK=NK msc block read those of IK = NK.
  Real ab = zero, abx = zero, aby = zero, abx2 = zero, aby2 = zero;
  Real abxx = zero, abyy = zero, abxy = zero, abyx = zero;
  const bool need_ab2 = kHasOpt && (l.f3[3] || l.f3[4]);

  // 2. (:1485-1692)
  for (int ik = 1; ik <= nk; ++ik) {
    ab = zero; abx = zero; aby = zero; abx2 = zero; aby2 = zero;
    abxx = zero; abyy = zero; abxy = zero; abyx = zero;
    Real ab2x = zero, ab2y = zero, abst = zero, qk1 = zero;
    const Real cgk = ld_ro(cg_isea + ik);
    const Real wnk = ld_ro(wn_isea + ik);
    const Real sigk = ld_ro(p.sig + ik);
    const Real factor_ab = gt_sel(cgk / sigk * wnk, half);  // :1530, invariant in ith
    const Real* const a_ik = a_jsea + static_cast<std::size_t>(ik - 1) * p.a_s1;

    // 2.b (:1505-1541), split at nth/2 to remove the inner-loop branch while keeping ith = 1..nth order.
    for (int ith0 = 0; ith0 < nth_half; ++ith0) {
      const Real aj = ld_ro(a_ik + ith0);
      const Real ec = ld_ro(p.ecos + ith0);
      const Real es = ld_ro(p.esin + ith0);
      const Real ec2v = ld_ro(p.ec2 + ith0);
      const Real es2v = ld_ro(p.es2 + ith0);
      const Real escv = ld_ro(p.esc + ith0);
      ab = ab + aj;
      abx = abx + aj * ec;
      aby = aby + aj * es;
      abx2 = abx2 + aj * ec2v;
      aby2 = aby2 + aj * es2v;
      if constexpr (kHasOpt) {
        if (need_ab2) {
          ab2x = ab2x + aj * (two * ec2v - one);
          ab2y = ab2y + aj * (two * escv);
        }
      }
      abyx = abyx + aj * escv;
      const Real ah = ld_ro(a_ik + ith0 + nth_half);
      abst = abst + aj * ah;
      const Real q = aj + ah;
      qk1 = qk1 + q * q;
      abxx = abxx + ((one + ec2v) * factor_ab - half) * aj;
      abyy = abyy + ((one + es2v) * factor_ab - half) * aj;
      abxy = abxy + escv * factor_ab * aj;
    }
    for (int ith0 = nth_half; ith0 < nth; ++ith0) {
      const Real aj = ld_ro(a_ik + ith0);
      const Real ec = ld_ro(p.ecos + ith0);
      const Real es = ld_ro(p.esin + ith0);
      const Real ec2v = ld_ro(p.ec2 + ith0);
      const Real es2v = ld_ro(p.es2 + ith0);
      const Real escv = ld_ro(p.esc + ith0);
      ab = ab + aj;
      abx = abx + aj * ec;
      aby = aby + aj * es;
      abx2 = abx2 + aj * ec2v;
      aby2 = aby2 + aj * es2v;
      if constexpr (kHasOpt) {
        if (need_ab2) {
          ab2x = ab2x + aj * (two * ec2v - one);
          ab2y = ab2y + aj * (two * escv);
        }
      }
      abyx = abyx + aj * escv;
      abxx = abxx + ((one + ec2v) * factor_ab - half) * aj;
      abyy = abyy + ((one + es2v) * factor_ab - half) * aj;
      abxy = abxy + escv * factor_ab * aj;
    }

    // 2.c (:1551-1686)
    const Real dsik = ld_ro(p.dsii + (ik - 1));
    const Real factor = ld_ro(p.dden + (ik - 1)) / cgk;
    Real ebd = ab * factor;
    et = et + ebd;
    etf = etf + ebd * cgk;
    ewn = ewn + ebd / wnk;
    etr = etr + ebd / sigk;
    et1 = et1 + ebd * sigk;
    eet1 = eet1 + ebd * ebd * sigk / dsik;
    et02 = et02 + ebd * (sigk * sigk);
    etx = etx + abx * factor;
    ety = ety + aby * factor;
    tusx = tusx + abx * factor * kGrav * wnk / sigk;
    tusy = tusy + aby * factor * kGrav * wnk / sigk;
    const Real wn2 = wnk * wnk;
    etxx = etxx + abx2 * factor * wn2;
    qk2 = qk2 + qk1 * factor * sigk / wnk;
    etyy = etyy + aby2 * factor * wn2;
    etxy = etxy + abyx * factor * wn2;

    const Real jac = kTpi * sigk / cgk;
    const Real factor2 = two * s.dth / kTpi2 * sigk * (jac * jac) * abst;  // :1597-1600
    prms = prms + factor2 * two * dsik;
    if constexpr (kHasOpt) {
      if (l.f69 && ik >= s.p2msf2 && ik <= s.p2msf3)
        opt.p2sms[static_cast<std::size_t>(j0) + static_cast<std::size_t>(ik - s.p2msf2) * opt.p2sms_s1] =
            factor2 * two * kTpi;
    }
    if (factor2 > ettpmm) {
      ettpmm = factor2;
      tpms = kTpi / sigk;
    }

    const Real kd = gt_sel(wnk * dw_isea, static_cast<Real>(0.001));  // :1639
    Real ussco;
    if (kd < static_cast<Real>(6.)) {
      const Real sh = outg_sinhf(kd);
      const Real fkd = factor / (sh * sh);
      abr = abr + ab * fkd;
      aba = aba + abx * fkd;
      abd = abd + aby * fkd;
      const Real sg2 = sigk * sigk;
      ubr = ubr + ab * sg2 * fkd;
      uba = uba + abx * sg2 * fkd;
      ubd = ubd + aby * sg2 * fkd;
      ussco = fkd * sigk * wnk * outg_coshf(two * kd);
      bhd = bhd + kGrav * wnk * ebd / outg_sinhf(two * kd);
    } else {
      ussco = factor * sigk * two * wnk;
    }

    abxx = gt_sel(abxx, zero) * factor;  // :1655, ABXX the destination
    abyy = gt_sel(zero, abyy) * factor;  // :1656, 0. the destination
    abxy = abxy * factor;
    sxx = sxx + abxx;
    syy = syy + abyy;
    sxy = sxy + abxy;
    ebd = ebd / dsik;
    ebd_j0[ik - 1] = ebd;

    ussx = ussx + abx * ussco;
    ussy = ussy + aby * ussco;

    if constexpr (kHasOpt) {
      if (l.f3[0] && ik >= s.e3df2[0] && ik <= s.e3df3[0])
        opt.ef[static_cast<std::size_t>(j0) + static_cast<std::size_t>(ik - s.e3df2[0]) * opt.ef_s1] =
            ebd * kTpi;
      if (l.f3[1] && ik >= s.e3df2[1] && ik <= s.e3df3[1])
        opt.th1m[static_cast<std::size_t>(j0) + static_cast<std::size_t>(ik - s.e3df2[1]) * opt.th1m_s1] =
            Kokkos::fmod(static_cast<Real>(630.) - kRade * outg_atan2f(aby, abx), static_cast<Real>(360.));
      // MAX(1E-20,AB) (:1678, :1683): the SHRD object keeps two copies of this loop, chosen by
      // FLOLOC(3,5), and the maxss destination differs between them: AB when it is set, 1E-20 when it
      // is not. The OMPG object (_omp_fn.1) computes M1 and M2 only under their FLOLOC test, with AB
      // the destination in both.
      const Real tiny = static_cast<Real>(1E-20);
      if (l.f3[2] && ik >= s.e3df2[2] && ik <= s.e3df3[2]) {
        const Real abm = (s.ompg || l.f3[4]) ? gt_sel(ab, tiny) : gt_sel(tiny, ab);
        const Real m1 = Kokkos::sqrt(abx * abx + aby * aby) / abm;
        opt.sth1m[static_cast<std::size_t>(j0) + static_cast<std::size_t>(ik - s.e3df2[2]) * opt.sth1m_s1] =
            Kokkos::sqrt(Kokkos::fabs(two * (one - m1))) * kRade;
      }
      if (l.f3[3] && ik >= s.e3df2[3] && ik <= s.e3df3[3])
        opt.th2m[static_cast<std::size_t>(j0) + static_cast<std::size_t>(ik - s.e3df2[3]) * opt.th2m_s1] =
            Kokkos::fmod(static_cast<Real>(270.) - kRadeHalf * outg_atan2f(ab2y, ab2x), static_cast<Real>(180.));
      if (l.f3[4] && ik >= s.e3df2[4] && ik <= s.e3df3[4]) {
        const Real abm = gt_sel(ab, tiny);  // l.f3[4] is true here
        const Real m2 = Kokkos::sqrt(ab2x * ab2x + ab2y * ab2y) / abm;
        opt.sth2m[static_cast<std::size_t>(j0) + static_cast<std::size_t>(ik - s.e3df2[4]) * opt.sth2m_s1] =
            Kokkos::sqrt(Kokkos::fabs(half * (one - m2))) * kRade;
      }
    }
  }

  // Store finished accumulators promptly to shorten register live ranges before sections 3-4.
  p.ussx[j0] = ussx;
  p.ussy[j0] = ussy;
  p.tusx[j0] = tusx;
  p.tusy[j0] = tusy;
  p.prms[j0] = prms;
  p.tpms[j0] = tpms;
  p.bhd[j0] = bhd;

  // :1615-1633 (IK == NK only, hoisted out of the IK loop to keep atan2f/sincosf out of it).
  const Real signk = ld_ro(p.sig + nk);
  const Real cgnk = ld_ro(cg_isea + nk);
  if (nk >= 1) {
    const Real dsink = ld_ro(p.dsii + (nk - 1));
    const Real facnk = ld_ro(p.dden + (nk - 1)) / cgnk;
    const Real s2 = signk * signk;
    const Real s5 = s2 * signk * s2;  // SIG**5 as gfortran's power tree: (x*x*x)*(x*x)
    const Real fac5 = s5 / kGrav2 / dsink;
    const Real ma = abx2 * facnk * fac5;
    const Real mc = aby2 * facnk * fac5;
    const Real mb = abyx * facnk * fac5;
    const Real mscd = half * outg_atan2f(two * mb, ma - mc);
    Real cs, sn;
    outg_sincosf(mscd, sn, cs);
    p.mscx[j0] = ma * (cs * cs) + two * mb * sn * cs + ma * (sn * sn);
    p.mscy[j0] = mc * (cs * cs) - two * mb * sn * cs + ma * (sn * sn);
    p.mscd[j0] = mscd;
  } else {
    p.mscx[j0] = zero;
    p.mscy[j0] = zero;
    p.mscd[j0] = zero;
  }

  // :2024-2035 (depends only on sea and abr..ubd; finalized early to free 6 registers).
  if (sea) {
    abr = Kokkos::sqrt(two * gt_sel(zero, abr));  // :2024, 0. the destination
    abd = (abr >= k1em7) ? outg_atan2f(abd, aba) : zero;
    aba = abr;
    ubr = Kokkos::sqrt(two * gt_sel(zero, ubr));  // :2031, 0. the destination
    ubd = (ubr >= k1em7) ? outg_atan2f(ubd, uba) : zero;
    uba = ubr;
  }
  p.aba[j0] = aba;
  p.abd[j0] = abd;
  p.uba[j0] = uba;
  p.ubd[j0] = ubd;

  // 3.a (:1948-1952), independent of STE and tail; computed early to free etxx, etyy, etxy.
  {
    const Real mssd = half * outg_atan2f(two * etxy, etxx - etyy);
    Real cs, sn;
    outg_sincosf(mssd, sn, cs);
    p.mssx[j0] = etxx * (cs * cs) + two * etxy * sn * cs + etyy * (sn * sn);
    p.mssy[j0] = etyy * (cs * cs) - two * etxy * sn * cs + etxx * (sn * sn);
    p.mssd[j0] = mssd;
  }

  // Space-time extremes (:1694-1931), on ET, ET02, ET1, ETX, ETY before the tail of 3.b.
  if constexpr (kSte) {
    if (l.ste) {
      Real thmp = undef;
      if (sea && Kokkos::fabs(etx) + Kokkos::fabs(ety) > k1em7) thmp = outg_atan2f(ety, etx);
      Real sth;
      Real cth;
      thmp_sincos(thmp, !s.ompg && s.nseal >= 4 && jsea <= 4 * (s.nseal / 4), sth, cth);

      Real mssxm = zero, mssym = zero, mssxtm = zero, mssytm = zero, mssxym = zero;
      for (int ik = 1; ik <= nk; ++ik) {
        Real abx2m = zero, aby2m = zero, abxm = zero, abym = zero, abxym = zero;
        const Real* const a_ik = a_jsea + static_cast<std::size_t>(ik - 1) * p.a_s1;
        for (int ith0 = 0; ith0 < nth; ++ith0) {
          const Real aj = ld_ro(a_ik + ith0);
          const Real ec = ld_ro(p.ecos + ith0);
          const Real es = ld_ro(p.esin + ith0);
          const Real u = ec * cth + es * sth;
          const Real v = es * cth - ec * sth;
          abx2m = abx2m + aj * (u * u);
          aby2m = aby2m + aj * (v * v);
          abxm = abxm + aj * u;
          abym = abym + aj * v;
          abxym = abxym + aj * u * v;
        }
        const Real wnk = ld_ro(wn_isea + ik);
        const Real factor = ld_ro(p.dden + (ik - 1)) / ld_ro(cg_isea + ik);
        const Real sigk = ld_ro(p.sig + ik);
        const Real wn2 = wnk * wnk;
        mssxm = mssxm + abx2m * factor * wn2;
        mssym = mssym + aby2m * factor * wn2;
        mssxtm = mssxtm + abxm * factor * wnk * sigk;
        mssytm = mssytm + abym * factor * wnk * sigk;
        mssxym = mssxym + abxym * factor * wn2;
      }

      Real t02p = undef, wl02x = undef, wl02y = undef, alpxt = undef, alpyt = undef, alpxy = undef;
      Real nv = undef, ns = undef, nb = undef, mu = undef, ni = undef, mode = undef;
      if (et02 > k1em7) t02p = kTpi * Kokkos::sqrt(et / et02);
      if (mssxm > k1em7) wl02x = kTpi * Kokkos::sqrt(et / mssxm);
      if (mssym > k1em7) wl02y = kTpi * Kokkos::sqrt(et / mssym);
      if (mssxm > k1em7 && et02 > k1em7) alpxt = mssxtm / Kokkos::sqrt(mssxm * et02);
      if (mssym > k1em7 && et02 > k1em7) alpyt = mssytm / Kokkos::sqrt(mssym * et02);
      if (mssxm > k1em7 && mssym > k1em7) alpxy = mssxym / Kokkos::sqrt(mssxm * mssym);

      Real stex = zero;
      Real stey = zero;
      if (s.stexu > zero && s.steyu > zero) {
        stex = s.stexu;
        stey = s.steyu;
      }
      const Real sted = gt_sel(s.stedu, zero);  // :1823-1827, which the object turns into maxss

      if (wl02x > k1em7 && wl02y > k1em7 && t02p > k1em7) {  // :1830-1844
        const Real ax2 = alpxt * alpxt;
        const Real ay2 = alpyt * alpyt;
        const Real axy2 = alpxy * alpxy;
        nv = kTpi * (stex * stey * sted) / (wl02x * wl02y * t02p) *
             Kokkos::sqrt(one - ax2 - ay2 - axy2 + two * alpxt * alpyt * alpxy);
        ns = kSqrtTpi * ((stex * sted) / (wl02x * t02p) * Kokkos::sqrt(one - ax2) +
                         (stey * sted) / (wl02y * t02p) * Kokkos::sqrt(one - ay2) +
                         (stex * stey) / (wl02x * wl02y) * Kokkos::sqrt(one - axy2));
        nb = stex / wl02x + stey / wl02y + sted / t02p;
      }
      if (et1 > k1em7) ni = Kokkos::sqrt(et * et02 / (et1 * et1) - one);
      if (et > k1em7) mu = et1 * et1 / kGrav * dm::powf(et, static_cast<Real>(-1.5)) * (one - ni + ni * ni);

      if (stex == zero && stey == zero) {  // :1858-1869
        mode = Kokkos::sqrt(two * dm::logf(nb));
      } else if (sted == zero) {
        const Real t = two * dm::logf(ns);
        mode = Kokkos::sqrt(t + dm::logf(t + dm::logf(t)));
      } else if (wl02x > k1em7 && wl02y > k1em7 && t02p > k1em7) {
        const Real t = two * dm::logf(nv);
        mode = Kokkos::sqrt(t + two * dm::logf(t + two * dm::logf(t)));
      }

      const Real sqet = Kokkos::sqrt(et);
      const Real mode2 = mode * mode;
      const Real den = mode - (two * nv * mode + ns) / (nv * mode2 + ns * mode + nb);
      const Real mum = one + mu * mode;
      p.stmaxe[j0] = sqet * (mode + half * mu * mode2 + static_cast<Real>(0.5772) * mum / den);
      p.stmaxd[j0] = sqet * (kPi * mum / kSqrt6 / den);

      Real phist = zero;
      if (t02p > k1em7) {  // :1889-1905
        Real phi[21];
        for (int itl = 0; itl < 21; ++itl) phi[itl] = zero;
        Real tlphi = static_cast<Real>(0.3) * t02p;
        const Real xfr = s.xfr;
        const Real x2 = xfr * xfr;
        const Real x3 = xfr * x2;  // XFR**3 as gfortran's power tree
        for (int itl = 0; itl < 21; ++itl) {
          for (int ik = 1; ik <= nk - 3; ik += 4) {
            const Real sigk = ld_ro(p.sig + ik);
            phi[itl] = phi[itl] + (x3 * ebd_j0[ik + 2] * dm::cosf(x3 * sigk * tlphi) +
                                   x2 * ebd_j0[ik + 1] * dm::cosf(x2 * sigk * tlphi) +
                                   xfr * ebd_j0[ik] * dm::cosf(xfr * sigk * tlphi) +
                                   ebd_j0[ik - 1] * dm::cosf(sigk * tlphi)) *
                                      ld_ro(p.dsii + (ik - 1));
          }
          tlphi = tlphi + t02p / static_cast<Real>(20.);
        }
        for (int itl = 0; itl < 21; ++itl) phi[itl] = phi[itl] / et;
        // MINVAL as the object computes it: start at the first element that is not a NaN, then
        // a < min ? a : min; 21 NaNs give NaN.
        int k = 0;
        while (k < 21 && phi[k] != phi[k]) ++k;
        Real mn = Kokkos::Experimental::quiet_NaN_v<Real>;
        if (k < 21) {
          mn = phi[k];
          for (int m = k + 1; m < 21; ++m) mn = lt_sel(phi[m], mn);
        }
        phist = Kokkos::fabs(mn);
      }

      const Real stmaxel = sqet * (mode + static_cast<Real>(0.5772) / den);
      const Real stmaxdl = sqet * (kPiSqrt6 / den);
      p.hcmaxe[j0] = stmaxel * (one + phist);
      p.hcmaxd[j0] = stmaxdl * (one + phist);
      const Real sq2 = Kokkos::sqrt(two * (one + phist));
      p.hmaxe[j0] = stmaxel * sq2;
      p.hmaxd[j0] = stmaxdl * sq2;
    } else if constexpr (kInitUndef) {
      p.stmaxe[j0] = undef; p.stmaxd[j0] = undef; p.hcmaxe[j0] = undef;
      p.hmaxe[j0] = undef; p.hcmaxd[j0] = undef; p.hmaxd[j0] = undef;
    }
  } else if constexpr (kInitUndef) {
    p.stmaxe[j0] = undef; p.stmaxd[j0] = undef; p.hcmaxe[j0] = undef;
    p.hmaxe[j0] = undef; p.hcmaxd[j0] = undef; p.hmaxd[j0] = undef;
  }

  if constexpr (kInitUndef) {
    p.hsig[j0] = undef;
    p.wbt[j0] = undef;
  }

  // 3.b tail (:1957-1975): AB, ABX, ABY, ABXX, ABYY, ABXY are those of IK = NK.
  const Real ft1 = static_cast<Real>(0.3333) * (signk * signk) * s.dth * signk;  // :1390
  const Real eband = ab / cgnk;
  et = et + s.fte * eband;
  ewn = ewn + s.ftwl * eband;
  etf = etf + kGrav * s.fttr * eband;
  etr = etr + s.fttr * eband;
  et1 = et1 + ft1 * eband;
  const Real sn2 = signk * signk;
  et02 = et02 + eband * half * (sn2 * sn2) * s.dth;  // SIG(NK)**4 as (x*x)*(x*x)
  etx = etx + s.fte * abx / cgnk;
  ety = ety + s.fte * aby / cgnk;
  sxx = sxx + s.fte * abxx / cgnk;
  syy = syy + s.fte * abyy / cgnk;
  sxy = sxy + s.fte * abxy / cgnk;

  // :1982-1984
  p.sxx[j0] = sxx * kDwat * kGrav;
  p.syy[j0] = syy * kDwat * kGrav;
  p.sxy[j0] = sxy * kDwat * kGrav;

  // :1991-2050
  if (sea) {
    p.hs[j0] = static_cast<Real>(4.) * Kokkos::sqrt(et);
    if (et > k1em7) {
      const Real et2 = et * et;
      p.qp[j0] = (two / et2) * eet1;
      p.wlm[j0] = ewn / et * kTpi;
      p.t0m1[j0] = etr / et * kTpi;
      // Both maxss have the expression as destination (:2008-2009).
      Real ths = kRade * Kokkos::sqrt(
                             gt_sel(two * (one - Kokkos::sqrt(gt_sel((etx * etx + ety * ety) / et2, zero))), zero));
      if (ths < kRade001 * s.dth) ths = zero;
      p.ths[j0] = ths;
      p.qkk[j0] = Kokkos::sqrt(half * qk2) / et;
    } else {
      p.wlm[j0] = zero;
      p.t0m1[j0] = kTpi / signk;
      p.ths[j0] = zero;
      if constexpr (kInitUndef) {
        p.qp[j0] = undef;
        p.qkk[j0] = undef;
      }
    }
    p.thm[j0] = (Kokkos::fabs(etx) + Kokkos::fabs(ety) > k1em7) ? outg_atan2f(ety, etx) : zero;
    p.cge[j0] = kDwatGrav * etf;
    if (et02 > k1em7 && et > zero) {
      p.t02[j0] = kTpi * Kokkos::sqrt(et / et02);
      p.t01[j0] = kTpi * et / et1;
    } else {
      const Real t02v = kTpi / signk;
      p.t02[j0] = t02v;
      p.t01[j0] = t02v;
    }
  } else if constexpr (kInitUndef) {
    p.hs[j0] = undef;
    p.wlm[j0] = undef;
    p.t0m1[j0] = undef;
    p.t01[j0] = undef;
    p.t02[j0] = undef;
    p.thm[j0] = undef;
    p.ths[j0] = undef;
    p.qkk[j0] = undef;
    p.qp[j0] = undef;
  }

  // 4. (:2070-2212)
  Real ec = ebd_j0[nk - 1];
  int ikp0 = nk;
  Real fp0 = undef;
  Real thp0 = undef;
  for (int ik = nk - 1; ik >= 1; --ik) {
    if (ec < ebd_j0[ik - 1]) {
      ec = ebd_j0[ik - 1];
      ikp0 = ik;
    }
  }
  if (ikp0 != nk) fp0 = ld_ro(p.sig + ikp0) * kTpiInv;
  const Real xl = one / s.xfr - one;
  const Real xh = s.xfr - one;
  const Real xl2 = xl * xl;
  const Real xh2 = xh * xh;
  if (ikp0 != nk) {
    const Real e0 = ebd_j0[ikp0 - 1];
    const Real el = (ikp0 == 1) ? -e0 : ebd_j0[ikp0 - 2] - e0;
    const Real eh = ebd_j0[ikp0] - e0;
    const Real denom = xl * eh - xh * el;
    fp0 = fp0 * (one + half * (xl2 * eh - xh2 * el) /
                           Kokkos::copysign(gt_sel(Kokkos::fabs(denom), static_cast<Real>(1.E-15)), denom));
  }
  Real etxp = zero;
  Real etyp = zero;
  if (ikp0 != nk) {
    const Real* const a_pk = a_jsea + static_cast<std::size_t>(ikp0 - 1) * p.a_s1;
    for (int ith0 = 0; ith0 < nth; ++ith0) {
      const Real av = ld_ro(a_pk + ith0);
      etxp = etxp + av * ld_ro(p.ecos + ith0);
      etyp = etyp + av * ld_ro(p.esin + ith0);
    }
  }
  if (Kokkos::fabs(etxp) + Kokkos::fabs(etyp) > k1em7 && fp0 != undef) thp0 = outg_atan2f(etyp, etxp);
  if (!sea) {
    fp0 = undef;
    thp0 = undef;
  }
  p.fp0[j0] = fp0;
  p.thp0[j0] = thp0;
}

/// Fused section 6 (6.a UNDEF fill + 6.b copy from ICPRT/DTPRT) for row j (0-based).
KOKKOS_INLINE_FUNCTION void w3outg_part_fused(const OutgPartPtrs& p, const W3OutgScalars& s,
                                              int j) {
  const Real undef = s.undef;
  const int ncol = s.noswll + 1;
  const auto fill_col = [&](int c) {
    for (int k = 0; k < 15; ++k)
      p.p2d[k][static_cast<std::size_t>(j) + static_cast<std::size_t>(c) * p.p2d_s1[k]] = undef;
  };
  if (j >= s.nseal) {
    for (int c = 0; c < ncol; ++c) fill_col(c);
    p.pwst[j] = undef;
    p.pnr[j] = undef;
    return;
  }
  const int isea = s.iaproc + j * s.naproc;
  const int ix = ld_ro(p.mapsf + static_cast<std::size_t>(isea - 1));
  const int iy = ld_ro(p.mapsf + static_cast<std::size_t>(isea - 1) + p.mapsf_s1);
  const bool sea = ld_ro(p.mapsta + static_cast<std::size_t>(iy - 1) +
                         static_cast<std::size_t>(ix - 1) * p.mapsta_s1) > 0;
  const int n1 = ld_ro(p.icprt + static_cast<std::size_t>(j));
  const int n2 = ld_ro(p.icprt + static_cast<std::size_t>(j) + p.icprt_s1);
  p.pnr[j] = sea ? gt_sel(static_cast<Real>(n1 - 1), static_cast<Real>(0.)) : undef;
  p.pwst[j] = (sea && n1 >= 1)
                  ? ld_ro(p.dtprt + 5 + static_cast<std::size_t>(n2 - 1) * p.dtprt_s1)
                  : undef;
  if (!(sea && n1 > 1)) {
    for (int c = 0; c < ncol; ++c) fill_col(c);
    return;
  }
  const auto copy = [&](int c, int ip) {
    const Real* const row = p.dtprt + static_cast<std::size_t>(ip - 1) * p.dtprt_s1;
    const auto d = [&](int k) { return ld_ro(row + (k - 1)); };
    const auto st = [&](int idx, Real v) {
      p.p2d[idx][static_cast<std::size_t>(j) + static_cast<std::size_t>(c) * p.p2d_s1[idx]] = v;
    };
    st(0, d(1));
    st(1, d(2));
    st(2, d(3));
    const Real d4 = d(4);
    st(3, (d4 != undef) ? (static_cast<Real>(270.) - d4) * kDera : undef);
    st(4, d(5));
    st(5, d(6));
    const Real d7 = d(7);
    st(6, (d7 != undef) ? (static_cast<Real>(270.) - d7) * kDera : undef);
    st(7, d(8));   // psw
    st(8, d(9));   // ppe
    st(9, d(10));  // pqp
    st(10, d(11)); // pgw
    st(11, d(12)); // ptm1
    st(12, d(13)); // pt1
    st(13, d(14)); // pt2
    st(14, d(15)); // pep
  };
  int i = n2 + 1;
  if (ld_ro(p.dtprt + 5 + static_cast<std::size_t>(i - 1) * p.dtprt_s1) >= s.wscut) {
    copy(0, i);
    i = i + 1;
  } else {
    fill_col(0);
  }
  for (int c = 1; c <= s.noswll; ++c) {
    if (i <= n2 + n1 - 1) {
      copy(c, i);
      i = i + 1;
    } else {
      fill_col(c);
    }
  }
}

}  // namespace w3outg_detail
#if defined(WW_NATIVE_CUDA_PROP)
#include "../../cuda/generated/K_outg.cu"
#endif


/// Sections 2-4 of W3OUTG for JSEA = jsea (1-based), in the Fortran's order. The Fortran runs
/// each section as a loop over JSEA; a point reads only its own data, and every sum over ITH and IK
/// keeps the Fortran's order for the point.
template <class ExecSpace>
KOKKOS_INLINE_FUNCTION void w3outg_point(const W3OutgArgs<ExecSpace>& g, const W3OutgScalars& s,
                                         const W3OutgLoc& l, int jsea) {
  const auto p = w3outg_detail::make_core_ptrs(g);
  const auto opt = w3outg_detail::make_opt_ptrs(g);
  w3outg_detail::w3outg_point_impl<true, true, false>(p, opt, s, l, jsea);
}

/// 6.b (:2270-2338) for JSEA = jsea, after the UNDEF fill of 6.a.
template <class ExecSpace>
KOKKOS_INLINE_FUNCTION void w3outg_part_point(const W3OutgArgs<ExecSpace>& g, const W3OutgScalars& s,
                                              int jsea) {
  using namespace w3outg_detail;
  const int j0 = jsea - 1;
  const int isea = s.iaproc + (jsea - 1) * s.naproc;
  const int ix = g.mapsf(isea - 1, 0);
  const int iy = g.mapsf(isea - 1, 1);
  const bool sea = g.mapsta(iy - 1, ix - 1) > 0;
  const int n1 = g.icprt(j0, 0);  // ICPRT(JSEA,1)
  const int n2 = g.icprt(j0, 1);  // ICPRT(JSEA,2)
  if (sea) {
    g.pnr(j0) = gt_sel(static_cast<Real>(n1 - 1), static_cast<Real>(0.));  // :2277
    if (n1 >= 1) g.pwst(j0) = g.dtprt(5, n2 - 1);
  }
  if (sea && n1 > 1) {
    int i = n2 + 1;
    const auto copy = [&](int j, int ip) {
      const auto d = [&](int k) { return g.dtprt(k - 1, ip - 1); };
      g.phs(j0, j) = d(1);
      g.ptp(j0, j) = d(2);
      g.plp(j0, j) = d(3);
      if (d(4) != s.undef) g.pdir(j0, j) = (static_cast<Real>(270.) - d(4)) * kDera;
      g.psi(j0, j) = d(5);
      g.pws(j0, j) = d(6);
      if (d(7) != s.undef) g.pthp0(j0, j) = (static_cast<Real>(270.) - d(7)) * kDera;
      g.psw(j0, j) = d(8);
      g.ppe(j0, j) = d(9);
      g.pqp(j0, j) = d(10);
      g.pgw(j0, j) = d(11);
      g.ptm1(j0, j) = d(12);
      g.pt1(j0, j) = d(13);
      g.pt2(j0, j) = d(14);
      g.pep(j0, j) = d(15);
    };
    if (g.dtprt(5, i - 1) >= s.wscut) {
      copy(0, i);
      i = i + 1;
    }
    for (int j = 1; j <= s.noswll; ++j) {
      if (i > n2 + n1 - 1) break;
      copy(j, i);
      i = i + 1;
    }
  }
}

/// Section 6 (:2242-2340): fused 6.a UNDEF fill and 6.b copy from ICPRT and DTPRT per row.
/// It reads no A: of g it uses mapsf, mapsta, icprt, dtprt and the partition fields only, and
/// s.nseal, s.noswll, s.undef, s.wscut. No other section reads what it writes, so it may run apart
/// from the rest of W3OUTG.
template <class ExecSpace>
void w3outg_part(const ExecSpace& exec, const W3OutgScalars& s, const W3OutgArgs<ExecSpace>& g) {
  const int nsealm = static_cast<int>(g.pwst.extent(0));
  const auto p = w3outg_detail::make_part_ptrs(g);
  Kokkos::parallel_for(
      "ww::iogo::w3outg_part", Kokkos::RangePolicy<ExecSpace>(exec, 0, nsealm),
      KOKKOS_LAMBDA(const int j) { w3outg_detail::w3outg_part_fused(p, s, j); });
}

/// W3OUTG(A, FLPART, FLOUTG, FLOUTG2), :1201-2380, as switch_lab_shrd (s.ompg false) or
/// switch_lab_ompg (s.ompg true) compiles it.
template <class ExecSpace>
void w3outg(const ExecSpace& exec, const W3OutgScalars& s, const W3OutgFlags& f, const W3OutgArgs<ExecSpace>& g,
            const W3OutgHooks& hooks) {
  using namespace w3outg_detail;
  // :1381-1386
  const auto floloc = [&](int i, int j) {
    const int k = (i - 1) + (j - 1) * kNogrp;
    return (f.floutg && f.flogrd[k] != 0) || (f.floutg2 && f.flogr2[k] != 0);
  };
  W3OutgLoc l{};
  for (int k = 0; k < 5; ++k) l.f3[k] = floloc(3, k + 1);
  l.f69 = floloc(6, 9);
  l.ste = (s.stexu > static_cast<Real>(0.) && s.steyu > static_cast<Real>(0.)) || s.stedu > static_cast<Real>(0.);

  // 1.-4. Fused over 0..NSEALM-1: eliminates a separate init kernel launch and avoids writing
  // 22 fields twice per sea point. Specialized by STE and optional 3-D/P2SMS fields so the common
  // path carries neither the STE phi[21]/libm footprint nor unused 3-D/P2SMS pointers.
  // LaunchBounds<128, 6> targets 80 regs/thread (768 threads/SM = 50% occupancy on sm_89 vs 16.7%
  // uncapped) without changing any arithmetic.
  const int nsealm = static_cast<int>(g.hs.extent(0));
  const auto p = make_core_ptrs(g);
  const bool has_opt = l.f3[0] || l.f3[1] || l.f3[2] || l.f3[3] || l.f3[4] || l.f69;
  using CorePolicy = Kokkos::RangePolicy<ExecSpace, Kokkos::LaunchBounds<128, 6>>;
  using OptPolicy = Kokkos::RangePolicy<ExecSpace, Kokkos::LaunchBounds<128, 4>>;
  if (!l.ste && !has_opt) {
#if defined(WW_NATIVE_CUDA_PROP)
    if constexpr (std::is_same_v<ExecSpace, Kokkos::Cuda>) {
      if (nsealm > 0) {
        native_outg<<<(nsealm + 127) / 128, 128, 0, exec.cuda_stream()>>>(p, s, nsealm);
        if (auto err = cudaGetLastError(); err != cudaSuccess)
          throw std::runtime_error(cudaGetErrorString(err));
      }
    } else
#endif
    Kokkos::parallel_for(
        "ww::iogo::w3outg_core", CorePolicy(exec, 0, nsealm),
        KOKKOS_LAMBDA(const int j) {
          if (j < s.nseal) {
            const OutgOptPtrs opt{};
            const W3OutgLoc loc{};
            w3outg_point_impl<false, false, true>(p, opt, s, loc, j + 1);
          } else {
            w3outg_init_tail(p, s.undef, j);
          }
        });
  } else if (!l.ste) {
    const auto opt = make_opt_ptrs(g);
    Kokkos::parallel_for(
        "ww::iogo::w3outg_opt", OptPolicy(exec, 0, nsealm),
        KOKKOS_LAMBDA(const int j) {
          if (j < s.nseal)
            w3outg_point_impl<false, true, true>(p, opt, s, l, j + 1);
          else
            w3outg_init_tail(p, s.undef, j);
        });
  } else {
    const auto opt = make_opt_ptrs(g);
    Kokkos::parallel_for(
        "ww::iogo::w3outg_ste", OptPolicy(exec, 0, nsealm),
        KOKKOS_LAMBDA(const int j) {
          if (j < s.nseal)
            w3outg_point_impl<true, true, true>(p, opt, s, l, j + 1);
          else
            w3outg_init_tail(p, s.undef, j);
        });
  }

  // 6. (:2242-2340)
  if (f.flpart) w3outg_part(exec, s, g);

  // :2347-2362
  const bool u3s1 = floloc(6, 8);
  const bool u3s2 = floloc(6, 12);
  const bool skw = floloc(8, 7) || floloc(8, 8) || floloc(8, 9);
  const bool wbt = floloc(2, 17);
  if ((u3s1 || u3s2) && hooks.calc_u3stokes == nullptr)
    Kokkos::abort("ww::iogo::w3outg: CALC_U3STOKES requested (FLOLOC(6,8) or (6,12)) and not translated");
  if (wbt && hooks.calc_wbt == nullptr)
    Kokkos::abort("ww::iogo::w3outg: CALC_WBT requested (FLOLOC(2,17)) and not translated");
  if (u3s1 || u3s2) exec.fence("ww::iogo::w3outg before CALC_U3STOKES");
  if (u3s1) hooks.calc_u3stokes(hooks.ctx, 1);
  if (u3s2) hooks.calc_u3stokes(hooks.ctx, 2);
  if (skw) {
    const int nk = s.nk;
    const int nth = s.nth;
    const Real xfr = s.xfr;
    const Real dth = s.dth;
    const auto sp = make_skw_ptrs(g);
    Kokkos::parallel_for(
        "ww::iogo::w3outg_skewness", Kokkos::RangePolicy<ExecSpace>(exec, 1, s.nseal + 1),
        KOKKOS_LAMBDA(const int jsea) {
          const int j0 = jsea - 1;
          const int isea = s.iaproc + j0 * s.naproc;
          skewness_point(sp.a + static_cast<std::size_t>(jsea) * sp.a_s2,
                         sp.cg + static_cast<std::size_t>(isea) * sp.cg_s1, nk, nth, sp.sig, xfr, dth,
                         sp.ecos, sp.esin, sp.fac0, sp.fac1, sp.fac2, sp.fac3, sp.skew[j0],
                         sp.embia1[j0], sp.embia2[j0],
                         sp.skw_f2 + static_cast<std::size_t>(j0) * sp.f2_s1,
                         sp.skw_sighf + static_cast<std::size_t>(j0) * sp.sighf_s1,
                         sp.skw_dfimhf + static_cast<std::size_t>(j0) * sp.dfimhf_s1,
                         sp.skw_fak + static_cast<std::size_t>(j0) * sp.fak_s1);
        });
  }
  if (wbt) {
    exec.fence("ww::iogo::w3outg before CALC_WBT");
    hooks.calc_wbt(hooks.ctx);
  }
}

}  // namespace ww::iogo
