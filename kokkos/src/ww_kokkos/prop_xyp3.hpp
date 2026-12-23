// kokkos/src/ww_kokkos/prop_xyp3.hpp
// W3XYP3, ported to Kokkos: third-order ULTIMATE QUICKEST propagation in
// physical space of one spectral bin on a regular (or curvilinear) grid, with
// Tolman's garden-sprinkler averaging. Phase 1, translated, not regtested.
//
// WW3 heritage: WW3-noaa/model/src/w3pro3md.F90:641-1477 at NOAA-EMC/WW3
// 03adda91; author H. L. Tolman, curvilinear version W. E. Rogers and T. J.
// Campbell. W3_S, W3_T* output, W3_OMPH directives and the W3_MGP/W3_MGG moving
// grid terms are not in switch_lab_shrd and are not ported; W3_UNO is not
// either, so the sweeps are W3QCK3 (prop_qck3.hpp). A kernel never prints: the
// tripole abort of :868-874 is the caller's check.
//
// Arithmetic checked against gfortran 16.2 -O3 GIMPLE and assembly of
// w3pro3md.F90 (WW3's own CMake Release flags, switch_lab_shrd): no libm call
// but lroundf (NINT, :931; the C++ calls roundf and converts, which gives the
// same parity for every input), no FMA, no vectorised loop, MINVAL/MAXVAL inlined
// as in-order scans, SQRT of :890 dead and deleted, 0.575*GRAV and DERA*RADIUS
// folded, every MIN/MAX in the operand order of the emitted maxss/minss
// (spec_W3XYP3.md, section 3). The Fortran runs serially for one ISP, in
// source order, as W3WAVE calls it (w3wavemd.F90:1944-2001, no OpenMP there
// under this switch).
// SPDX-FileCopyrightText: 2009 National Weather Service (NWS), National Oceanic and Atmospheric Administration
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <Kokkos_Core.hpp>

#include "prop_loops.hpp"
#include "prop_params.hpp"
#include "prop_qck3.hpp"
#include "real.hpp"
#include "st4_params.hpp"  // fint, nint, max_r, min_r

namespace ww::prop {

/// Reals of work storage w3xyp3 needs, for the Fortran's automatic arrays
/// (w3pro3md.F90:846-858, malloc'ed per call) plus W3QCK3's FLA, in this order:
///   rdi1, rdi2, rdi3, rdi4          NSEA each            RDI1..RDI4(NSEA)
///   vlcflx, vlcfly, cxtot           (NX+1)*NY each       :856-857
///   cytot                           NX*NY                :857
///   aq                              NY*(NX+3)            AQ(1-NY:NY*(NX+2))
///   fla                             NY*(NX+1)            W3QCK3's FLA (qck3_work_reals)
KOKKOS_INLINE_FUNCTION constexpr int xyp3_work_reals(int nx, int ny, int nsea) {
  return 4 * nsea + 3 * (nx + 1) * ny + nx * ny + ny * (nx + 3) + qck3_work_reals(nx, ny);
}

/// Ints of work storage, in this order:
///   iixy1, iixy2, iixy3, iixy4      NSEA each            IIXY1..IIXY4(NSEA)
///   mapstx                          NY*(NX+4)            MAPSTX(1-2*NY:NY*(NX+2))
KOKKOS_INLINE_FUNCTION constexpr int xyp3_work_ints(int nx, int ny, int nsea) {
  return 4 * nsea + ny * (nx + 4);
}

namespace xyp3_detail {

/// gfortran's inline MINVAL(CX(1:NSEA)) (:896; GIMPLE bb 9-40, object
/// 0x5390-0x5640): HUGE for an empty section; the scan for the first element
/// that is not NaN (x <= +Inf) starts the reduction there, NaN when there is
/// none; then in index order, minss %limit,%x: x < limit ? x : limit, so a NaN
/// x keeps the limit. Not vectorised, not reassociated.
KOKKOS_INLINE_FUNCTION Real minval_in_order(const Real* a, int n) {
  if (n <= 0) return Kokkos::finite_max_v<Real>;
  int i = 0;
  while (i < n && !(ro_load(a + i) <= Kokkos::infinity_v<Real>)) ++i;
  if (i == n) return Kokkos::quiet_NaN_v<Real>;
  Real limit = ro_load(a + i);
  for (++i; i < n; ++i) {
    const Real v = ro_load(a + i);
    limit = (v < limit) ? v : limit;
  }
  return limit;
}

/// MAXVAL likewise (:897): -HUGE, the scan with x >= -Inf, maxss: x > limit ? x : limit.
KOKKOS_INLINE_FUNCTION Real maxval_in_order(const Real* a, int n) {
  if (n <= 0) return -Kokkos::finite_max_v<Real>;
  int i = 0;
  while (i < n && !(ro_load(a + i) >= -Kokkos::infinity_v<Real>)) ++i;
  if (i == n) return Kokkos::quiet_NaN_v<Real>;
  Real limit = ro_load(a + i);
  for (++i; i < n; ++i) {
    const Real v = ro_load(a + i);
    limit = (v > limit) ? v : limit;
  }
  return limit;
}

/// SIGN(NY, IIXY) on INTEGERs (:1202, :1238), as the object emits it branch
/// free: m = (a ^ b) >> 31, (a + m) ^ m. |a| with the sign of b; b = 0 counts
/// as positive.
KOKKOS_INLINE_FUNCTION int isign(int a, int b) { return ((a ^ b) < 0) ? -a : a; }

/// X(IY,IX) of a (NY,NX) grid array with lower bounds (1,1).
KOKKOS_INLINE_FUNCTION Real grid2(const Real* x, int ny, int iy, int ix) {
  return ro_load(x + ((ix - 1) * ny + iy - 1));
}

/// One corner of the averaging stencil (:1004-1021 for the sum, :1035-1052 for
/// the difference, the same statements): the index offsets and the ratio and
/// magnitude of the averaging vector.
KOKKOS_INLINE_FUNCTION void corner(Real dxcgc, Real dycgc, int ny, int& iixa, int& iixb,
                                   Real& rda, Real& rdb) {
  constexpr Real r0 = static_cast<Real>(0.);
  constexpr Real r1 = static_cast<Real>(1.);
  constexpr Real r1em5 = static_cast<Real>(1.E-5);
  static_assert(r1em5 == 9.99999974737875163555145263671875e-6f, "1.E-5 as REAL, 0x3727c5ac");
  // :1004-1007, comiss: a NaN component compares false and keeps the + sign.
  const int ixc = (dxcgc < r0) ? -ny : ny;
  const int iyc = (dycgc < r0) ? -1 : 1;
  iixa = ixc + iyc;  // :1009
  // :1010-1021. ABS is an andps mask (fabsf); the quotient is formed, then its
  // absolute value. The else branch divides only above 1.E-5; the if branch
  // divides unconditionally.
  if (Kokkos::fabs(dxcgc) > Kokkos::fabs(dycgc)) {
    iixb = ixc;
    rda = Kokkos::fabs(dycgc / dxcgc);
    rdb = Kokkos::fabs(dxcgc);
  } else {
    iixb = iyc;
    rda = (Kokkos::fabs(dycgc) > r1em5) ? Kokkos::fabs(dxcgc / dycgc) : r1;
    rdb = Kokkos::fabs(dycgc);
  }
}

/// CXMIN, CXMAX, CYMIN, CYMAX (:896-899), broadcast from the thread that scans.
struct CRange {
  Real cxmin, cxmax, cymin, cymax;
};

}  // namespace xyp3_detail

/// W3XYP3(ISP, DTG, MAPSTA, MAPFS, VQ, VGX, VGY) for one spectral bin. MAPFS
/// is never read (:641-1477, none in the GIMPLE) and VGX, VGY only under
/// W3_MGP (:887-888); all three are left out.
///
/// Fortran arrays arrive 0-based; the explicit lower bounds become offsets:
///   mapsta -> MAPSTA(NY*NX):           MAPSTA(i) = mapsta[i - 1]
///   vq     -> VQ(1-NY : NY*(NX+2)):    VQ(i)     = vq[i + ny - 1], the caller's
///             FIELD (w3wavemd.F90:763), ghost columns included: NY*(NX+3) entries
///   wr, wi -> xyp3_work_reals / xyp3_work_ints entries, caller-owned; the four
///             Courant and speed arrays are zeroed here where the Fortran zeroes
///             them (:944-947), nothing else is initialised beyond what the
///             Fortran writes before it reads.
/// p, g, s: prop_params.hpp. The caller refuses p.iclose == kIcloseTrpl
/// (:868-874, EXTCDE), checks s.nbi > 0 only when s.flbpi, and computes the
/// three DSEC21 values of Step.
///
/// The averaging scatters into coinciding targets (:1154-1276) and the
/// boundary update takes the last write of a point listed twice (:1406-1414):
/// their store order is binding. One worker owns all writes to a given row
/// during averaging, visiting sources in Fortran order. The boundary list
/// stays on one thread. Every other loop writes one element per
/// iteration, of an array no other iteration of that loop reads: the per-ISEA
/// loops through MAPSF(:,3), injective because MAPFS(MAPSF(ISEA,3)) = ISEA; the
/// per-cell copies; the global fold per IY (its indices are IY modulo NY); and
/// the W3QCK3 sweeps (prop_qck3.hpp). Those are the loops W3_OMPH runs as
/// PARALLEL DO (:978, :1077, :1106, :1126, :1298, :1365, :1427), plus the copies
/// and the fold. w3xyp3_loops with TeamLoops splits them over a team, a barrier
/// between loops (PATCH.md section 16); w3xyp3 runs the whole body on the calling
/// thread, as translated. Never split the averaging by source ISEA.
template <class L>
KOKKOS_INLINE_FUNCTION void w3xyp3_loops(const L& lp, const Params& p, const Grid& g,
                                         const Step& s, int isp, Real dtg, const int* mapsta,
                                         Real* vq, Real* wr, int* wi, int stripes = 1) {
  using ww::st4::fint;
  using ww::st4::max_r;
  using ww::st4::min_r;
  using ww::st4::nint;
  using xyp3_detail::corner;
  using xyp3_detail::grid2;
  using xyp3_detail::isign;
  constexpr Real r0 = static_cast<Real>(0.);
  constexpr Real r05 = static_cast<Real>(0.5);
  constexpr Real r1 = static_cast<Real>(1.);
  constexpr Real r3 = static_cast<Real>(3.);
  constexpr Real r6 = static_cast<Real>(6.);
  constexpr Real r1em3 = static_cast<Real>(0.001);
  static_assert(r1em3 == 1.000000047497451305389404296875e-3f, "0.001 as REAL, 0x3a83126f");

  const int nx = p.nx;
  const int ny = p.ny;
  const int nsea = p.nsea;
  const int nxy = nx * ny;
  const int nxy1 = (nx + 1) * ny;  // VLCFLX, VLCFLY, CXTOT (:856-857)
  const int nq = ny * (nx + 3);    // VQ, AQ with the three ghost columns
  const int qoff = ny - 1;         // VQ(i), AQ(i) -> [i + qoff]
  const int moff = 2 * ny - 1;     // MAPSTX(i) -> [i + moff]
  const int cgld = p.nk + 2;       // CG(IK,ISEA) -> cg[ISEA*cgld + IK]

  // Work buffer offsets, matching xyp3_work_reals / xyp3_work_ints (the cxtot and cytot
  // slots are left unused because section 2.a keeps cxt/cyt in registers). Computing sub-pointers
  // locally from wr/wi avoids holding 15 64-bit pointers live across the whole kernel.
  const int off_vlcflx = 4 * nsea;
  const int off_vlcfly = off_vlcflx + nxy1;
  const int off_aq = off_vlcflx + 3 * nxy1 + nxy;
  const int off_fla = off_aq + nq;
  const int off_mapstx = 4 * nsea;

  // 1.a Set constants (:878-931).
  const bool global = p.iclose != kIcloseNone;  // :878
  const int ith = 1 + (isp - 1) % p.nth;        // :879
  const int ik = 1 + (isp - 1) / p.nth;         // :880
  const Real cg0 = kCg0Fac / ro_load(g.sig + 1);   // :882, 0.575*GRAV folded
  const Real cga = kCg0Fac / ro_load(g.sig + ik);  // :883
  const Real ecosi = ro_load(g.ecos + (ith - 1));
  const Real esini = ro_load(g.esin + (ith - 1));
  const Real cgx = ecosi * cga;  // :884, emitted ECOS(ITH)*CGA; the same bits as CGA*ECOS
  const Real cgy = esini * cga;  // :885
  // :890 CGC = SQRT(CGX**2+CGY**2) is dead without MGP/MGG and the object has
  // no sqrtss: not translated.

  // :895-918. The compiler kept only ABS(CGX), ABS(CGY) after the IFs, since
  // CGX and CGY are read nowhere else than inside ABS at :921.
  Real acgx;
  Real acgy;
  Real cxc;
  Real cyc;
  if (p.flcur != 0) {
    // The four in-order scans on one thread, broadcast to the team.
    xyp3_detail::CRange cr{};
    lp.one_value(
        [&](xyp3_detail::CRange& v) {
          v.cxmin = xyp3_detail::minval_in_order(s.cx + 1, nsea);  // :896
          v.cxmax = xyp3_detail::maxval_in_order(s.cx + 1, nsea);  // :897
          v.cymin = xyp3_detail::minval_in_order(s.cy + 1, nsea);  // :898
          v.cymax = xyp3_detail::maxval_in_order(s.cy + 1, nsea);  // :899
        },
        cr);
    const Real cxmin = cr.cxmin;
    const Real cxmax = cr.cxmax;
    const Real cymin = cr.cymin;
    const Real cymax = cr.cymax;
    // :900-909 as emitted: addss, andps, then maxss %b,%a: a > b ? a : b, so a
    // tie or a NaN picks the CXMAX branch, as the Fortran's IF does.
    const Real ax = Kokkos::fabs(cgx + cxmin);
    const Real bx = Kokkos::fabs(cgx + cxmax);
    acgx = max_r(ax, bx);
    const Real ay = Kokkos::fabs(cgy + cymin);
    const Real by = Kokkos::fabs(cgy + cymax);
    acgy = max_r(ay, by);
    // :910-911, maxss %|cxmax|,%|cxmin|: |cxmin| > |cxmax| ? |cxmin| : |cxmax|.
    cxc = max_r(Kokkos::fabs(cxmin), Kokkos::fabs(cxmax));
    cyc = max_r(Kokkos::fabs(cymin), Kokkos::fabs(cymax));
  } else {
    acgx = Kokkos::fabs(cgx);
    acgy = Kokkos::fabs(cgy);
    cxc = r0;  // :917
    cyc = r0;  // :918
  }
  // :921, MAX(ABS(CGX), ABS(CGY), CXC, CYC, 0.001*CG0) emitted as a tree, not
  // the left-to-right chain (object 0x2b78-0x2bbb): maxss %|cgy|,%|cgx|;
  // maxss %cyc,%cxc; maxss %t2,%e; maxss %t3,%t1. Each is B > A ? B : A.
  const Real t1 = max_r(acgx, acgy);
  const Real t2 = max_r(cxc, cyc);
  const Real e = cg0 * r1em3;
  const Real t3 = max_r(e, t2);
  const Real cgn = max_r(t1, t3);
  // :923, DTCFL*CG0 first, then / CGN, then DTG / that; INT is cvttss2si. CG0,
  // the group speed at the first frequency, is the CFL reference for every IK.
  const int ntloc = 1 + fint(dtg / ((p.dtcfl * cg0) / cgn));
  const Real rntloc = static_cast<Real>(ntloc);  // one REAL(NTLOC), shared by :924, :967, :1397
  const Real dtloc = dtg / rntloc;                // :924
  Real dtrad = dtloc;                             // :925
  if (p.flagll != 0) dtrad = dtloc / kDeraRadius;  // :926, DERA*RADIUS folded
  // :928-931. DTTST is INTEGER: the REAL seconds truncated, converted back for
  // the division; NINT is lroundf; MOD(.,2) == 0 is the parity test.
  const int dttst = fint(s.dsec_day);
  bool yfirst = (nint(static_cast<Real>(dttst) / dtg) % 2) == 0;

  // 1.b Initialize arrays (:944-957) and 1.c Pre-calculate interpolation info (:961-1059).
  // CXTOT and CYTOT are dead outside section 2.a (kept in registers below), so their zero-fills
  // are skipped. VLCFLX, VLCFLY, MAPSTX interior, MAPSTX ghosts, and RDI1..4/IIXY1..4 write
  // pairwise disjoint slices and share one team barrier at the end.
  Real fth = (p.wdth * p.dth) * dtloc;                             // :961
  Real fcg = ((p.wdcg * r05) * (p.xfr - (r1 / p.xfr))) * dtloc;  // :962, the paren is a node
  if (p.flagll != 0) {
    fth = (fth / kRadius) / kDera;  // :964, two divisions in this order
    fcg = (fcg / kRadius) / kDera;  // :965
  }
  // :967, "required to match original (is this correct?)": FCG is divided by
  // NTLOC a second time, DTLOC already carrying 1/NTLOC. Kept.
  fcg = fcg / rntloc;
  const Real fthx = -(esini * fth);  // :968, the product then the negation
  const Real fthy = ecosi * fth;     // :969
  const Real fcgx = ecosi * fcg;     // :970
  const Real fcgy = esini * fcg;     // :971

  {
    Real* const vlcflx = wr + off_vlcflx;
    Real* const vlcfly = wr + off_vlcfly;
    int* const mapstx = wi + off_mapstx;
    lp.par_nobarrier(0, nxy, [&](int i) {
      vlcflx[i] = r0;                            // :944
      vlcfly[i] = r0;                            // :945
      mapstx[i + 1 + moff] = ro_load(mapsta + i);  // :949
    });
    // Extension column NX*NY+1..(NX+1)*NY of VLCFLX and VLCFLY.
    lp.par_nobarrier(0, ny, [&](int j) {
      vlcflx[nxy + j] = r0;
      vlcfly[nxy + j] = r0;
    });
    // The ghost columns, MAPSTX(1-2*NY:0) and (NX*NY+1:NX*NY+2*NY), outside :949's range.
    if (global) {
      // :952-953, two ghost columns each side copied from the far side.
      lp.par_nobarrier(0, 2 * ny, [&](int j) {
        mapstx[(1 - 2 * ny + j) + moff] = ro_load(mapsta + ((nx - 2) * ny + j));
        mapstx[(nxy + 1 + j) + moff] = ro_load(mapsta + j);
      });
    } else {
      // :955-956.
      lp.par_nobarrier(0, 2 * ny, [&](int j) {
        mapstx[(1 - 2 * ny + j) + moff] = 0;
        mapstx[(nxy + 1 + j) + moff] = 0;
      });
    }
  }

  // :983-1059, the averaging stencil per sea point (disjoint from VLCFLX/Y and MAPSTX).
  lp.par_nobarrier(1, nsea + 1, [&](int isea) {
    const int ix = ro_load(g.mapsf + (isea - 1));
    const int iy = ro_load(g.mapsf + (nsea + isea - 1));
    const Real clat = ro_load(g.clats + isea);
    const Real dpdx = grid2(g.dpdx, ny, iy, ix);
    const Real dpdy = grid2(g.dpdy, ny, iy, ix);
    const Real dqdx = grid2(g.dqdx, ny, iy, ix);
    const Real dqdy = grid2(g.dqdy, ny, iy, ix);
    // :990-997, two products then one add, each line.
    Real tmpx = fthx / clat;
    Real tmpy = fthy;
    const Real dxcgn = dpdx * tmpx + dpdy * tmpy;
    const Real dycgn = dqdx * tmpx + dqdy * tmpy;
    tmpx = fcgx / clat;
    tmpy = fcgy;
    const Real dxcgs = dpdx * tmpx + dpdy * tmpy;
    const Real dycgs = dqdx * tmpx + dqdy * tmpy;
    // :1001-1021, the "sum" corner.
    corner(dxcgn + dxcgs, dycgn + dycgs, ny, wi[isea - 1], wi[nsea + isea - 1], wr[isea - 1],
           wr[nsea + isea - 1]);
    // :1031-1052, the "difference" corner.
    corner(dxcgn - dxcgs, dycgn - dycgs, ny, wi[2 * nsea + isea - 1], wi[3 * nsea + isea - 1],
           wr[2 * nsea + isea - 1], wr[3 * nsea + isea - 1]);
  });
  lp.barrier();

  // 2.a Velocities (:1080-1137). MAPSF(:,3) is injective over ISEA = 1..NSEA and CXTOT/CYTOT
  // are dead after :1136, so the three per-sea-point loops fuse into one with cxt/cyt in
  // registers and identical IEEE-754 operation order.
  {
    Real* const vlcflx = wr + off_vlcflx;
    Real* const vlcfly = wr + off_vlcfly;
    lp.par(1, nsea + 1, [&](int isea) {
      const int ix = ro_load(g.mapsf + (isea - 1));
      const int iy = ro_load(g.mapsf + (nsea + isea - 1));
      const int ixy = ro_load(g.mapsf + (2 * nsea + isea - 1));
      const Real cgi = ro_load(s.cg + (isea * cgld + ik));
      const Real clat = ro_load(g.clats + isea);
      vq[ixy + qoff] = (vq[ixy + qoff] / cgi) * clat;  // :1082, divide then multiply
      Real cxt = (ecosi * cgi) / clat;                 // :1083
      Real cyt = esini * cgi;                          // :1084
      if (p.flcur != 0) {
        cxt = cxt + (ro_load(s.cx + isea) / clat);  // :1111
        cyt = cyt + ro_load(s.cy + isea);           // :1112
      }
      const Real cp = cxt * grid2(g.dpdx, ny, iy, ix) + cyt * grid2(g.dpdy, ny, iy, ix);  // :1133
      const Real cq = cxt * grid2(g.dqdx, ny, iy, ix) + cyt * grid2(g.dqdy, ny, iy, ix);  // :1134
      vlcflx[ixy - 1] = dtrad * cp;  // :1135, emitted DTRAD*CP
      vlcfly[ixy - 1] = dtrad * cq;  // :1136
    });
  }
  // The extension column NX*NY+1..(NX+1)*NY of VLCFLX stays 0 until W3QCK3
  // with CLOSE copies column 1 into it (w3uqckmd.F90:1105); it then persists
  // across sub-steps, as here. VLCFLY's is never written.

  // 3. Loop over sub-steps (:1145-1418).
  for (int itloc = 1; itloc <= ntloc; ++itloc) {
    // 3.a Average. :1149-1150, over the full bounds, ghost columns included
    // (a memcpy and a memset in the object).
    // The two Fortran loops touch the same index in separate arrays: copy then clear each element
    // on its owning team thread. This keeps that element's read-before-write order and needs one
    // team barrier instead of two.
    {
      Real* const aq = wr + off_aq;
      lp.par(0, nq, [&](int i) {
        aq[i] = vq[i];
        vq[i] = r0;
      });
    }

    // Each destination has exactly one owner. Scan the original source
    // sequence in order, including the one-cell halo on either side. This
    // preserves repeated additions, coastal redirects and overwrites.
    lp.par(0, stripes, [&](int stripe) {
      const int width = (ny + stripes - 1) / stripes;
      const int first = stripe * width + 1;
      const int last = first + width;
      const auto owns = [&](int slot) {
        if (stripes == 1) return true;
        const int row = slot % ny + 1;
        return row >= first && row < last;
      };
      const auto bound = [&](int lo, int hi, int threshold, bool reverse) {
        if (stripes == 1) return lo;
        while (lo < hi) {
          const int mid = lo + (hi - lo) / 2;
          const int sea = ro_load(g.mapcxy + mid - 1);
          const int slot = ro_load(g.mapsf + nsea + sea - 1);
          if (reverse ? slot >= threshold : slot < threshold) lo = mid + 1;
          else hi = mid;
        }
        return lo;
      };
      const int lower = first - 1;
      const int upper = last + 1;
      const Real* const rdi1 = wr;
      const Real* const rdi2 = wr + nsea;
      const Real* const rdi3 = wr + 2 * nsea;
      const Real* const rdi4 = wr + 3 * nsea;
      const Real* const aq = wr + off_aq;
      const int* const iixy1 = wi;
      const int* const iixy2 = wi + nsea;
      const int* const iixy3 = wi + 2 * nsea;
      const int* const iixy4 = wi + 3 * nsea;
      const int* const mapstx = wi + off_mapstx;
      // 3.a.1 Central points (:1154-1183): all eight neighbours sea, as W3MAP3
      // listed them, so the stencil scatters without a map test, into the ghost
      // columns too for a point on column 1 or NX (W3MAP3 wraps IX0/IX2 whether
      // or not the grid is global, :410-411). Store order: centre, +1, +2, +3,
      // +4, -1, -2, -3, -4; targets can coincide, so each += reads the previous
      // store.
      const int central_end = stripes == 1 ? g.ncent + 1 : bound(1, g.ncent + 1, upper, false);
      for (int ip = bound(1, g.ncent + 1, lower, false); ip < central_end; ++ip) {
        const int isea = ro_load(g.mapcxy + (ip - 1));
        const int ixy = ro_load(g.mapsf + (2 * nsea + isea - 1));
        if (ro_load(g.maptrn + (ixy - 1)) != 0) {
          if (owns(ixy + qoff)) vq[ixy + qoff] = aq[ixy + qoff];  // :1157-1158, averaging off next to an obstruction
        } else {
          const Real cgi = ro_load(s.cg + (isea * cgld + ik));
          const Real rd1 = rdi1[isea - 1];                   // :1160
          const Real rd2 = min_r(rdi2[isea - 1] * cgi, r1);  // :1161, minss %1.0,%x: x < 1 ? x : 1, NaN -> 1
          const Real rd3 = rdi3[isea - 1];                   // :1162
          const Real rd4 = min_r(cgi * rdi4[isea - 1], r1);  // :1163, emitted CG*RDI4
          const Real a = aq[ixy + qoff];
          const int i1 = iixy1[isea - 1];
          const int i2 = iixy2[isea - 1];
          const int i3 = iixy3[isea - 1];
          const int i4 = iixy4[isea - 1];
          // :1164-1165, (3.-RD2-RD4) is a paren node, then *AQ, then /3.
          if (owns(ixy + qoff)) vq[ixy + qoff] = vq[ixy + qoff] + (((r3 - rd2) - rd4) * a) / r3;
          // :1167-1173. AQ*RD2*RD1/6. is ((AQ*RD2)*RD1)/6, emitted with the
          // products commuted (same bits); computed once, reused for the - side
          // as the object does (CSE of identical expressions).
          const Real c1 = ((rd2 * a) * rd1) / r6;
          const Real c2 = (((r1 - rd1) * a) * rd2) / r6;
          const Real c3 = ((rd4 * a) * rd3) / r6;
          const Real c4 = (((r1 - rd3) * a) * rd4) / r6;
          if (owns(ixy + i1 + qoff)) vq[ixy + i1 + qoff] = vq[ixy + i1 + qoff] + c1;  // :1166
          if (owns(ixy + i2 + qoff)) vq[ixy + i2 + qoff] = vq[ixy + i2 + qoff] + c2;  // :1168
          if (owns(ixy + i3 + qoff)) vq[ixy + i3 + qoff] = vq[ixy + i3 + qoff] + c3;  // :1170
          if (owns(ixy + i4 + qoff)) vq[ixy + i4 + qoff] = vq[ixy + i4 + qoff] + c4;  // :1172
          if (owns(ixy - i1 + qoff)) vq[ixy - i1 + qoff] = vq[ixy - i1 + qoff] + c1;  // :1174
          if (owns(ixy - i2 + qoff)) vq[ixy - i2 + qoff] = vq[ixy - i2 + qoff] + c2;  // :1176
          if (owns(ixy - i3 + qoff)) vq[ixy - i3 + qoff] = vq[ixy - i3 + qoff] + c3;  // :1178
          if (owns(ixy - i4 + qoff)) vq[ixy - i4 + qoff] = vq[ixy - i4 + qoff] + c4;  // :1180
        }
      }

      // 3.a.2 Near-coast points (:1187-1276): a contribution whose target cell
      // is not sea in MAPSTX (ghost columns: the far side when global, 0 else)
      // goes back to the centre. Store order: centre, +1, -1, +2, -2, +3, -3,
      // +4, -4, different from the central loop's; both binding.
      const int coast_end = stripes == 1 ? nsea + 1 : bound(g.ncent + 1, nsea + 1, lower, true);
      for (int ip = bound(g.ncent + 1, nsea + 1, upper, true); ip < coast_end; ++ip) {
        const int isea = ro_load(g.mapcxy + (ip - 1));
        const int ixy = ro_load(g.mapsf + (2 * nsea + isea - 1));
        if (ro_load(mapsta + (ixy - 1)) <= 0) continue;  // :1191, the dummy MAPSTA, not MAPSTX
        if (ro_load(g.maptrn + (ixy - 1)) != 0) {
          if (owns(ixy + qoff)) vq[ixy + qoff] = aq[ixy + qoff];  // :1192-1193
        } else {
          const Real cgi = ro_load(s.cg + (isea * cgld + ik));
          const Real rd1 = rdi1[isea - 1];                   // :1195
          const Real rd3 = rdi3[isea - 1];                   // :1196
          const Real rd2 = min_r(rdi2[isea - 1] * cgi, r1);  // :1197
          const Real rd4 = min_r(cgi * rdi4[isea - 1], r1);  // :1198
          const Real a = aq[ixy + qoff];
          const int i1 = iixy1[isea - 1];
          const int i2 = iixy2[isea - 1];
          const int i3 = iixy3[isea - 1];
          const int i4 = iixy4[isea - 1];
          if (owns(ixy + qoff)) vq[ixy + qoff] = vq[ixy + qoff] + (((r3 - rd2) - rd4) * a) / r3;  // :1199-1200
          // :1208 etc. The object emits c2 here as RD2*((1.-RD1)*AQ), the central
          // loop's product set commuted: the same bits.
          const Real c1 = ((rd2 * a) * rd1) / r6;
          const Real c2 = (((r1 - rd1) * a) * rd2) / r6;
          const Real c3 = ((rd4 * a) * rd3) / r6;
          const Real c4 = (((r1 - rd3) * a) * rd4) / r6;
          // :1202-1203, SIGN(NY, IIXY1) as integer sign transfer.
          int ixc = isign(ny, i1);
          int iyc = i1 - ixc;
          {  // :1204-1212, the diagonal needs the target sea and one of its two axial cells sea
            const bool ok = mapstx[ixy + i1 + moff] >= 1 &&
                            !(mapstx[ixy + ixc + moff] <= 0 && mapstx[ixy + iyc + moff] <= 0);
            const int t = ok ? ixy + i1 : ixy;
            if (owns(t + qoff)) vq[t + qoff] = vq[t + qoff] + c1;
          }
          {  // :1213-1221
            const bool ok = mapstx[ixy - i1 + moff] >= 1 &&
                            !(mapstx[ixy - ixc + moff] <= 0 && mapstx[ixy - iyc + moff] <= 0);
            const int t = ok ? ixy - i1 : ixy;
            if (owns(t + qoff)) vq[t + qoff] = vq[t + qoff] + c1;
          }
          {  // :1223-1229, the axial neighbour needs only itself sea
            const int t = (mapstx[ixy + i2 + moff] >= 1) ? ixy + i2 : ixy;
            if (owns(t + qoff)) vq[t + qoff] = vq[t + qoff] + c2;
          }
          {  // :1230-1236
            const int t = (mapstx[ixy - i2 + moff] >= 1) ? ixy - i2 : ixy;
            if (owns(t + qoff)) vq[t + qoff] = vq[t + qoff] + c2;
          }
          // :1238-1239.
          ixc = isign(ny, i3);
          iyc = i3 - ixc;
          {  // :1240-1248
            const bool ok = mapstx[ixy + i3 + moff] >= 1 &&
                            !(mapstx[ixy + ixc + moff] <= 0 && mapstx[ixy + iyc + moff] <= 0);
            const int t = ok ? ixy + i3 : ixy;
            if (owns(t + qoff)) vq[t + qoff] = vq[t + qoff] + c3;
          }
          {  // :1249-1257
            const bool ok = mapstx[ixy - i3 + moff] >= 1 &&
                            !(mapstx[ixy - ixc + moff] <= 0 && mapstx[ixy - iyc + moff] <= 0);
            const int t = ok ? ixy - i3 : ixy;
            if (owns(t + qoff)) vq[t + qoff] = vq[t + qoff] + c3;
          }
          {  // :1259-1265
            const int t = (mapstx[ixy + i4 + moff] >= 1) ? ixy + i4 : ixy;
            if (owns(t + qoff)) vq[t + qoff] = vq[t + qoff] + c4;
          }
          {  // :1266-1272
            const int t = (mapstx[ixy - i4 + moff] >= 1) ? ixy - i4 : ixy;
            if (owns(t + qoff)) vq[t + qoff] = vq[t + qoff] + c4;
          }
        }
      }
    });

    // 3.a.3 Restore boundary data (:1280-1282): active boundary points keep
    // AQ through the averaging, still go through the sweeps.
    {
      const Real* const aq = wr + off_aq;
      lp.par(1, nxy + 1, [&](int ixy) {
        if (ro_load(mapsta + (ixy - 1)) == 2) vq[ixy + qoff] = aq[ixy + qoff];
      });
    }

    // 3.a.4 Global closure of the averaging (:1286-1291), IY in order: the
    // first right ghost column into column 1, the left one into column NX;
    // the second right ghost column is not folded and none is cleared. Every
    // index of one IY is IY modulo NY: two IY never touch the same element.
    if (global) {
      lp.par(1, ny + 1, [&](int iy) {
        vq[iy + qoff] = vq[iy + qoff] + vq[nxy + iy + qoff];
        vq[(nx - 1) * ny + iy + qoff] = vq[(nx - 1) * ny + iy + qoff] + vq[iy - ny + qoff];
      });
    }

    // 3.b Propagate. :1301-1306, VQ to straightened space.
    lp.par(1, nsea + 1, [&](int isea) {
      const int ix = ro_load(g.mapsf + (isea - 1));
      const int iy = ro_load(g.mapsf + (nsea + isea - 1));
      const int ixy = ro_load(g.mapsf + (2 * nsea + isea - 1));
      vq[ixy + qoff] = vq[ixy + qoff] * grid2(g.gsqrt, ny, iy, ix);
    });
    // :1312-1360, the two W3QCK3 sweeps of w3pro3md.F90:1315-1322 and
    // :1339-1346, VQ with its ghost columns shared between them. NDSE, NDST are
    // not read by W3QCK3 in this build and have no C++ counterpart.
    // Single call site inside a 2-pass loop keeps one inlined copy of w3qck3_loops
    // (instead of four) for lower register pressure and I-cache footprint.
    {
      Real* const vlcflx = wr + off_vlcflx;
      Real* const vlcfly = wr + off_vlcfly;
      Real* const fla = wr + off_fla;
#if defined(__CUDA_ARCH__)
#pragma unroll 1
#endif
      for (int pass = 0; pass < 2; ++pass) {
        const bool do_y = (pass == 0) ? yfirst : !yfirst;
        if (do_y ? (p.flcy != 0) : (p.flcx != 0)) {
          w3qck3_loops(lp, nx, ny, nx, ny, do_y ? vlcfly : vlcflx, do_y ? g.atrny : g.atrnx, vq,
                       do_y ? false : global, do_y ? 1 : ny, g.mapaxy, g.nact,
                       do_y ? g.mapy2 : g.mapx2, do_y ? g.nmy0 : g.nmx0, do_y ? g.nmy1 : g.nmx1,
                       do_y ? g.nmy2 : g.nmx2, fla);
        }
      }
    }
    // :1368-1373, back to normal space.
    lp.par(1, nsea + 1, [&](int isea) {
      const int ix = ro_load(g.mapsf + (isea - 1));
      const int iy = ro_load(g.mapsf + (nsea + isea - 1));
      const int ixy = ro_load(g.mapsf + (2 * nsea + isea - 1));
      vq[ixy + qoff] = vq[ixy + qoff] / grid2(g.gsqrt, ny, iy, ix);
    });

    // 3.c Update boundaries (:1395-1415), the live #else branch of :1410-1413.
    if (s.flbpi != 0) {
      lp.one([&]() {
        // :1396-1397, DTG*REAL(NTLOC-ITLOC) then /REAL(NTLOC) then subtracted.
        Real rd1 = s.dsec_bpi0 - ((dtg * static_cast<Real>(ntloc - itloc)) / rntloc);
        Real rd2 = s.dsec_bpin;  // :1398
        if (rd2 > r1em3) {       // :1399
          // :1400, maxss %0,%q: q > 0 ? q : 0 (NaN -> 0); minss %1,%t: t < 1 ? t : 1.
          const Real q = rd1 / rd2;
          rd2 = min_r(max_r(q, r0), r1);
          rd1 = r1 - rd2;  // :1401
        } else {
          rd1 = r0;  // :1403
          rd2 = r1;  // :1404
        }
        // :1406-1414, in IBI order: a point listed twice takes the last write.
        // The paren wraps the sum; divide by CG, then multiply by CLATS.
        for (int ibi = 1; ibi <= s.nbi; ++ibi) {
          const int ib = ro_load(s.isbpi + (ibi - 1));
          const int ixy = ro_load(g.mapsf + (2 * nsea + ib - 1));
          const Real b0 = ro_load(s.bbpi0 + (ibi * p.nspec + isp - 1));
          const Real bn = ro_load(s.bbpin + (ibi * p.nspec + isp - 1));
          vq[ixy + qoff] =
              (((b0 * rd1) + (bn * rd2)) / ro_load(s.cg + (ib * cgld + ik))) * ro_load(g.clats + ib);
        }
      });
    }
    yfirst = !yfirst;  // :1417
  }

  // 4. Store results (:1430-1438): CG/CLATS first, then *VQ, then
  // maxss %0,%x: x > 0 ? x : 0, so -0.0 and NaN become +0.0. Cells with
  // MAPSTA <= 0 keep what the sweeps left there (W3SCAT reads back MAPSTA /= 0).
  lp.par(1, nsea + 1, [&](int isea) {
    const int ixy = ro_load(g.mapsf + (2 * nsea + isea - 1));
    if (ro_load(mapsta + (ixy - 1)) > 0) {
      const Real x = (ro_load(s.cg + (isea * cgld + ik)) / ro_load(g.clats + isea)) * vq[ixy + qoff];
      vq[ixy + qoff] = max_r(x, r0);
    }
  });
}

/// W3XYP3 as translated: the whole body on the calling thread, in source order.
KOKKOS_INLINE_FUNCTION void w3xyp3(const Params& p, const Grid& g, const Step& s, int isp,
                                   Real dtg, const int* mapsta, Real* vq, Real* wr, int* wi) {
  w3xyp3_loops(SerialLoops{}, p, g, s, isp, dtg, mapsta, vq, wr, wi);
}

}  // namespace ww::prop
