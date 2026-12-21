// kokkos/src/ww_kokkos/srce_kernel.hpp
// W3SRCE, ported to Kokkos: the source-term integration of one sea point, with
// every source term it calls on the device. Phase 1, translated, not regtested.
//
// WW3 heritage: WW3/model/src/w3srcemd.F90:190-2412 (W3SRCE) at NOAA-EMC/WW3
// 03adda91 (WW3-noaa/), as switches/switch_lab_shrd compiles it (ST4 NL1 LN1 BT1
// DB1 MLIM, srce_call = srce_direct); author H. L. Tolman and the authors listed
// in its header. Three more branches are translated, each selected at run time by the flag
// the Fortran side derives from the same switch (srce_params.hpp I_LN1, I_SEED, I_FLD2): no
// W3SLN1 (VSLN stays 0, :884-886 and no call at :1222), SEED (:1970-1982) and FLD2 (CALC_FPI and
// W3FLD2, :2278-2301, with HSTOT of :1816-1847); lines of WW3-noaa/ at 03adda91. The other
// branches stay in the Fortran: the caller hunk (W3KOKKOS_SRCE_ON on the fork) and ww_srce_init
// refuse them.
//
// Arithmetic: the -O3 GIMPLE of w3srcemd.F90 (gfortran 16.2, WW3's Release
// flags) is the reference, statement by statement; each statement below keeps
// its operand order and every rounding. Two places differ from a literal
// reading of the source and follow the build: OFFSET*x is folded to x
// (OFFSET = 1., :69), and "+ 0." at :1995 is kept, as the build keeps it.
// ⚠ The time-step MIN over IS (:1532) is a vectorised .REDUC_MIN in the build;
// for finite values a MIN gives the same bits in any order, for NaN it may not.
// MAX/MIN: mx(a,b) = a>b?a:b and mn(a,b) = a<b?a:b, so a NaN or a +0/-0 tie gives
// b; each site passes its operands in the order of the build's maxss/minss
// (read from w3srcemd.o), which is not always the GIMPLE order.
//
// Not ported, dead under these switches: PHINL, FACTOR2 outside the ice
// block, COSI, TAUSCX/Y, FHIGI, FIRST, TAUNUX/Y (-O3 drops them as well, or
// nothing reads them). HSTOT is read by the FLD2 branch only; it is summed in every call of the
// kernel, which changes no other value.
// SPDX-FileCopyrightText: 2009 National Weather Service (NWS), National Oceanic and Atmospheric Administration
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <new>
#include <type_traits>

#include <Kokkos_Core.hpp>

#include "libm_device.hpp"
#include "real.hpp"
#include "snl1_config.hpp"
#include "snl1_tables.hpp"
#include "snl1_team.hpp"
#include "srce_ref1.hpp"
#include "srce_ic4.hpp"
#include "srce_ic1.hpp"
#include "srce_is1.hpp"
#include "srce_bt4.hpp"
#include "srce_tr1.hpp"
#include "srce_bt1.hpp"
#include "srce_calc_fpi.hpp"
#include "srce_db1.hpp"
#include "srce_fld2.hpp"
#include "srce_ln1.hpp"
#include "srce_params.hpp"
#include "st4_arrays.hpp"
#include "st4_params.hpp"
#include "st4_sds4.hpp"
#include "st4_sin4.hpp"
#include "st4_spr4.hpp"

namespace ww::srce {

namespace srce_detail {
KOKKOS_INLINE_FUNCTION Real mx(Real a, Real b) { return a > b ? a : b; }  // MAX_EXPR <a, b>
KOKKOS_INLINE_FUNCTION Real mn(Real a, Real b) { return a < b ? a : b; }  // MIN_EXPR <a, b>
KOKKOS_INLINE_FUNCTION int mxi(int a, int b) { return a > b ? a : b; }
KOKKOS_INLINE_FUNCTION int mni(int a, int b) { return a < b ? a : b; }
}  // namespace srce_detail

/// COS and SIN of one argument as -O3 computes them, one sincosf
/// (__builtin_cexpif); on a device, ww::dm's copy of glibc's sincosf.
KOKKOS_INLINE_FUNCTION void sincos_r(Real x, Real& s, Real& c) {
#if defined(__GLIBC__)
  KOKKOS_IF_ON_HOST((::sincosf(x, &s, &c);))
  KOKKOS_IF_ON_DEVICE((dm::dev::sincosf(x, &s, &c);))
#else
  c = Kokkos::cos(x);
  s = Kokkos::sin(x);
#endif
}

/// The grid arrays W3SRCE and its three Fortran callees read, on the device,
/// 0-based: sig = SIG(1:NK), dden = DDEN(1:NK), ecos/esin = ECOS/ESIN(1:NSPEC),
/// mapwn = MAPWN(1:NSPEC) (values 1-based, as in the Fortran).
struct Grid {
  const Real* sig;
  const Real* dden;
  const Real* ecos;
  const Real* esin;
  const int* mapwn;
  const Real* sig_ref1;
  Ref1Params ref1;
  Ic4Params ic4;
  Real sig0, sig_nkp1;
  Bt4Params bt4;
  const Real* bt4_fwtable;
  const Real* bt4_erftable;
  Is1Params is1;
};

/// Per-point inputs W3SRCE reads (by value) and the flags of the call.
struct PointIn {
  int it, inflags24, flogrd57, flogrd58;
  Real d_inp, u10abs, u10dir, as, ice, dtg, dair, coef;
  Ic4Point ice_inputs{};
  int use_ref1 = 0, iobp = 1;
  Real clats = 0, hpfac = 0, hqfac = 0, trnx = 0, trny = 0, berg = 0;
  double si = 0;
  Real reflc[4]{};
  int refld[6]{};
  const std::int8_t* iobpd = nullptr;
  Real d50 = 0, psic = 0;
  Real icep1 = 0;
  int inflag_icep1 = 0;
};

/// Per-point INOUT and OUT scalars, W3SRCE's dummy names in lower case.
struct PointScalars {
  Real ustar, ustdir, tauwx, tauwy, dtdyn, fcut, tauox, tauoy, tauwix, tauwiy, tauwnx,
      tauwny, phiaw, charn, tws, phioc, phibbl, phice, tauocx, tauocy, wnmean;
  int shave;
  /// FPI of W3SRCE: INOUT, set by CALC_FPI under FLD2 and passed through otherwise.
  Real fpi;
  /// ww::fld2::Fld2Status bits of the W3FLD2 call (0 when none or none set).
  int fld2_status;
  int ic4_status = 0;
  int ic1_status = 0;
};

/// W3SRCE's local scalars that live across the barriers of the team.
struct State {
  Real depth, drat, icescaleln, icescalein, icescalenl, icescaleds;
  Real emean, fmean, fmean1, amax, cd, z0, fmeanws, dlwmean, fage, fhigh;
  Real dttot, dt, hdt, tauwax, tauway;
  Real hstot;  ///< HSTOT of the last step (:1816-1847), read by the FLD2 branch
  int nsteps, nkh, nkh1, nspech;
  int done;
};

/// Reals of per-point work (no allocation in a kernel): 18 arrays of NSPEC
/// (DAM, WN2, VSLN, VSIN, VDIN, VSNL, VDNL, VSDS, VDDS, VSBT, VDBT, VS, VD,
/// VSDB, VDDB, SPECINIT, SPEC2, BRLAMBDA), VREF(NSPEC) under REF1, DIRF(NTH), WNF(NK), CBETA(NK), and
/// the largest of the ST4 routines' work (and W3FLD2's, with FLD2).
inline int srce_work_reals(const Params& p, const st4::Params& q) {
  int st4w = st4::sds4_work_reals(q);
  if (st4::sin4_work_reals(q) > st4w) st4w = st4::sin4_work_reals(q);
  if (st4::spr4_work_reals(q) > st4w) st4w = st4::spr4_work_reals(q);
  // W3FLD2 runs after the last ST4 call of the point, in the same slice.
  if (p.fld2 && ww::fld2::work_reals(p.nth, p.nktmax) > st4w)
    st4w = ww::fld2::work_reals(p.nth, p.nktmax);
  const int has_ic = (p.ic4 || p.ic1) ? 1 : 0;
  return (18 + p.ref1 + 2 * has_ic + 2 * p.tr1 + p.is1) * p.nspec + p.nth +
         (2 + has_ic) * p.nk + p.tr1 * (2 * p.nk + kTr1SaCols * p.nth) + st4w;
}
/// Ints: LLWS(NSPEC) and the largest of the ST4 routines' int work.
inline int srce_work_ints(const Params& p, const st4::Params& q) {
  int st4w = st4::sds4_work_ints(q);
  if (st4::sin4_work_ints(q) > st4w) st4w = st4::sin4_work_ints(q);
  if (st4::spr4_work_ints(q) > st4w) st4w = st4::spr4_work_ints(q);
  return p.nspec + st4w;
}
/// Doubles: EB(NK) of W3SDB1 (REAL*8, w3sdb1md.F90).
inline int srce_work_doubles(const Params& p) { return p.nk; }

/// One point of W3SRCE(srce_direct, ...): its arguments and its work arrays, under the names
/// the routine's locals had, and W3SRCE's sections as member functions whose bodies are the
/// scalar routine's statements, unchanged. spec = SPEC(1:NSPEC) INOUT, wn1 = WN1(1:NK), cg1 =
/// CG1(1:NK), whitecap(4), taubbl(2), tauice(2) INOUT; st is the point's state across the
/// team's barriers. The ST4 work buffers are reused by each ST4 call in turn: the Fortran
/// routines keep nothing between calls. A point reads and writes only its own arguments and
/// work arrays, so the order in which the points of a team run their sections cannot change a
/// bit (plan 2026-10-18-005, "The parity argument").
struct SrcePoint {
  const Params& p;
  const Grid& g;
  const st4::Params& q;
  const st4::Fields& f;
  const PointIn& in;
  Real* spec;
  const Real* wn1;
  const Real* cg1;
  PointScalars& o;
  Real* whitecap;
  Real* taubbl;
  Real* tauice;
  Real* bedform;
  State& st;
  int nk, nth, nspec;
  Real *dam, *wn2, *vsln, *vsin, *vdin, *vsnl, *vdnl, *vsds, *vdds, *vsbt, *vdbt, *vs, *vd,
      *vsdb, *vddb, *specinit, *spec2, *brlambda, *vref, *dirf, *wnf, *cbeta, *st4w;
  Real *vsic, *vdic, *ic4_work, *vsir;
  Real *vstr, *vdtr, *tr1_e, *tr1_eb, *tr1_sa;
  int *llws, *st4iw;
  double* eb;
  Real sintail4;

  KOKKOS_INLINE_FUNCTION SrcePoint(const Params& p_, const Grid& g_, const st4::Params& q_,
                                   const st4::Fields& f_, const PointIn& in_, Real* spec_,
                                   const Real* wn1_, const Real* cg1_, PointScalars& o_,
                                   Real* whitecap_, Real* taubbl_, Real* tauice_, State& st_,
                                   Real* rw, int* iw, double* dw, Real* bedform_ = nullptr)
      : p(p_), g(g_), q(q_), f(f_), in(in_), spec(spec_), wn1(wn1_), cg1(cg1_), o(o_),
        whitecap(whitecap_), taubbl(taubbl_), tauice(tauice_), bedform(bedform_), st(st_),
        nk(p_.nk), nth(p_.nth), nspec(p_.nspec) {
    const int has_ic = (p.ic4 || p.ic1) ? 1 : 0;
    dam = rw;
    wn2 = dam + nspec;
    vsln = wn2 + nspec;
    vsin = vsln + nspec;
    vdin = vsin + nspec;
    vsnl = vdin + nspec;
    vdnl = vsnl + nspec;
    vsds = vdnl + nspec;
    vdds = vsds + nspec;
    vsbt = vdds + nspec;
    vdbt = vsbt + nspec;
    vs = vdbt + nspec;
    vd = vs + nspec;
    vsdb = vd + nspec;
    vddb = vsdb + nspec;
    specinit = vddb + nspec;
    spec2 = specinit + nspec;
    brlambda = spec2 + nspec;
    vref = brlambda + nspec;
    dirf = vref + (p.ref1 ? nspec : 0);
    wnf = dirf + nth;
    cbeta = wnf + nk;
    vsic = cbeta + nk;
    vdic = vsic + (has_ic ? nspec : 0);
    ic4_work = vdic + (has_ic ? nspec : 0);
    vsir = ic4_work + has_ic * nk;
    vstr = vsir + p.is1 * nspec;
    vdtr = vstr + p.tr1 * nspec;
    tr1_e = vdtr + p.tr1 * nspec;
    tr1_eb = tr1_e + p.tr1 * nk;
    tr1_sa = tr1_eb + p.tr1 * nk;
    st4w = tr1_sa + p.tr1 * kTr1SaCols * nth;
    llws = iw;
    st4iw = iw + nspec;
    eb = dw;
    sintail4 = q.sintailpar[3];
  }

  // Both ST4 calls with W3SRCE's argument lists (:1080 and :1239 forms).
  KOKKOS_INLINE_FUNCTION void spr4() const {
    st4::w3spr4_point(q, f, spec, cg1, wn1, in.u10abs, in.u10dir, o.tauwx, o.tauwy, llws,
                      o.ustar, o.ustdir, st.emean, st.fmean, st.fmean1, o.wnmean, st.amax,
                      st.cd, st.z0, o.charn, st.fmeanws, st.dlwmean, st4w, st4iw);
  }
  KOKKOS_INLINE_FUNCTION void sin4() const {
    st4::w3sin4_point(q, f, spec, cg1, wn2, in.u10abs, o.ustar, st.drat, in.as, in.u10dir,
                      st.z0, st.cd, o.tauwx, o.tauwy, st.tauwax, st.tauway, vsin, vdin, llws,
                      st4w, st4iw);
  }
  /// 1. Initialisation (:869-1179), on one thread.
  KOKKOS_INLINE_FUNCTION void init() const {
    using srce_detail::mn;
    using srce_detail::mni;
    using srce_detail::mx;
    using srce_detail::mxi;
    for (int is = 0; is < nspec; ++is) {  // :877-905
      vd[is] = 0;
      if (p.tr1) vstr[is] = vdtr[is] = 0;
      vs[is] = 0;
      vsbt[is] = 0;
      vdbt[is] = 0;
      vsln[is] = 0;
      vsin[is] = 0;
      vdin[is] = 0;
      vsnl[is] = 0;
      vdnl[is] = 0;
      vsds[is] = 0;
      vdds[is] = 0;
      vsdb[is] = 0;
      vddb[is] = 0;
    }
    st.depth = mx(in.d_inp, p.dmin);  // :951, maxss: D_INP>DMIN?D_INP:DMIN
    st.drat = in.dair / kDwat;        // :952
    // :953-956: MAX(0.,MIN(1.,1.-ICE*ICESCALES(i)))
    st.icescaleln = mx(mn(static_cast<Real>(1.) - in.ice * p.icescales[0], 1), 0);
    st.icescalein = mx(mn(static_cast<Real>(1.) - in.ice * p.icescales[1], 1), 0);
    st.icescalenl = mx(mn(static_cast<Real>(1.) - in.ice * p.icescales[2], 1), 0);
    // :956 alone is emitted 0>M?0:M (the three above as M>0?M:0).
    st.icescaleds = mx(0, mn(static_cast<Real>(1.) - in.ice * p.icescales[3], 1));
    for (int ik = 0; ik < nk; ++ik) {  // :968-971, WN1**3 as w*(w*w) (the -O3 powmult)
      const Real w = wn1[ik];
      dam[ik * nth] = p.facp / (g.sig[ik] * (w * (w * w)));
      wn2[ik * nth] = wn1[ik];
    }
    for (int ik = 0; ik < nk; ++ik) {  // :973-979
      const int is0 = ik * nth;
      for (int ith = 1; ith < nth; ++ith) {
        dam[ith + is0] = dam[is0];
        wn2[ith + is0] = wn2[is0];
      }
    }
    o.dtdyn = 0;  // :983-1028
    st.dttot = 0;
    st.nsteps = 0;
    o.phiaw = 0;
    o.charn = 0;
    o.tws = 0;
    o.phibbl = 0;
    o.tauwix = 0;
    o.tauwiy = 0;
    o.tauwnx = 0;
    o.tauwny = 0;
    st.tauwax = 0;
    st.tauway = 0;
    taubbl[0] = 0;
    taubbl[1] = 0;
    tauice[0] = 0;
    tauice[1] = 0;
    o.phice = 0;
    o.tauocx = 0;
    o.tauocy = 0;
    o.wnmean = 0;
    st.dlwmean = 0;
    for (int is = 0; is < nspec; ++is) brlambda[is] = 0;
    for (int j = 0; j < 4; ++j) whitecap[j] = 0;
    // :1069: "designed to keep the bug as an option" (TAUWBUG).
    if (sintail4 > static_cast<Real>(0.5)) {
      o.tauwx = 0;
      o.tauwy = 0;
    }
    if (in.it == 0) {  // :1073-1078
      for (int is = 0; is < nspec; ++is) llws[is] = 1;
      o.tauwx = 0;
      o.tauwy = 0;
      // MetOcean 7.14 w3srcemd.F90:1071,1178,1891 (7b9081da).
      o.ustar = p.metocean714 ? 0.001f : 0.f;
      o.ustdir = 0;
    } else {
      // :1080 reads LLWS before anything sets it; its only output that depends on
      // LLWS, FMEANWS, is overwritten at :1119. With TAUWBUG = 0 the :1119 call reads
      // the unset LLWS too: the caller sends that case to the Fortran (W3KOKKOS_SRCE_ON).
      spr4();
      if (sintail4 > static_cast<Real>(0.5)) sin4();  // :1100
    }
    spr4();                                           // :1119
    o.tws = static_cast<Real>(1.) / st.fmeanws;       // :1126
    for (int is = 0; is < nspec; ++is) specinit[is] = spec[is];  // :1134
    st.fage = 0;
    // :1178, FAGE = 0 kept as the build's "+ 0.0".
    if (p.metocean714) o.ustar = mx(0.001f, o.ustar);
    st.fhigh = mx((p.ffxfm + static_cast<Real>(0.)) * mx(st.fmeanws, st.fmean1),
                  p.ffxpm / o.ustar);
    st.done = 0;
  }

  /// 2. One step of the dynamic integration loop (:1210-2042), up to the DIA: step_a_sln1,
  /// then W3SIN4 (:1239).
  KOKKOS_INLINE_FUNCTION void step_a_sln1() const {
    st.nsteps = st.nsteps + 1;  // :1212
    // :1222-1224, W3_LN1 only; without it VSLN keeps the 0 of :884-886 for the whole call.
    if (p.ln1)
      w3sln1_point(p, g.sig, g.ecos, g.esin, wn1, st.fhigh, o.ustar, in.u10dir, vsln, dirf,
                   wnf);
  }
  KOKKOS_INLINE_FUNCTION void step_a() const {
    step_a_sln1();
    sin4();  // :1239
  }

  /// The step's DIA (:1259-1263), run by the whole team. IQTPE <= 0 (GQM) is left to the
  /// Fortran by the caller.
  template <class TeamMember>
  KOKKOS_INLINE_FUNCTION void dia(const TeamMember& team, const snl1::Config& nc,
                                  const snl1::Tables& nt, const Real* nsig,
                                  const snl1::TeamScratch& nw) const {
    snl1::snl1_team(team, nc, nt, nsig, spec, cg1, o.wnmean * st.depth, vsnl, vdnl, nw);
  }
  /// The rest of the step, after the DIA: step_c_main, W3SIN4 (:2007), step_c_end, which
  /// sets st.done after the last step.
  KOKKOS_INLINE_FUNCTION void step_c() const {
    step_c_main();
    sin4();  // :2007
    step_c_end();
  }
  KOKKOS_INLINE_FUNCTION void triads() const {
    if (p.tr1)
      w3str1_point(p, g.sig, g.dden, q.fte, q.ftf, spec, cg1, wn1, st.depth,
                   vstr, vdtr, tr1_e, tr1_eb, tr1_sa);
  }

  KOKKOS_INLINE_FUNCTION void sds4() const {
    st4::w3sds4_point(q, f, spec, wn1, cg1, o.ustar, o.ustdir, st.depth, in.dair,
                      st.dlwmean, in.flogrd57, in.flogrd58, vsds, vdds, brlambda, whitecap,
                      st4w, st4iw);  // :1303
  }
  /// The same arguments, for st4::w3sds4_lanes.
  KOKKOS_INLINE_FUNCTION st4::Sds4Args sds4_args() const {
    return st4::Sds4Args{spec, wn1, cg1, o.ustar, o.ustdir, st.depth, in.dair, st.dlwmean,
                         in.flogrd57, in.flogrd58, vsds, vdds, brlambda, whitecap};
  }
  KOKKOS_INLINE_FUNCTION st4::Sds4Work sds4_work() const { return st4::sds4_layout(q, st4w, st4iw); }
  /// The step after the DIA, W3SDS4 (:1303) and then step_c_after_sds4.
  KOKKOS_INLINE_FUNCTION void step_c_main() const {
    triads();
    sds4();
    step_c_after_sds4();
  }
  KOKKOS_INLINE_FUNCTION void ice_source() const {
    if (p.ic4) {
      o.ic4_status = w3sic4_point(p, g.ic4, in.ice_inputs, g.sig, g.sig0, g.sig_nkp1,
                                  g.dden, g.mapwn, spec, cg1, vsic, vdic, ic4_work);
      if (o.ic4_status == 0) {
        o.ic4_status = 1;  // This point exercised IC4.
      } else {
        for (int is = 0; is < nspec; ++is) vsic[is] = vdic[is] = 0;
      }
    } else if (p.ic1) {
      const int rc = w3sic1_point(p, in.icep1, in.inflag_icep1 != 0, g.mapwn, spec, cg1,
                                  vsic, vdic, ic4_work);
      if (rc == 0) {
        o.ic1_status = 1;  // This point exercised IC1.
      } else {
        o.ic1_status = rc;
        for (int is = 0; is < nspec; ++is) vsic[is] = vdic[is] = 0;
      }
    }
  }

  KOKKOS_INLINE_FUNCTION void step_c_after_sds4() const {
    using srce_detail::mn;
    using srce_detail::mni;
    using srce_detail::mx;
    using srce_detail::mxi;
    bool lbreak = false;
    w3sdb1_point(p, g.sig, g.dden, spec, st.depth, st.emean, st.fmean, o.wnmean, cg1,
                 lbreak, vsdb, vddb, eb);  // :1321; LBREAK is not read by W3SRCE
    if (p.bt4) {
      w3sbt4_point(g.bt4, g.sig, g.dden, g.ecos, g.esin, g.bt4_fwtable, g.bt4_erftable,
                   spec, cg1, wn1, st.depth, in.d50, in.psic, taubbl, bedform, vsbt, vdbt,
                   cbeta);  // :1686
    } else {
      w3sbt1_point(p, g.sig, g.mapwn, spec, cg1, wn1, st.depth, vsbt, vdbt, cbeta);  // :1339
    }

    const bool ice_step = (p.ic4 || p.ic1) && p.ic_numerics && in.ice > 0;
    if (ice_step && o.ic4_status != 201 && o.ic1_status != ic1_detail::kExtcde) ice_source();
    if (p.is1 && p.ic_numerics && in.ice > 0)
      w3sis1_point(p, g.is1, spec, in.ice, vsir);  // :1732

    // :1427-1437
    st.nkh = mni(nk, st4::fint(p.facti1 * dm::logf(mx(static_cast<Real>(1.E-7), st.fhigh)) +
                               p.facti2));
    st.nkh1 = mni(nk, st.nkh + 1);
    st.nspech = st.nkh1 * nth;
    Real dt = mn(p.dtmax, in.dtg - st.dttot);  // :1436, minss: DTMAX<REST?DTMAX:REST
    const Real afilt = mx(dam[nspec - 1], p.xflt * st.amax);
    const int nspech = st.nspech;
    if (in.inflags24) {  // :1446-1453
      for (int is = 0; is < nspech; ++is) vsnl[is] = st.icescalenl * vsnl[is];
      for (int is = 0; is < nspech; ++is) vdnl[is] = st.icescalenl * vdnl[is];
      for (int is = 0; is < nspech; ++is) vsln[is] = st.icescaleln * vsln[is];
      for (int is = 0; is < nspech; ++is) vsin[is] = st.icescalein * vsin[is];
      for (int is = 0; is < nspech; ++is) vdin[is] = st.icescalein * vdin[is];
      for (int is = 0; is < nspech; ++is) vsds[is] = st.icescaleds * vsds[is];
      for (int is = 0; is < nspech; ++is) vdds[is] = st.icescaleds * vdds[is];
    }
    if (in.inflags24 && ice_step) {
      for (int is = 0; is < nspech; ++is) {
        vsic[is] = in.ice * vsic[is];
        vdic[is] = in.ice * vdic[is];
      }
    }
    for (int is = 0; is < nspech; ++is) {  // :1484-1533
      vs[is] = (((vsln[is] + vsin[is]) + vsnl[is]) + vsds[is]) + vsbt[is];
      vd[is] = ((vdin[is] + vdnl[is]) + vdds[is]) + vdbt[is];
      if (p.tr1) {
        vs[is] = vs[is] + vstr[is];
        vd[is] = vd[is] + vdtr[is];
      }
      if (ice_step) {
        vs[is] = vs[is] + vsic[is];
        vd[is] = vd[is] + vdic[is];
      }
      const Real damax = mn(mx(p.xrel * specinit[is], afilt), dam[is]);  // :1523, as minps
      const Real afac =
          static_cast<Real>(1.) / mx(Kokkos::abs(vs[is] / damax), static_cast<Real>(1.E-10));
      // OFFSET*AFAC folded to AFAC (OFFSET = 1.): MIN(0.,VD)*AFAC + 1.
      dt = mn(dt, afac / mx(mn(vd[is], static_cast<Real>(0.)) * afac + static_cast<Real>(1.),
                            static_cast<Real>(1.E-10)));
    }
    dt = mx(dt, static_cast<Real>(0.5));  // :1539, the hard-coded floor
    o.dtdyn = o.dtdyn + dt;               // :1541
    const Real rest = in.dtg - st.dttot;
    const int idt = 1 + st4::fint((rest * static_cast<Real>(0.99)) / dt);  // :1545
    dt = rest / static_cast<Real>(idt);                                    // :1546
    const bool shave = dt < p.dtmin && dt < rest;                          // :1547
    o.shave = shave ? 1 : 0;                                               // :1548
    dt = mx(mn(p.dtmin, rest), dt);                                        // :1549, as maxss
    const Real hdt = dt;  // :1560, OFFSET*DT
    st.dttot = st.dttot + dt;  // :1564

    // :1761-1808, srce_call = srce_direct.
    if (shave) {
      for (int is = 0; is < nspech; ++is) {
        const Real einc1 = (dt * vs[is]) / mx(static_cast<Real>(1.) - hdt * vd[is], 1);
        const Real einc2 = Kokkos::copysign(mn(Kokkos::abs(einc1), dam[is]), einc1);
        spec[is] = mx(spec[is] + einc2, static_cast<Real>(0.));
      }
    } else {
      for (int is = 0; is < nspech; ++is) {
        const Real einc1 = (dt * vs[is]) / mx(static_cast<Real>(1.) - hdt * vd[is], 1);
        spec[is] = mx(spec[is] + einc1, static_cast<Real>(0.));
      }
    }
    for (int is = 0; is < nspech; ++is) {
      const Real einc1 = (dt * vsdb[is]) / mx(static_cast<Real>(1.) - hdt * vddb[is], 1);
      spec[is] = mx(spec[is] + einc1, static_cast<Real>(0.));
    }

    // W3SRCEMD:2126-2131, after the DB1 increment in the direct source step.
    if (p.tr1) {
      for (int is = 0; is < nspech; ++is) {
        const Real einc1 = (vstr[is] * dt) / mx(static_cast<Real>(1.) - hdt * vdtr[is], 1);
        spec[is] = mx(spec[is] + einc1, static_cast<Real>(0.));
      }
    }

    whitecap[2] = 0;  // :1815
    Real hstot = 0;   // :1816
    for (int ik = 0; ik < nk; ++ik) {  // :1817-1845, IK then ITH, serial
      const Real factor = g.dden[ik] / cg1[ik];
      for (int ith = 0; ith < nth; ++ith) {
        const int is = ik * nth + ith;
        o.phiaw = ((vsin[is] * dt) * factor) / mx(static_cast<Real>(1.) - vdin[is] * dt, 1) +
                  o.phiaw;
        o.phibbl = o.phibbl -
                   ((vsbt[is] * dt) * factor) / mx(static_cast<Real>(1.) - vdbt[is] * dt, 1);
        if (ice_step) {
          const Real factor2 = ((factor * kGrav) * wn1[ik]) / g.sig[ik];
          const Real denom = mx(static_cast<Real>(1.) - hdt * vdic[is], 1);
          o.phice = o.phice + ((vsic[is] * dt) * factor) / denom;
          tauice[0] = tauice[0] - (((factor2 * g.ecos[is]) * vsic[is]) * dt) / denom;
          tauice[1] = tauice[1] - (((factor2 * g.esin[is]) * vsic[is]) * dt) / denom;
        }
        if (vsin[is] > static_cast<Real>(0.)) whitecap[2] = whitecap[2] + spec[is] * factor;
        hstot = hstot + spec[is] * factor;  // :1843
      }
    }
    whitecap[2] = Kokkos::sqrt(whitecap[2]) * static_cast<Real>(4.);  // :1846
    st.hstot = Kokkos::sqrt(hstot) * static_cast<Real>(4.);           // :1847
    o.tauwix = o.tauwix + (o.tauwx * st.drat) * dt;                  // :1848-1851
    o.tauwiy = o.tauwiy + (o.tauwy * st.drat) * dt;
    o.tauwnx = o.tauwnx + (st.drat * st.tauwax) * dt;
    o.tauwny = o.tauwny + (st.drat * st.tauway) * dt;
    st.dt = dt;
    st.hdt = hdt;

    spr4();  // :1878
    // :1932-1937
    st.fage = p.ffxfa * dm::tanhf((((in.u10abs * static_cast<Real>(0.3)) * st.fmeanws) *
                                      kTpi) / kGrav);
    const Real fh1 = (p.ffxfm + st.fage) * st.fmean1;
    if (p.metocean714) o.ustar = mx(0.001f, o.ustar);
    const Real fh2 = p.ffxpm / o.ustar;
    st.fhigh = mn(mx(fh1, fh2), g.sig[nk - 1]);
    st.nkh = mxi(mni(st.nkh1, st4::fint(p.facti1 *
                                            dm::logf(mx(static_cast<Real>(1.E-7), st.fhigh)) +
                                        p.facti2)),
                 2);
    // :1956-1965, MLIM
    if (st.dttot >= in.dtg * static_cast<Real>(0.9999)) {
      const Real hm = (p.fhmax * dm::tanhf(mx(static_cast<Real>(0.), in.d_inp) * o.wnmean)) /
                      mx(o.wnmean, static_cast<Real>(9.99999974737875163555145263671875e-5));
      const Real em = (hm * hm) * static_cast<Real>(6.25e-2);  // /16. as *0.0625
      if (st.emean > em && st.emean > static_cast<Real>(1.E-30)) {
        for (int is = 0; is < nspec; ++is) spec[is] = em * (spec[is] / st.emean);
        st.emean = em;
      }
    }
    // :1970-1982, SEED: the floor of the spectrum above the cut-off. UC = FACSD*GRAV/SIG is one
    // product and one quotient; WN1**3 is (w*w)*w; MAX(0.,x) and MIN(1.,.) are maxss/minss with
    // the operands of the object (x first, then 0 or 1); the spectrum MAX takes the new value
    // first, so a tie (or a NaN) keeps the old one.
    if (p.seed) {
      for (int ik = mni(nk, st.nkh); ik <= nk; ++ik) {
        const Real uc = (p.facsd * kGrav) / g.sig[ik - 1];
        const Real w = wn1[ik - 1];
        Real slev = ((mn(mx(in.u10abs / uc - static_cast<Real>(1.), static_cast<Real>(0.)),
                         static_cast<Real>(1.)) *
                      6.25E-4F) /
                     ((w * w) * w)) /
                    g.sig[ik - 1];
        if (in.inflags24) slev = (static_cast<Real>(1.) - in.ice) * slev;
        for (int ith = 1; ith <= nth; ++ith) {
          const Real c = mx(dm::cosf(in.u10dir - f.th(ith - 1)), static_cast<Real>(0.));
          const int is = ith + (ik - 1) * nth - 1;
          spec[is] = mx(slev * (c * c), spec[is]);
        }
      }
    }
    // :1985-1997, the tail; "+ 0." kept (it turns -0. into +0.).
    for (int ik = st.nkh; ik < nk; ++ik)
      for (int ith = 0; ith < nth; ++ith)
        spec[ith + ik * nth] = spec[ith + (ik - 1) * nth] * p.fachfa + static_cast<Real>(0.);
  }
  KOKKOS_INLINE_FUNCTION void step_c_end() const {
    if (sintail4 < static_cast<Real>(0.5)) spr4();     // :2012
    st.done = st.dttot >= static_cast<Real>(0.9999) * in.dtg ? 1 : 0;  // :2031
  }

  /// 3. After the loop (:2050-2350).
  KOKKOS_INLINE_FUNCTION void finish() const {
    using srce_detail::mn;
    using srce_detail::mni;
    using srce_detail::mx;
    using srce_detail::mxi;
    o.dtdyn = o.dtdyn / static_cast<Real>(mxi(st.nsteps, 1));  // :2050
    o.fcut = st.fhigh * kTpiInv;                                // :2051
    Real efinish = 0, mwxfinish = 0, mwyfinish = 0;
    for (int ik = 0; ik < nk; ++ik) {  // :2066-2081
      Real eband = 0, a1band = 0, b1band = 0;
      for (int ith = 0; ith < nth; ++ith) {
        const Real diff = specinit[ith + ik * nth] - spec[ith + ik * nth];
        eband = diff + eband;
        a1band = g.ecos[ith] * diff + a1band;  // ECOS(ITH), not ECOS(IS), as written
        b1band = g.esin[ith] * diff + b1band;
      }
      efinish = (g.dden[ik] * eband) / cg1[ik] + efinish;
      mwxfinish = (((g.dden[ik] * a1band) / cg1[ik]) * wn1[ik]) / g.sig[ik] + mwxfinish;
      mwyfinish = (wn1[ik] * ((g.dden[ik] * b1band) / cg1[ik])) / g.sig[ik] + mwyfinish;
    }
    const Real dtg = in.dtg;
    o.tauox = ((o.tauwix + mwxfinish * kGrav) - taubbl[0]) / dtg;  // :2085
    o.tauoy = ((o.tauwiy + mwyfinish * kGrav) - taubbl[1]) / dtg;
    if ((p.ic4 || p.ic1) && p.ic_numerics) {
      tauice[0] = tauice[0] / dtg;
      tauice[1] = tauice[1] / dtg;
      o.tauox = o.tauox - tauice[0];
      o.tauoy = o.tauoy - tauice[1];
    }
    o.tauwix = o.tauwix / dtg;  // :2094-2098
    o.tauwiy = o.tauwiy / dtg;
    o.tauwnx = o.tauwnx / dtg;
    o.tauwny = o.tauwny / dtg;
    taubbl[0] = taubbl[0] / dtg;
    taubbl[1] = taubbl[1] / dtg;
    // :2099-2100. One sincosf in the build (__builtin_cexpif).
    Real c = 0, s = 0;
    sincos_r(o.ustdir, s, c);
    const Real k = o.ustar * (o.ustar * (in.coef * (in.dair * in.coef)));
    o.tauocx = k * c + (o.tauox - o.tauwix) * kDwat;
    o.tauocy = k * s + (o.tauoy - o.tauwiy) * kDwat;
    const Real dg = kDwat * kGrav;  // DWAT*GRAV folded to 9806.
    o.phioc = (((o.phiaw + efinish) - o.phibbl) * dg) / dtg;  // :2104
    o.phiaw = (o.phiaw * dg) / dtg;                           // :2105
    o.phibbl = (o.phibbl * dg) / dtg;                         // :2107

    if ((p.ic4 || p.ic1) && p.ic_numerics)
      o.phice = (((static_cast<Real>(-1.) * kDwat) * kGrav) * o.phice) / dtg;

    // :2124-2259, the ice block without Liu's dispersion (the caller leaves
    // IICEDISP to the Fortran): ATT = 1., so SPEC is unchanged and the sums
    // below are of zeros; kept for their signed zeros.
    if (in.inflags24 && in.ice > static_cast<Real>(0.) && !p.ic_numerics) {
      if (p.ic4 || p.ic1) ice_source();
      if (p.is1) w3sis1_point(p, g.is1, spec, in.ice, vsir);  // :2632
      for (int is = 0; is < nspec; ++is) spec2[is] = spec[is];
      tauice[0] = 0;
      tauice[1] = 0;
      o.phice = 0;
      for (int ik = 0; ik < nk; ++ik) {
        // The exponent is REAL; Fortran promotes its result to DOUBLE PRECISION ATT.
        const double att = (p.ic4 || p.ic1) ? dm::expf((in.ice * vdic[ik * nth]) * dtg) : 1.;
        for (int ith = 0; ith < nth; ++ith)
          spec[ith + ik * nth] = static_cast<Real>(att * static_cast<double>(spec2[ith + ik * nth]));
        const Real factor = g.dden[ik] / cg1[ik];
        const Real factor2 = ((factor * kGrav) * wn1[ik]) / g.sig[ik];
        for (int ith = 0; ith < nth; ++ith) {
          const int is = ith + ik * nth;
          o.phice = o.phice + (spec[is] - spec2[is]) * factor;
          tauice[0] = tauice[0] - ((spec[is] - spec2[is]) * factor2) * g.ecos[is];
          tauice[1] = tauice[1] - ((spec[is] - spec2[is]) * factor2) * g.esin[is];
        }
      }
      o.phice = (((static_cast<Real>(-1.) * kDwat) * kGrav) * o.phice) / dtg;
      tauice[0] = tauice[0] / dtg;
      tauice[1] = tauice[1] / dtg;
    }
    // :2278-2301, FLD2: the equivalent peak frequency of the input, then the wind stress of the
    // wave spectrum from W3FLD2 above 10 m/s and a significant wave height of 0.5 m, else the
    // constant FLDALPHA as Charnock parameter. FPI/TPI is MIN(.,2.) with FPI/TPI first (minss);
    // COEF*U10ABS is one product, COS and SIN of U10DIR one sincosf. WNF (NK) is CALC_FPI's work.
    if (p.fld2) {
      calc_fpi(spec, cg1, o.fpi, vsin, nk, nth, q.xfr, g.sig, g.dden, q.fte, p.fttr, wnf);
      if (in.u10abs > static_cast<Real>(10.) && st.hstot > static_cast<Real>(0.5)) {
        const Real fpia = mn(o.fpi / kTpi, static_cast<Real>(2.));
        Real su = 0, cu = 0;
        sincos_r(in.u10dir, su, cu);
        const Real cw = in.u10abs * in.coef;
        o.fld2_status = ww::fld2::w3fld2(spec, fpia, cw * cu, cw * su, q.zzwnd, st.depth, in.dair,
                                         nk, nth, q.xfr, q.dth, g.sig, f.th, p.tail_id,
                                         p.tail_lev, p.tail_tran1, p.tail_tran2, o.ustar,
                                         o.ustdir, o.charn, st4w, p.nktmax);
      } else {
        o.charn = p.fldalpha;
      }
    }
    // W3SRCE section 12 (w3srcemd.F90:2767-2787): W3SREF follows FLD2 and
    // precedes IT=0 initialization and the final nonnegative clipping.
    if (in.use_ref1 && (in.reflc[0] > 0 || in.reflc[1] > 0 ||
                        (in.reflc[3] > 0 && in.berg > 0))) {
      const Ref1Params& rp = g.ref1;
      w3sref_point(rp, g.sig_ref1, g.dden, g.ecos, g.esin, in.iobpd,
                   in.clats, in.hpfac, in.hqfac, in.si, spec, cg1,
                   in.reflc, in.refld, in.trnx, in.trny, in.berg, in.dtg, vref);
      if (rp.gtype == kUngType && rp.refpars[2] < static_cast<Real>(0.5) && in.iobp == 0) {
        for (int ik = 0; ik < nk; ++ik)
          for (int ith = 0; ith < nth; ++ith) {
            const int is = ith + ik * nth;
            if (in.iobpd[ith] == 0) spec[is] = in.dtg * vref[is];
          }
      } else {
        for (int is = 0; is < nspec; ++is) spec[is] = spec[is] + in.dtg * vref[is];
      }
    }
    if (in.it == 0)  // :2348
      for (int is = 0; is < nspec; ++is) spec[is] = specinit[is];
    // :2350 is a 4-wide maxps (S>0?S:0) with a scalar remainder; the third remainder
    // element is emitted 0>S?0:S, so a -0. or NaN there survives. ⚠ Tied to the
    // build's vector width (SSE, -march=x86-64).
    const int nlast = (nspec % 4 == 3) ? nspec - 1 : nspec;
    for (int is = 0; is < nlast; ++is) spec[is] = mx(spec[is], static_cast<Real>(0.));
    if (nlast < nspec) spec[nlast] = mx(static_cast<Real>(0.), spec[nlast]);
  }
};

/// W3SRCE(srce_direct, ...) for one point, run by the whole team: the serial parts on one
/// thread, W3SNL1 on the team.
template <class TeamMember>
KOKKOS_INLINE_FUNCTION void w3srce_team(const TeamMember& team, const Params& p, const Grid& g,
                                        const st4::Params& q, const st4::Fields& f,
                                        const snl1::Config& nc, const snl1::Tables& nt,
                                        const Real* nsig, const snl1::TeamScratch& nw,
                                        const PointIn& in, Real* spec, const Real* wn1,
                                        const Real* cg1, PointScalars& o, Real* whitecap,
                                        Real* taubbl, Real* tauice, State& st, Real* rw,
                                        int* iw, double* dw, Real* bedform = nullptr) {
  const SrcePoint x(p, g, q, f, in, spec, wn1, cg1, o, whitecap, taubbl, tauice, st, rw, iw, dw,
                    bedform);
  Kokkos::single(Kokkos::PerTeam(team), [&]() { x.init(); });
  team.team_barrier();
  while (true) {
    Kokkos::single(Kokkos::PerTeam(team), [&]() { x.step_a(); });
    team.team_barrier();
    x.dia(team, nc, nt, nsig, nw);
    team.team_barrier();
    Kokkos::single(Kokkos::PerTeam(team), [&]() { x.step_c(); });
    team.team_barrier();
    if (st.done) break;
  }
  Kokkos::single(Kokkos::PerTeam(team), [&]() { x.finish(); });
}

namespace srce_detail {

/// Team-uniform context stored once in level-0 shared memory (nw.dev_ctx) by
/// w3srce_team_device so per-point pointers and ST4 argument packets do not spill onto every
/// thread's local stack across __noinline__ device calls.
struct DeviceCtx {
  snl1::TeamScratch nw;
  st4::Spr4TeamArgs spr4;
  st4::Sin4TeamArgs sin4;
  st4::Sds4TeamArgs sds4;
  Real* rw;
  int* iw;
  double* dw;
  Real* spec;
  const Real* wn1;
  const Real* cg1;
  PointScalars* o;
  State* st;
  Real* whitecap;
  Real* taubbl;
  Real* tauice;
  Real* bedform;
  Real d_inp, ice, dtg, coef, sintail4;
  int it, inflags24;

  KOKKOS_INLINE_FUNCTION Real* dam() const { return rw; }
  KOKKOS_INLINE_FUNCTION Real* wn2(int nspec) const { return rw + nspec; }
  KOKKOS_INLINE_FUNCTION Real* vsln(int nspec) const { return rw + 2 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vsin(int nspec) const { return rw + 3 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vdin(int nspec) const { return rw + 4 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vsnl(int nspec) const { return rw + 5 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vdnl(int nspec) const { return rw + 6 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vsds(int nspec) const { return rw + 7 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vdds(int nspec) const { return rw + 8 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vsbt(int nspec) const { return rw + 9 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vdbt(int nspec) const { return rw + 10 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vs(int nspec) const { return rw + 11 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vd(int nspec) const { return rw + 12 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vsdb(int nspec) const { return rw + 13 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vddb(int nspec) const { return rw + 14 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* specinit(int nspec) const { return rw + 15 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* spec2(int nspec) const { return rw + 16 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* brlambda(int nspec) const { return rw + 17 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vref(int nspec) const { return rw + 18 * nspec; }
  KOKKOS_INLINE_FUNCTION Real* vsic(const Params& p) const {
    return rw + (18 + (p.ref1 ? 1 : 0)) * p.nspec + p.nth + 2 * p.nk;
  }
  KOKKOS_INLINE_FUNCTION Real* vdic(const Params& p) const {
    const int has_ic = (p.ic4 || p.ic1) ? 1 : 0;
    return vsic(p) + (has_ic ? p.nspec : 0);
  }
  KOKKOS_INLINE_FUNCTION Real* vstr(const Params& p) const {
    const int has_ic = (p.ic4 || p.ic1) ? 1 : 0;
    return vdic(p) + (has_ic ? p.nspec : 0) + has_ic * p.nk + p.is1 * p.nspec;
  }
  KOKKOS_INLINE_FUNCTION Real* vdtr(const Params& p) const { return vstr(p) + p.tr1 * p.nspec; }
  KOKKOS_INLINE_FUNCTION Real* st4w(const Params& p) const {
    return vdtr(p) + p.tr1 * (p.nspec + 2 * p.nk + kTr1SaCols * p.nth);
  }
  KOKKOS_INLINE_FUNCTION int* llws() const { return iw; }
  KOKKOS_INLINE_FUNCTION int* st4iw(int nspec) const { return iw + nspec; }
};
static_assert(sizeof(DeviceCtx) <= sizeof(std::uint64_t) * snl1::kDeviceCtxWords,
              "srce_detail::DeviceCtx must fit in snl1::kDeviceCtxWords L0 scratch words");
static_assert(alignof(DeviceCtx) <= alignof(std::uint64_t),
              "srce_detail::DeviceCtx alignment must not exceed uint64_t L0 scratch alignment");
static_assert(std::is_trivially_copyable_v<DeviceCtx>,
              "srce_detail::DeviceCtx must be trivially copyable");

/// Single-thread post-SPR4 update (FAGE, FHIGH, NKH, MLIM threshold), outlined on CUDA so
/// dm::tanhf's local table and libm registers stay out of w3srce_team_device's main loop.
#if defined(__CUDACC__)
__noinline__
#endif
KOKKOS_FUNCTION inline void srce_post_spr4_single(const Params& p, const Grid& g, DeviceCtx* ctx) {
  const int nk = p.nk;
  PointScalars& oc = *ctx->o;
  State& stc = *ctx->st;
  Real* const sh = ctx->nw.ue;
  stc.fage = p.ffxfa * dm::tanhf((((ctx->spr4.u * static_cast<Real>(0.3)) * stc.fmeanws) * kTpi) /
                                 kGrav);
  const Real fh1 = (p.ffxfm + stc.fage) * stc.fmean1;
  if (p.metocean714) oc.ustar = mx(0.001f, oc.ustar);
  const Real fh2 = p.ffxpm / oc.ustar;
  stc.fhigh = mn(mx(fh1, fh2), g.sig[nk - 1]);
  stc.nkh = mxi(mni(stc.nkh1, st4::fint(p.facti1 *
                                            dm::logf(mx(static_cast<Real>(1.E-7), stc.fhigh)) +
                                        p.facti2)),
                2);
  sh[0] = 0;
  if (stc.dttot >= ctx->dtg * static_cast<Real>(0.9999)) {
    const Real hm = (p.fhmax * dm::tanhf(mx(static_cast<Real>(0.), ctx->d_inp) * oc.wnmean)) /
                    mx(oc.wnmean, static_cast<Real>(9.99999974737875163555145263671875e-5));
    const Real em = (hm * hm) * static_cast<Real>(6.25e-2);
    if (stc.emean > em && stc.emean > static_cast<Real>(1.E-30)) {
      sh[0] = 1;
      sh[1] = em;
      sh[2] = stc.emean;
      stc.emean = em;
    }
  }
}

/// Single-thread finish epilogue for kStandardLab, outlined on CUDA so sincos_r and the rare
/// non-dispersive ice block stay out of w3srce_team_device's register allocation.
#if defined(__CUDACC__)
__noinline__
#endif
KOKKOS_FUNCTION inline void srce_finish_single_std(const Params& p, const Grid& g, DeviceCtx* ctx) {
  const int nk = p.nk, nth = p.nth, nspec = p.nspec;
  PointScalars& oc = *ctx->o;
  State& stc = *ctx->st;
  Real* const sh = ctx->nw.ue;
  Real* const spec_p = ctx->spec;
  const Real* const cg1_p = ctx->cg1;
  const Real* const wn1_p = ctx->wn1;
  Real* const tbbl = ctx->taubbl;
  Real* const tice = ctx->tauice;
  oc.dtdyn = oc.dtdyn / static_cast<Real>(mxi(stc.nsteps, 1));
  oc.fcut = stc.fhigh * kTpiInv;
  Real efinish = 0, mwxfinish = 0, mwyfinish = 0;
  for (int ik = 0; ik < nk; ++ik) {
    const Real eband = sh[ik], a1band = sh[nk + ik], b1band = sh[2 * nk + ik];
    efinish = (g.dden[ik] * eband) / cg1_p[ik] + efinish;
    mwxfinish = (((g.dden[ik] * a1band) / cg1_p[ik]) * wn1_p[ik]) / g.sig[ik] + mwxfinish;
    mwyfinish = (wn1_p[ik] * ((g.dden[ik] * b1band) / cg1_p[ik])) / g.sig[ik] + mwyfinish;
  }
  const Real dtg = ctx->dtg;
  oc.tauox = ((oc.tauwix + mwxfinish * kGrav) - tbbl[0]) / dtg;
  oc.tauoy = ((oc.tauwiy + mwyfinish * kGrav) - tbbl[1]) / dtg;
  oc.tauwix = oc.tauwix / dtg;
  oc.tauwiy = oc.tauwiy / dtg;
  oc.tauwnx = oc.tauwnx / dtg;
  oc.tauwny = oc.tauwny / dtg;
  tbbl[0] = tbbl[0] / dtg;
  tbbl[1] = tbbl[1] / dtg;
  Real c = 0, s = 0;
  sincos_r(oc.ustdir, s, c);
  const Real k = oc.ustar * (oc.ustar * (ctx->coef * (ctx->sds4.dair * ctx->coef)));
  oc.tauocx = k * c + (oc.tauox - oc.tauwix) * kDwat;
  oc.tauocy = k * s + (oc.tauoy - oc.tauwiy) * kDwat;
  const Real dg = kDwat * kGrav;
  oc.phioc = (((oc.phiaw + efinish) - oc.phibbl) * dg) / dtg;
  oc.phiaw = (oc.phiaw * dg) / dtg;
  oc.phibbl = (oc.phibbl * dg) / dtg;

  // Ice block without Liu's dispersion (:2124-2259), kept for signed zeros even on standard lab.
  if (ctx->inflags24 && ctx->ice > static_cast<Real>(0.) && !p.ic_numerics) {
    Real* const spec2_p = ctx->spec2(nspec);
    for (int is = 0; is < nspec; ++is) spec2_p[is] = spec_p[is];
    tice[0] = 0;
    tice[1] = 0;
    oc.phice = 0;
    for (int ik = 0; ik < nk; ++ik) {
      constexpr double att = 1.;
      for (int ith = 0; ith < nth; ++ith)
        spec_p[ith + ik * nth] =
            static_cast<Real>(att * static_cast<double>(spec2_p[ith + ik * nth]));
      const Real factor = g.dden[ik] / cg1_p[ik];
      const Real factor2 = ((factor * kGrav) * wn1_p[ik]) / g.sig[ik];
      for (int ith = 0; ith < nth; ++ith) {
        const int is = ith + ik * nth;
        oc.phice = oc.phice + (spec_p[is] - spec2_p[is]) * factor;
        tice[0] = tice[0] - ((spec_p[is] - spec2_p[is]) * factor2) * g.ecos[is];
        tice[1] = tice[1] - ((spec_p[is] - spec2_p[is]) * factor2) * g.esin[is];
      }
    }
    oc.phice = (((static_cast<Real>(-1.) * kDwat) * kGrav) * oc.phice) / dtg;
    tice[0] = tice[0] / dtg;
    tice[1] = tice[1] / dtg;
  }
}

/// Single-thread finish epilogue for the general (!kStandardLab) path, outlined on CUDA.
#if defined(__CUDACC__)
__noinline__
#endif
KOKKOS_FUNCTION inline void srce_finish_single_gen(const Params& p, const Grid& g,
                                                   const st4::Params& q, const st4::Fields& f,
                                                   const PointIn& in, DeviceCtx* ctx) {
  const int nk = p.nk, nth = p.nth, nspec = p.nspec;
  PointScalars& oc = *ctx->o;
  State& stc = *ctx->st;
  Real* const sh = ctx->nw.ue;
  Real* const spec_p = ctx->spec;
  const Real* const cg1_p = ctx->cg1;
  const Real* const wn1_p = ctx->wn1;
  Real* const tbbl = ctx->taubbl;
  Real* const tice = ctx->tauice;
  auto make_point = [&]() -> SrcePoint {
    return SrcePoint(p, g, q, f, in, ctx->spec, ctx->wn1, ctx->cg1, *ctx->o, ctx->whitecap,
                     ctx->taubbl, ctx->tauice, *ctx->st, ctx->rw, ctx->iw, ctx->dw, ctx->bedform);
  };
  oc.dtdyn = oc.dtdyn / static_cast<Real>(mxi(stc.nsteps, 1));
  oc.fcut = stc.fhigh * kTpiInv;
  Real efinish = 0, mwxfinish = 0, mwyfinish = 0;
  for (int ik = 0; ik < nk; ++ik) {
    const Real eband = sh[ik], a1band = sh[nk + ik], b1band = sh[2 * nk + ik];
    efinish = (g.dden[ik] * eband) / cg1_p[ik] + efinish;
    mwxfinish = (((g.dden[ik] * a1band) / cg1_p[ik]) * wn1_p[ik]) / g.sig[ik] + mwxfinish;
    mwyfinish = (wn1_p[ik] * ((g.dden[ik] * b1band) / cg1_p[ik])) / g.sig[ik] + mwyfinish;
  }
  const Real dtg = ctx->dtg;
  oc.tauox = ((oc.tauwix + mwxfinish * kGrav) - tbbl[0]) / dtg;
  oc.tauoy = ((oc.tauwiy + mwyfinish * kGrav) - tbbl[1]) / dtg;
  if ((p.ic4 || p.ic1) && p.ic_numerics) {
    tice[0] = tice[0] / dtg;
    tice[1] = tice[1] / dtg;
    oc.tauox = oc.tauox - tice[0];
    oc.tauoy = oc.tauoy - tice[1];
  }
  oc.tauwix = oc.tauwix / dtg;
  oc.tauwiy = oc.tauwiy / dtg;
  oc.tauwnx = oc.tauwnx / dtg;
  oc.tauwny = oc.tauwny / dtg;
  tbbl[0] = tbbl[0] / dtg;
  tbbl[1] = tbbl[1] / dtg;
  Real c = 0, s = 0;
  sincos_r(oc.ustdir, s, c);
  const Real k = oc.ustar * (oc.ustar * (ctx->coef * (ctx->sds4.dair * ctx->coef)));
  oc.tauocx = k * c + (oc.tauox - oc.tauwix) * kDwat;
  oc.tauocy = k * s + (oc.tauoy - oc.tauwiy) * kDwat;
  const Real dg = kDwat * kGrav;
  oc.phioc = (((oc.phiaw + efinish) - oc.phibbl) * dg) / dtg;
  oc.phiaw = (oc.phiaw * dg) / dtg;
  oc.phibbl = (oc.phibbl * dg) / dtg;

  if ((p.ic4 || p.ic1) && p.ic_numerics)
    oc.phice = (((static_cast<Real>(-1.) * kDwat) * kGrav) * oc.phice) / dtg;

  if (ctx->inflags24 && ctx->ice > static_cast<Real>(0.) && !p.ic_numerics) {
    const SrcePoint x = make_point();
    if (p.ic4 || p.ic1) x.ice_source();
    if (p.is1) w3sis1_point(p, g.is1, spec_p, ctx->ice, x.vsir);
    Real* const spec2_p = ctx->spec2(nspec);
    for (int is = 0; is < nspec; ++is) spec2_p[is] = spec_p[is];
    tice[0] = 0;
    tice[1] = 0;
    oc.phice = 0;
    for (int ik = 0; ik < nk; ++ik) {
      double att = 1.;
      if (p.ic4 || p.ic1) att = dm::expf((ctx->ice * ctx->vdic(p)[ik * nth]) * dtg);
      for (int ith = 0; ith < nth; ++ith)
        spec_p[ith + ik * nth] =
            static_cast<Real>(att * static_cast<double>(spec2_p[ith + ik * nth]));
      const Real factor = g.dden[ik] / cg1_p[ik];
      const Real factor2 = ((factor * kGrav) * wn1_p[ik]) / g.sig[ik];
      for (int ith = 0; ith < nth; ++ith) {
        const int is = ith + ik * nth;
        oc.phice = oc.phice + (spec_p[is] - spec2_p[is]) * factor;
        tice[0] = tice[0] - ((spec_p[is] - spec2_p[is]) * factor2) * g.ecos[is];
        tice[1] = tice[1] - ((spec_p[is] - spec2_p[is]) * factor2) * g.esin[is];
      }
    }
    oc.phice = (((static_cast<Real>(-1.) * kDwat) * kGrav) * oc.phice) / dtg;
    tice[0] = tice[0] / dtg;
    tice[1] = tice[1] / dtg;
  }

  if (p.fld2) {
    const SrcePoint x = make_point();
    calc_fpi(spec_p, cg1_p, oc.fpi, x.vsin, nk, nth, q.xfr, g.sig, g.dden, q.fte, p.fttr, x.wnf);
    if (ctx->spr4.u > static_cast<Real>(10.) && stc.hstot > static_cast<Real>(0.5)) {
      const Real fpia = mn(oc.fpi / kTpi, static_cast<Real>(2.));
      Real su = 0, cu = 0;
      sincos_r(ctx->spr4.udir, su, cu);
      const Real cw = ctx->spr4.u * ctx->coef;
      oc.fld2_status = ww::fld2::w3fld2(spec_p, fpia, cw * cu, cw * su, q.zzwnd, stc.depth,
                                        ctx->sds4.dair, nk, nth, q.xfr, q.dth, g.sig, f.th,
                                        p.tail_id, p.tail_lev, p.tail_tran1, p.tail_tran2,
                                        oc.ustar, oc.ustdir, oc.charn, x.st4w, p.nktmax);
    } else {
      oc.charn = p.fldalpha;
    }
  }
  if (in.use_ref1 &&
      (in.reflc[0] > 0 || in.reflc[1] > 0 || (in.reflc[3] > 0 && in.berg > 0))) {
    const Ref1Params& rp = g.ref1;
    Real* const vref_p = ctx->vref(nspec);
    w3sref_point(rp, g.sig_ref1, g.dden, g.ecos, g.esin, in.iobpd, in.clats, in.hpfac, in.hqfac,
                 in.si, spec_p, cg1_p, in.reflc, in.refld, in.trnx, in.trny, in.berg, dtg, vref_p);
    if (rp.gtype == kUngType && rp.refpars[2] < static_cast<Real>(0.5) && in.iobp == 0) {
      for (int ik = 0; ik < nk; ++ik)
        for (int ith = 0; ith < nth; ++ith) {
          const int is = ith + ik * nth;
          if (in.iobpd[ith] == 0) spec_p[is] = dtg * vref_p[is];
        }
    } else {
      for (int is = 0; is < nspec; ++is) spec_p[is] = spec_p[is] + dtg * vref_p[is];
    }
  }
}

}  // namespace srce_detail

/// Team-parallel W3SRCE for CUDA: distributes every independent spectral and frequency loop
/// across team threads (init, W3SPR4, W3SLN1, W3SIN4, W3SNL1, W3SDS4, W3SDB1, W3SBT1, source
/// sums, time-step candidates, spectrum updates, diagnostic division terms, MLIM/SEED/tail,
/// finish band sums and clipping) while keeping every cross-bin reduction in exact Fortran
/// order. Reuses snl1::TeamScratch buffers (nw.sa1..da1m) outside DIA for zero extra shared
/// memory. When kStandardLab is true, dead optional-switch code paths (REF1, IC4, IC1, IS1,
/// BT4, TR1, FLD2, SEED, STAB3, SDS4 cases 2/3, analytic tail) are eliminated at compile time
/// to cut register pressure and local-memory stack usage.
template <bool kStandardLab, class TeamMember>
KOKKOS_INLINE_FUNCTION void w3srce_team_device(
    const TeamMember& team, const Params& p, const Grid& g, const st4::Params& q,
    const st4::Fields& f, const snl1::Config& nc, const snl1::Tables& nt, const Real* nsig,
    const snl1::TeamScratch& nw, const PointIn& in, Real* spec, const Real* wn1, const Real* cg1,
    PointScalars& o, Real* whitecap, Real* taubbl, Real* tauice, State& st, Real* rw, int* iw,
    double* dw, Real* bedform = nullptr) {
  using srce_detail::DeviceCtx;
  using srce_detail::mn;
  using srce_detail::mni;
  using srce_detail::mx;
  using srce_detail::mxi;

  const int nk = p.nk;
  const int nth = p.nth;
  const int nspec = p.nspec;
  DeviceCtx* const ctx = reinterpret_cast<DeviceCtx*>(nw.dev_ctx);

  // 1. Initialisation (:869-1179). Populate the L0 shared-memory DeviceCtx once on thread 0
  //    alongside the parallel zeroing of per-point scratch arrays, then synchronize once.
  {
    const int has_ic = (p.ic4 || p.ic1) ? 1 : 0;
    Real* const vstr_init =
        rw + (18 + (p.ref1 ? 1 : 0) + 2 * has_ic + p.is1) * nspec + nth + (2 + has_ic) * nk;
    Real* const vdtr_init = vstr_init + p.tr1 * nspec;
    Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nspec), [&](const int is) {
      rw[12 * nspec + is] = 0;  // vd
      if constexpr (!kStandardLab) {
        if (p.tr1) {
          vstr_init[is] = 0;
          vdtr_init[is] = 0;
        }
      }
      rw[11 * nspec + is] = 0;  // vs
      rw[9 * nspec + is] = 0;   // vsbt
      rw[10 * nspec + is] = 0;  // vdbt
      rw[2 * nspec + is] = 0;   // vsln
      rw[3 * nspec + is] = 0;   // vsin
      rw[4 * nspec + is] = 0;   // vdin
      rw[5 * nspec + is] = 0;   // vsnl
      rw[6 * nspec + is] = 0;   // vdnl
      rw[7 * nspec + is] = 0;   // vsds
      rw[8 * nspec + is] = 0;   // vdds
      rw[13 * nspec + is] = 0;  // vsdb
      rw[14 * nspec + is] = 0;  // vddb
      rw[17 * nspec + is] = 0;  // brlambda
      const int ik = is / nth;
      const Real w = wn1[ik];
      rw[is] = p.facp / (g.sig[ik] * (w * (w * w)));  // dam
      rw[nspec + is] = w;                             // wn2
      rw[15 * nspec + is] = spec[is];                 // specinit
      if (in.it == 0) iw[is] = 1;                     // llws
    });
  }
  Kokkos::single(Kokkos::PerTeam(team), [&]() {
    const int has_ic = (p.ic4 || p.ic1) ? 1 : 0;
    Real* const st4w_p = rw + (18 + (p.ref1 ? 1 : 0) + 2 * has_ic + p.is1 + 2 * p.tr1) * nspec +
                         nth + (2 + has_ic) * nk + p.tr1 * (2 * nk + kTr1SaCols * nth);
    const Real sintail4 = q.sintailpar[3];
    new (nw.dev_ctx) DeviceCtx{
        nw,
        st4::Spr4TeamArgs{spec,      cg1,       wn1,       iw,         st4w_p,     in.u10abs,
                          in.u10dir, &o.tauwx,  &o.tauwy,  &o.ustar,   &o.ustdir,  &st.emean,
                          &st.fmean, &st.fmean1, &o.wnmean, &st.amax,  &st.cd,     &st.z0,
                          &o.charn,  &st.fmeanws, &st.dlwmean},
        st4::Sin4TeamArgs{spec,      cg1,        rw + nspec, &o.ustar,  &st.drat,   &st.z0,
                          &o.tauwx,  &o.tauwy,   &st.tauwax, &st.tauway, rw + 3 * nspec,
                          rw + 4 * nspec, st4w_p, iw,        in.u10abs, in.as,      in.u10dir},
        st4::Sds4TeamArgs{spec,      wn1,        cg1,       &o.ustar,   &o.ustdir,  &st.depth,
                          &st.dlwmean, rw + 7 * nspec, rw + 8 * nspec, rw + 17 * nspec, whitecap,
                          st4w_p,    iw + nspec, in.dair,   in.flogrd57, in.flogrd58},
        rw,
        iw,
        dw,
        spec,
        wn1,
        cg1,
        &o,
        &st,
        whitecap,
        taubbl,
        tauice,
        bedform,
        in.d_inp,
        in.ice,
        in.dtg,
        in.coef,
        sintail4,
        in.it,
        in.inflags24};
    st.depth = mx(in.d_inp, p.dmin);
    st.drat = in.dair / kDwat;
    st.icescaleln = mx(mn(static_cast<Real>(1.) - in.ice * p.icescales[0], 1), 0);
    st.icescalein = mx(mn(static_cast<Real>(1.) - in.ice * p.icescales[1], 1), 0);
    st.icescalenl = mx(mn(static_cast<Real>(1.) - in.ice * p.icescales[2], 1), 0);
    st.icescaleds = mx(0, mn(static_cast<Real>(1.) - in.ice * p.icescales[3], 1));
    o.dtdyn = 0;
    st.dttot = 0;
    st.nsteps = 0;
    o.phiaw = 0;
    o.charn = 0;
    o.tws = 0;
    o.phibbl = 0;
    o.tauwix = 0;
    o.tauwiy = 0;
    o.tauwnx = 0;
    o.tauwny = 0;
    st.tauwax = 0;
    st.tauway = 0;
    taubbl[0] = 0;
    taubbl[1] = 0;
    tauice[0] = 0;
    tauice[1] = 0;
    o.phice = 0;
    o.tauocx = 0;
    o.tauocy = 0;
    o.wnmean = 0;
    st.dlwmean = 0;
    for (int j = 0; j < 4; ++j) whitecap[j] = 0;
    if (sintail4 > static_cast<Real>(0.5)) {
      o.tauwx = 0;
      o.tauwy = 0;
    }
    if (in.it == 0) {
      o.tauwx = 0;
      o.tauwy = 0;
      // MetOcean 7.14 w3srcemd.F90:1071,1178,1891 (7b9081da).
      o.ustar = p.metocean714 ? 0.001f : 0.f;
      o.ustdir = 0;
    }
  });
  team.team_barrier();

  // Helper to construct a temporary SrcePoint on demand for rare non-standard single-thread calls.
  auto make_point = [&]() -> SrcePoint {
    return SrcePoint(p, g, q, f, in, ctx->spec, ctx->wn1, ctx->cg1, *ctx->o, ctx->whitecap,
                     ctx->taubbl, ctx->tauice, *ctx->st, ctx->rw, ctx->iw, ctx->dw, ctx->bedform);
  };

  if (ctx->it != 0) {
    st4::w3spr4_team(team, q, f, ctx->spr4, ctx->nw.ue);
    if (ctx->sintail4 > static_cast<Real>(0.5))
      st4::w3sin4_team<kStandardLab>(team, q, f, ctx->sin4, ctx->nw.ue);
  }
  st4::w3spr4_team(team, q, f, ctx->spr4, ctx->nw.ue);
  Kokkos::single(Kokkos::PerTeam(team), [&]() {
    PointScalars& oc = *ctx->o;
    State& stc = *ctx->st;
    oc.tws = static_cast<Real>(1.) / stc.fmeanws;
    stc.fage = 0;
    if (p.metocean714) oc.ustar = mx(0.001f, oc.ustar);
    stc.fhigh = mx((p.ffxfm + static_cast<Real>(0.)) * mx(stc.fmeanws, stc.fmean1),
                   p.ffxpm / oc.ustar);
    stc.done = 0;
  });
  team.team_barrier();

  // 2. Dynamic integration loop (:1210-2042).
  const bool ice_step = (!kStandardLab) && (p.ic4 || p.ic1) && p.ic_numerics && ctx->ice > 0;
  while (true) {
    Kokkos::single(Kokkos::PerTeam(team), [&]() { ctx->st->nsteps = ctx->st->nsteps + 1; });
    if (p.ln1) {
      Real* const sh = ctx->nw.ue;
      w3sln1_team(team, p, g.sig, g.ecos, g.esin, ctx->wn1, ctx->st->fhigh, ctx->o->ustar,
                  ctx->sin4.usdir, ctx->vsln(nspec), sh, sh + nth, sh + nth + nk);
    } else {
      team.team_barrier();
    }
    st4::w3sin4_team<kStandardLab>(team, q, f, ctx->sin4, ctx->nw.ue);

    // DIA (:1259-1263): owns nw for the duration of snl1_team.
    snl1::snl1_team(team, nc, nt, nsig, ctx->spec, ctx->cg1, ctx->o->wnmean * ctx->st->depth,
                    ctx->vsnl(nspec), ctx->vdnl(nspec), ctx->nw);
    team.team_barrier();

    // Triads (:1280, optional).
    if constexpr (!kStandardLab) {
      if (p.tr1) {
        Kokkos::single(Kokkos::PerTeam(team), [&]() { make_point().triads(); });
        team.team_barrier();
      }
    }

    // W3SDS4 (:1303): sh_brlambda = sh + 4*nk (length nspec), sh_bth0..sh_c2 = sh..sh+3*nk.
    st4::w3sds4_team<kStandardLab>(team, q, f, ctx->sds4, ctx->nw.ue);

    // W3SDB1 (:1321).
    w3sdb1_team(team, p, ctx->spec, ctx->st->depth, ctx->st->emean, ctx->st->fmean,
                ctx->o->wnmean, ctx->vsdb(nspec), ctx->vddb(nspec), ctx->nw.ue);

    // W3SBT1 / W3SBT4 (:1339 / :1686).
    if constexpr (!kStandardLab) {
      if (p.bt4) {
        Kokkos::single(Kokkos::PerTeam(team), [&]() {
          const SrcePoint x = make_point();
          w3sbt4_point(g.bt4, g.sig, g.dden, g.ecos, g.esin, g.bt4_fwtable, g.bt4_erftable,
                       x.spec, x.cg1, x.wn1, x.st.depth, in.d50, in.psic, x.taubbl, x.bedform,
                       x.vsbt, x.vdbt, x.cbeta);
        });
        team.team_barrier();
      } else {
        Real* const sh = ctx->nw.ue;
        w3sbt1_team(team, p, g.sig, g.mapwn, ctx->spec, ctx->cg1, ctx->wn1, ctx->st->depth,
                    ctx->vsbt(nspec), ctx->vdbt(nspec), sh, sh + nk);
      }
    } else {
      Real* const sh = ctx->nw.ue;
      w3sbt1_team(team, p, g.sig, g.mapwn, ctx->spec, ctx->cg1, ctx->wn1, ctx->st->depth,
                  ctx->vsbt(nspec), ctx->vdbt(nspec), sh, sh + nk);
    }

    // Optional ice source / scattering (:1732).
    if constexpr (!kStandardLab) {
      if (ice_step && ctx->o->ic4_status != 201 && ctx->o->ic1_status != ic1_detail::kExtcde) {
        Kokkos::single(Kokkos::PerTeam(team), [&]() { make_point().ice_source(); });
        team.team_barrier();
      }
      if (p.is1 && p.ic_numerics && ctx->ice > 0) {
        Kokkos::single(Kokkos::PerTeam(team), [&]() {
          const SrcePoint x = make_point();
          w3sis1_point(p, g.is1, x.spec, ctx->ice, x.vsir);
        });
        team.team_barrier();
      }
    }

    // Dynamic time step (:1427-1564).
    Kokkos::single(Kokkos::PerTeam(team), [&]() {
      State& stc = *ctx->st;
      Real* const sh = ctx->nw.ue;
      stc.nkh = mni(nk, st4::fint(p.facti1 * dm::logf(mx(static_cast<Real>(1.E-7), stc.fhigh)) +
                                  p.facti2));
      stc.nkh1 = mni(nk, stc.nkh + 1);
      stc.nspech = stc.nkh1 * nth;
      sh[nspec + 0] = mn(p.dtmax, ctx->dtg - stc.dttot);
      sh[nspec + 1] = mx(ctx->dam()[nspec - 1], p.xflt * stc.amax);
    });
    team.team_barrier();

    {
      Real* const sh = ctx->nw.ue;
      const State& stc = *ctx->st;
      const int nspech = stc.nspech;
      const Real dt_init = sh[nspec + 0];
      const Real afilt = sh[nspec + 1];
      Real* const dam_p = ctx->dam();
      Real* const vsln_p = ctx->vsln(nspec);
      Real* const vsin_p = ctx->vsin(nspec);
      Real* const vdin_p = ctx->vdin(nspec);
      Real* const vsnl_p = ctx->vsnl(nspec);
      Real* const vdnl_p = ctx->vdnl(nspec);
      Real* const vsds_p = ctx->vsds(nspec);
      Real* const vdds_p = ctx->vdds(nspec);
      Real* const vsbt_p = ctx->vsbt(nspec);
      Real* const vdbt_p = ctx->vdbt(nspec);
      Real* const vs_p = ctx->vs(nspec);
      Real* const vd_p = ctx->vd(nspec);
      Real* const specinit_p = ctx->specinit(nspec);
      const int inflags24 = ctx->inflags24;
      // Parallel source sum + per-thread strided min for dt (mn is associative on positive floats).
      const int tid_dt = team.team_rank();
      const int tsz_dt = team.team_size();
      Real dt_loc = dt_init;
      for (int is = tid_dt; is < nspech; is += tsz_dt) {
        if (inflags24) {
          vsnl_p[is] = stc.icescalenl * vsnl_p[is];
          vdnl_p[is] = stc.icescalenl * vdnl_p[is];
          vsln_p[is] = stc.icescaleln * vsln_p[is];
          vsin_p[is] = stc.icescalein * vsin_p[is];
          vdin_p[is] = stc.icescalein * vdin_p[is];
          vsds_p[is] = stc.icescaleds * vsds_p[is];
          vdds_p[is] = stc.icescaleds * vdds_p[is];
          if constexpr (!kStandardLab) {
            if (ice_step) {
              Real* const vsic_p = ctx->vsic(p);
              Real* const vdic_p = ctx->vdic(p);
              vsic_p[is] = ctx->ice * vsic_p[is];
              vdic_p[is] = ctx->ice * vdic_p[is];
            }
          }
        }
        Real vsi = (((vsln_p[is] + vsin_p[is]) + vsnl_p[is]) + vsds_p[is]) + vsbt_p[is];
        Real vdi = ((vdin_p[is] + vdnl_p[is]) + vdds_p[is]) + vdbt_p[is];
        if constexpr (!kStandardLab) {
          if (p.tr1) {
            vsi = vsi + ctx->vstr(p)[is];
            vdi = vdi + ctx->vdtr(p)[is];
          }
          if (ice_step) {
            vsi = vsi + ctx->vsic(p)[is];
            vdi = vdi + ctx->vdic(p)[is];
          }
        }
        vs_p[is] = vsi;
        vd_p[is] = vdi;
        const Real damax = mn(mx(p.xrel * specinit_p[is], afilt), dam_p[is]);
        const Real afac =
            static_cast<Real>(1.) / mx(Kokkos::abs(vsi / damax), static_cast<Real>(1.E-10));
        const Real cand =
            afac / mx(mn(vdi, static_cast<Real>(0.)) * afac + static_cast<Real>(1.),
                      static_cast<Real>(1.E-10));
        dt_loc = mn(dt_loc, cand);
      }
      const int nt_active = mni(tsz_dt, nspech);
      if (tid_dt < nt_active) sh[tid_dt] = dt_loc;
      team.team_barrier();

      Kokkos::single(Kokkos::PerTeam(team), [&]() {
        PointScalars& oc = *ctx->o;
        State& stm = *ctx->st;
        Real dt = dt_init;
        for (int r = 0; r < nt_active; ++r) dt = mn(dt, sh[r]);
        dt = mx(dt, static_cast<Real>(0.5));
        oc.dtdyn = oc.dtdyn + dt;
        const Real rest = ctx->dtg - stm.dttot;
        const int idt = 1 + st4::fint((rest * static_cast<Real>(0.99)) / dt);
        dt = rest / static_cast<Real>(idt);
        const bool shave = dt < p.dtmin && dt < rest;
        oc.shave = shave ? 1 : 0;
        dt = mx(mn(p.dtmin, rest), dt);
        stm.dt = dt;
        stm.hdt = dt;
        stm.dttot = stm.dttot + dt;
      });
      team.team_barrier();

      // Fused spectrum update (:1761-1808 + DB1 + optional TR1).
      const Real dt = ctx->st->dt;
      const Real hdt = ctx->st->hdt;
      const bool shave = ctx->o->shave != 0;
      Real* const spec_p = ctx->spec;
      Real* const vsdb_p = ctx->vsdb(nspec);
      Real* const vddb_p = ctx->vddb(nspec);
      Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nspech), [&](const int is) {
        Real sp = spec_p[is];
        const Real einc1 = (dt * vs_p[is]) / mx(static_cast<Real>(1.) - hdt * vd_p[is], 1);
        if (shave) {
          const Real einc2 = Kokkos::copysign(mn(Kokkos::abs(einc1), dam_p[is]), einc1);
          sp = mx(sp + einc2, static_cast<Real>(0.));
        } else {
          sp = mx(sp + einc1, static_cast<Real>(0.));
        }
        const Real einc_db = (dt * vsdb_p[is]) / mx(static_cast<Real>(1.) - hdt * vddb_p[is], 1);
        sp = mx(sp + einc_db, static_cast<Real>(0.));
        if constexpr (!kStandardLab) {
          if (p.tr1) {
            const Real einc_tr =
                (ctx->vstr(p)[is] * dt) / mx(static_cast<Real>(1.) - hdt * ctx->vdtr(p)[is], 1);
            sp = mx(sp + einc_tr, static_cast<Real>(0.));
          }
        }
        spec_p[is] = sp;
      });
      team.team_barrier();

      // Diagnostics (:1815-1851): compute per-bin divisions in parallel, fold in exact (IK, ITH)
      // order.
      Real* const sa1 = ctx->nw.sa1;
      Real* const sa2 = ctx->nw.sa2;
      Real* const da1p = ctx->nw.da1p;
      const Real* const cg1_p = ctx->cg1;
      Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nspec), [&](const int is) {
        const int ik = is / nth;
        const Real factor = g.dden[ik] / cg1_p[ik];
        sa1[is] = ((vsin_p[is] * dt) * factor) / mx(static_cast<Real>(1.) - vdin_p[is] * dt, 1);
        sa2[is] = ((vsbt_p[is] * dt) * factor) / mx(static_cast<Real>(1.) - vdbt_p[is] * dt, 1);
        da1p[is] = spec_p[is] * factor;
      });
      team.team_barrier();

      if constexpr (kStandardLab) {
        // Fold the 4 independent diagnostic sums concurrently across independent warps on CUDA
        // (or 4 threads on host), keeping exact (IK, ITH) summation order for every sum.
#if defined(__CUDA_ARCH__)
        const int tsz = team.team_size();
        const int tid = team.team_rank();
        if (tsz >= 128) {
          if (tid == 0) {
            PointScalars& oc = *ctx->o;
            const State& stm = *ctx->st;
            Real ph = oc.phiaw;
            for (int is = 0; is < nspec; ++is) ph = sa1[is] + ph;
            oc.phiaw = ph;
            oc.tauwix = oc.tauwix + (oc.tauwx * stm.drat) * dt;
            oc.tauwiy = oc.tauwiy + (oc.tauwy * stm.drat) * dt;
            oc.tauwnx = oc.tauwnx + (stm.drat * stm.tauwax) * dt;
            oc.tauwny = oc.tauwny + (stm.drat * stm.tauway) * dt;
          } else if (tid == 32) {
            PointScalars& oc = *ctx->o;
            Real pb = oc.phibbl;
            for (int is = 0; is < nspec; ++is) pb = pb - sa2[is];
            oc.phibbl = pb;
          } else if (tid == 64) {
            Real wc2 = 0;
            for (int is = 0; is < nspec; ++is)
              if (vsin_p[is] > static_cast<Real>(0.)) wc2 = wc2 + da1p[is];
            ctx->whitecap[2] = Kokkos::sqrt(wc2) * static_cast<Real>(4.);
          } else if (tid == 96) {
            Real hs = 0;
            for (int is = 0; is < nspec; ++is) hs = hs + da1p[is];
            ctx->st->hstot = Kokkos::sqrt(hs) * static_cast<Real>(4.);
          }
        } else if (tsz >= 64) {
          if (tid == 0) {
            PointScalars& oc = *ctx->o;
            const State& stm = *ctx->st;
            Real ph = oc.phiaw;
            Real pb = oc.phibbl;
            for (int is = 0; is < nspec; ++is) {
              ph = sa1[is] + ph;
              pb = pb - sa2[is];
            }
            oc.phiaw = ph;
            oc.phibbl = pb;
            oc.tauwix = oc.tauwix + (oc.tauwx * stm.drat) * dt;
            oc.tauwiy = oc.tauwiy + (oc.tauwy * stm.drat) * dt;
            oc.tauwnx = oc.tauwnx + (stm.drat * stm.tauwax) * dt;
            oc.tauwny = oc.tauwny + (stm.drat * stm.tauway) * dt;
          } else if (tid == 32) {
            Real wc2 = 0;
            Real hs = 0;
            for (int is = 0; is < nspec; ++is) {
              const Real d1p = da1p[is];
              if (vsin_p[is] > static_cast<Real>(0.)) wc2 = wc2 + d1p;
              hs = hs + d1p;
            }
            ctx->whitecap[2] = Kokkos::sqrt(wc2) * static_cast<Real>(4.);
            ctx->st->hstot = Kokkos::sqrt(hs) * static_cast<Real>(4.);
          }
        } else {
          Kokkos::single(Kokkos::PerTeam(team), [&]() {
            PointScalars& oc = *ctx->o;
            State& stm = *ctx->st;
            Real ph = oc.phiaw;
            Real pb = oc.phibbl;
            Real wc2 = 0;
            Real hstot = 0;
            for (int is = 0; is < nspec; ++is) {
              ph = sa1[is] + ph;
              pb = pb - sa2[is];
              const Real d1p = da1p[is];
              if (vsin_p[is] > static_cast<Real>(0.)) wc2 = wc2 + d1p;
              hstot = hstot + d1p;
            }
            oc.phiaw = ph;
            oc.phibbl = pb;
            ctx->whitecap[2] = Kokkos::sqrt(wc2) * static_cast<Real>(4.);
            stm.hstot = Kokkos::sqrt(hstot) * static_cast<Real>(4.);
            oc.tauwix = oc.tauwix + (oc.tauwx * stm.drat) * dt;
            oc.tauwiy = oc.tauwiy + (oc.tauwy * stm.drat) * dt;
            oc.tauwnx = oc.tauwnx + (stm.drat * stm.tauwax) * dt;
            oc.tauwny = oc.tauwny + (stm.drat * stm.tauway) * dt;
          });
        }
#else
        if (team.team_size() >= 4) {
          const int tid = team.team_rank();
          if (tid == 0) {
            PointScalars& oc = *ctx->o;
            const State& stm = *ctx->st;
            Real ph = oc.phiaw;
            for (int is = 0; is < nspec; ++is) ph = sa1[is] + ph;
            oc.phiaw = ph;
            oc.tauwix = oc.tauwix + (oc.tauwx * stm.drat) * dt;
            oc.tauwiy = oc.tauwiy + (oc.tauwy * stm.drat) * dt;
            oc.tauwnx = oc.tauwnx + (stm.drat * stm.tauwax) * dt;
            oc.tauwny = oc.tauwny + (stm.drat * stm.tauway) * dt;
          } else if (tid == 1) {
            PointScalars& oc = *ctx->o;
            Real pb = oc.phibbl;
            for (int is = 0; is < nspec; ++is) pb = pb - sa2[is];
            oc.phibbl = pb;
          } else if (tid == 2) {
            Real wc2 = 0;
            for (int is = 0; is < nspec; ++is)
              if (vsin_p[is] > static_cast<Real>(0.)) wc2 = wc2 + da1p[is];
            ctx->whitecap[2] = Kokkos::sqrt(wc2) * static_cast<Real>(4.);
          } else if (tid == 3) {
            Real hs = 0;
            for (int is = 0; is < nspec; ++is) hs = hs + da1p[is];
            ctx->st->hstot = Kokkos::sqrt(hs) * static_cast<Real>(4.);
          }
        } else {
          Kokkos::single(Kokkos::PerTeam(team), [&]() {
            PointScalars& oc = *ctx->o;
            State& stm = *ctx->st;
            ctx->whitecap[2] = 0;
            Real hstot = 0;
            for (int is = 0; is < nspec; ++is) {
              oc.phiaw = sa1[is] + oc.phiaw;
              oc.phibbl = oc.phibbl - sa2[is];
              if (vsin_p[is] > static_cast<Real>(0.)) ctx->whitecap[2] = ctx->whitecap[2] + da1p[is];
              hstot = hstot + da1p[is];
            }
            ctx->whitecap[2] = Kokkos::sqrt(ctx->whitecap[2]) * static_cast<Real>(4.);
            stm.hstot = Kokkos::sqrt(hstot) * static_cast<Real>(4.);
            oc.tauwix = oc.tauwix + (oc.tauwx * stm.drat) * dt;
            oc.tauwiy = oc.tauwiy + (oc.tauwy * stm.drat) * dt;
            oc.tauwnx = oc.tauwnx + (stm.drat * stm.tauwax) * dt;
            oc.tauwny = oc.tauwny + (stm.drat * stm.tauway) * dt;
          });
        }
#endif
      } else {
        Kokkos::single(Kokkos::PerTeam(team), [&]() {
          PointScalars& oc = *ctx->o;
          State& stm = *ctx->st;
          Real* const wc = ctx->whitecap;
          Real* const tice = ctx->tauice;
          const Real* const wn1_p = ctx->wn1;
          const Real* const vsic_p = ctx->vsic(p);
          const Real* const vdic_p = ctx->vdic(p);
          wc[2] = 0;
          Real hstot = 0;
          for (int ik = 0; ik < nk; ++ik) {
            const Real factor = g.dden[ik] / cg1_p[ik];
            for (int ith = 0; ith < nth; ++ith) {
              const int is = ik * nth + ith;
              oc.phiaw = sa1[is] + oc.phiaw;
              oc.phibbl = oc.phibbl - sa2[is];
              if (ice_step) {
                const Real factor2 = ((factor * kGrav) * wn1_p[ik]) / g.sig[ik];
                const Real denom = mx(static_cast<Real>(1.) - hdt * vdic_p[is], 1);
                oc.phice = oc.phice + ((vsic_p[is] * dt) * factor) / denom;
                tice[0] = tice[0] - (((factor2 * g.ecos[is]) * vsic_p[is]) * dt) / denom;
                tice[1] = tice[1] - (((factor2 * g.esin[is]) * vsic_p[is]) * dt) / denom;
              }
              if (vsin_p[is] > static_cast<Real>(0.)) wc[2] = wc[2] + da1p[is];
              hstot = hstot + da1p[is];
            }
          }
          wc[2] = Kokkos::sqrt(wc[2]) * static_cast<Real>(4.);
          stm.hstot = Kokkos::sqrt(hstot) * static_cast<Real>(4.);
          oc.tauwix = oc.tauwix + (oc.tauwx * stm.drat) * dt;
          oc.tauwiy = oc.tauwiy + (oc.tauwy * stm.drat) * dt;
          oc.tauwnx = oc.tauwnx + (stm.drat * stm.tauwax) * dt;
          oc.tauwny = oc.tauwny + (stm.drat * stm.tauway) * dt;
        });
      }
      team.team_barrier();
    }

    st4::w3spr4_team(team, q, f, ctx->spr4, ctx->nw.ue);  // :1878

    // Post-SPR4: FAGE, FHIGH, NKH, MLIM (:1932-1965).
    Kokkos::single(Kokkos::PerTeam(team),
                   [&]() { srce_detail::srce_post_spr4_single(p, g, ctx); });
    team.team_barrier();

    if (ctx->nw.ue[0] != static_cast<Real>(0)) {
      const Real em = ctx->nw.ue[1];
      const Real old_emean = ctx->nw.ue[2];
      Real* const spec_p = ctx->spec;
      Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nspec),
                           [&](const int is) { spec_p[is] = em * (spec_p[is] / old_emean); });
      team.team_barrier();
    }

    if constexpr (!kStandardLab) {
      if (p.seed) {
        const int ik0 = mni(nk, ctx->st->nkh);
        const int seed_bins = (nk - ik0 + 1) * nth;
        Real* const spec_p = ctx->spec;
        const Real* const wn1_p = ctx->wn1;
        const Real u10abs = ctx->spr4.u;
        const Real u10dir = ctx->spr4.udir;
        const Real ice = ctx->ice;
        const int inflags24 = ctx->inflags24;
        Kokkos::parallel_for(Kokkos::TeamThreadRange(team, seed_bins), [&](const int idx) {
          const int ik = ik0 + idx / nth;
          const int ith = 1 + idx % nth;
          const Real uc = (p.facsd * kGrav) / g.sig[ik - 1];
          const Real w = wn1_p[ik - 1];
          Real slev = ((mn(mx(u10abs / uc - static_cast<Real>(1.), static_cast<Real>(0.)),
                           static_cast<Real>(1.)) *
                        6.25E-4F) /
                       ((w * w) * w)) /
                      g.sig[ik - 1];
          if (inflags24) slev = (static_cast<Real>(1.) - ice) * slev;
          const Real c = mx(dm::cosf(u10dir - f.th(ith - 1)), static_cast<Real>(0.));
          const int is = ith + (ik - 1) * nth - 1;
          spec_p[is] = mx(slev * (c * c), spec_p[is]);
        });
        team.team_barrier();
      }
    }

    // Parametric tail (:1985-1997): sequential in IK, parallel across NTH per row.
    {
      Real* const spec_p = ctx->spec;
      for (int ik = ctx->st->nkh; ik < nk; ++ik) {
        Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nth), [&](const int ith) {
          spec_p[ith + ik * nth] = spec_p[ith + (ik - 1) * nth] * p.fachfa + static_cast<Real>(0.);
        });
        team.team_barrier();
      }
    }

    st4::w3sin4_team<kStandardLab>(team, q, f, ctx->sin4, ctx->nw.ue);  // :2007

    if (ctx->sintail4 < static_cast<Real>(0.5))
      st4::w3spr4_team(team, q, f, ctx->spr4, ctx->nw.ue);  // :2012
    Kokkos::single(Kokkos::PerTeam(team), [&]() {
      State& stc = *ctx->st;
      stc.done = stc.dttot >= static_cast<Real>(0.9999) * ctx->dtg ? 1 : 0;
    });
    team.team_barrier();
    if (ctx->st->done) break;
  }

  // 3. Finish (:2050-2350): per-IK band sums in parallel, IK fold and scalar outputs in single.
  {
    Real* const sh = ctx->nw.ue;
    const Real* const specinit_p = ctx->specinit(nspec);
    const Real* const spec_p = ctx->spec;
    Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nk), [&](const int ik) {
      Real eband = 0, a1band = 0, b1band = 0;
      const int base = ik * nth;
      for (int ith = 0; ith < nth; ++ith) {
        const Real diff = specinit_p[base + ith] - spec_p[base + ith];
        eband = diff + eband;
        a1band = g.ecos[ith] * diff + a1band;
        b1band = g.esin[ith] * diff + b1band;
      }
      sh[ik] = eband;
      sh[nk + ik] = a1band;
      sh[2 * nk + ik] = b1band;
    });
  }
  team.team_barrier();

  Kokkos::single(Kokkos::PerTeam(team), [&]() {
    if constexpr (kStandardLab) {
      srce_detail::srce_finish_single_std(p, g, ctx);
    } else {
      srce_detail::srce_finish_single_gen(p, g, q, f, in, ctx);
    }
  });
  team.team_barrier();

  {
    const int nlast = (nspec % 4 == 3) ? nspec - 1 : nspec;
    const int it = ctx->it;
    const Real* const specinit_p = ctx->specinit(nspec);
    Real* const spec_p = ctx->spec;
    Kokkos::parallel_for(Kokkos::TeamThreadRange(team, nspec), [&](const int is) {
      Real sp = (it == 0) ? specinit_p[is] : spec_p[is];
      spec_p[is] = (is < nlast) ? mx(sp, static_cast<Real>(0.)) : mx(static_cast<Real>(0.), sp);
    });
  }
}

/// The largest number of points one team of w3srce_lanes takes.
inline constexpr int kSrceMaxLanes = 8;

/// W3SRCE for the `nl` points of `x` (1 <= nl <= kSrceMaxLanes), run by the whole team: each
/// section runs for every point still in the loop, one point after the other, and each point's
/// DIA on the whole team in the team's scratch. Every point runs the statements and the number
/// of steps it runs alone in w3srce_team; the points only take turns.
template <class TeamMember>
KOKKOS_INLINE_FUNCTION void w3srce_lanes(const TeamMember& team, const snl1::Config& nc,
                                         const snl1::Tables& nt, const Real* nsig,
                                         const snl1::TeamScratch& nw, const SrcePoint* x,
                                         const int nl) {
  Kokkos::single(Kokkos::PerTeam(team), [&]() {
    for (int l = 0; l < nl; ++l) x[l].init();
  });
  team.team_barrier();
  // W3SIN4 for the points listed in `on`, one point per vector lane (st4::w3sin4_lanes), with
  // each point's arguments of SrcePoint::sin4.
  const auto sin4_lanes = [&](const int* on, const int n) {
    if (n == 0) return;
    const Real *a[kSrceMaxLanes] = {}, *cg[kSrceMaxLanes] = {}, *k[kSrceMaxLanes] = {};
    Real u[kSrceMaxLanes] = {}, ustar[kSrceMaxLanes] = {}, drat[kSrceMaxLanes] = {},
         as[kSrceMaxLanes] = {}, usdir[kSrceMaxLanes] = {}, z0[kSrceMaxLanes] = {};
    Real *tauwx[kSrceMaxLanes] = {}, *tauwy[kSrceMaxLanes] = {}, *tauwnx[kSrceMaxLanes] = {},
         *tauwny[kSrceMaxLanes] = {}, *s[kSrceMaxLanes] = {}, *d[kSrceMaxLanes] = {},
         *work[kSrceMaxLanes] = {};
    int* llws[kSrceMaxLanes] = {};
    for (int j = 0; j < n; ++j) {
      const SrcePoint& y = x[on[j]];
      a[j] = y.spec;
      cg[j] = y.cg1;
      k[j] = y.wn2;
      u[j] = y.in.u10abs;
      ustar[j] = y.o.ustar;
      drat[j] = y.st.drat;
      as[j] = y.in.as;
      usdir[j] = y.in.u10dir;
      z0[j] = y.st.z0;
      tauwx[j] = &y.o.tauwx;
      tauwy[j] = &y.o.tauwy;
      tauwnx[j] = &y.st.tauwax;
      tauwny[j] = &y.st.tauway;
      s[j] = y.vsin;
      d[j] = y.vdin;
      llws[j] = y.llws;
      work[j] = y.st4w;
    }
    st4::w3sin4_lanes<kSrceMaxLanes>(x[on[0]].q, x[on[0]].f, n, a, cg, k, u, ustar, drat, as,
                                     usdir, z0, tauwx, tauwy, tauwnx, tauwny, s, d, llws, work);
  };
  // W3SDS4 for the points listed in `on`, one point per vector lane (st4::w3sds4_lanes).
  const auto sds4_lanes = [&](const int* on, const int n) {
    if (n == 0) return;
    st4::Sds4Args pt[kSrceMaxLanes];
    st4::Sds4Work wk[kSrceMaxLanes];
    for (int j = 0; j < n; ++j) {
      pt[j] = x[on[j]].sds4_args();
      wk[j] = x[on[j]].sds4_work();
    }
    st4::w3sds4_lanes<kSrceMaxLanes>(x[on[0]].q, x[on[0]].f, n, pt, wk);
  };
  while (true) {
    // st.done changes only in step_c_end, so the points in the loop are the same for the whole
    // step.
    int on[kSrceMaxLanes];
    int non = 0;
    for (int l = 0; l < nl; ++l)
      if (!x[l].st.done) on[non++] = l;
    Kokkos::single(Kokkos::PerTeam(team), [&]() {
      for (int j = 0; j < non; ++j) x[on[j]].step_a_sln1();
      sin4_lanes(on, non);  // :1239
    });
    team.team_barrier();
    for (int j = 0; j < non; ++j) {
      x[on[j]].dia(team, nc, nt, nsig, nw);
      team.team_barrier();
    }
    Kokkos::single(Kokkos::PerTeam(team), [&]() {
      for (int j = 0; j < non; ++j) x[on[j]].triads();
      sds4_lanes(on, non);  // :1303
      for (int j = 0; j < non; ++j) x[on[j]].step_c_after_sds4();
      sin4_lanes(on, non);  // :2007
      for (int j = 0; j < non; ++j) x[on[j]].step_c_end();
    });
    team.team_barrier();
    bool all = true;
    for (int l = 0; l < nl; ++l) all = all && x[l].st.done != 0;
    if (all) break;
  }
  Kokkos::single(Kokkos::PerTeam(team), [&]() {
    for (int l = 0; l < nl; ++l) x[l].finish();
  });
}

}  // namespace ww::srce
