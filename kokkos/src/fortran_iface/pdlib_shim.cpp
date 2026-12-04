// kokkos/src/fortran_iface/pdlib_shim.cpp
// The bind(C) shim of the pdlib wiring unit (unit M6 of the MPI plan): the implicit block
// solver PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK (w3profsmd_pdlib.F90:5463-6406 at the pin) runs the
// translation of kokkos/src/ww_kokkos/pdlib_jgs_block.hpp on the Fortran's own storage, with
// every MPI statement of the solver run by the Fortran callbacks of ww_pdlib_jgs_solve, in
// the Fortran's order. The caller is model/src/w3kokkos_pdlibmd.F90 on the fork branch
// ww3-gpu/m6-pdlib (PATCH.md section 39), behind WW_KOKKOS_PDLIB, opt-in.
//
// The views wrap the Fortran arrays (unmanaged, host): no copy of VA, of U_JAC or of the CSR
// arrays is ever made. Under W3_PDLIB no resident device copy of VA exists (the resident
// preset refuses PDLIB and W3SRCE stays Fortran there), so a device execution space cannot
// run this unit and setup returns UNSUPPORTED: the model keeps the Fortran solver. U_JAC
// aliases the Fortran module array (w3profsmd_pdlib.F90:7607): the Jacobi sweep writes it,
// the Fortran hook PDLIB_exchange2DREAL(U_JAC) exchanges it in place, and jgs_copy_u_jac
// then copies its columns into VA as :6089 does, dry nodes and the columns' old contents
// included - the U_JAC contract of the plan, with no whole-VA copy per step.
//
// SPDX-License-Identifier: MIT
#include "fortran_iface/pdlib_c.hpp"

#include "fortran_iface/timers.hpp"
#include "ww_kokkos/pdlib_boundary.hpp"
#include "ww_kokkos/pdlib_jacobi_spectral.hpp"
#include "ww_kokkos/pdlib_jacobi_vec.hpp"
#include "ww_kokkos/pdlib_jgs_block.hpp"
#include "ww_kokkos/prop_freq_shift.hpp"
#include "ww_kokkos/prop_parall.hpp"

#include <Kokkos_Core.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <mutex>
#include <new>

namespace {

constexpr int kSpectralChunkNodes = 8192;  // nodes per CALCARRAY_JACOBI_SPECTRAL_1 launch
constexpr int kVecIspBatch = 4;            // ISP per calcARRAY_JACOBI_VEC pass (bits equal)

// The solver runs on the host execution space in every build: under W3_PDLIB the spectrum is
// not resident (the resident preset refuses PDLIB, and W3SRCE keeps it host-side), and every
// array this unit touches is Fortran host memory. A CUDA build therefore compiles the same
// code with Kokkos::Serial/Threads as the host space and never a device one.
using E = Kokkos::DefaultHostExecutionSpace;
using M = E::memory_space;
static_assert(Kokkos::SpaceAccessibility<M, Kokkos::HostSpace>::accessible,
              "the pdlib shim wraps Fortran host memory");

template <class T>
using U1 = Kokkos::View<T*, Kokkos::LayoutLeft, M, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
template <class T>
using U2 = Kokkos::View<T**, Kokkos::LayoutLeft, M, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;

int fail(int code, const char* what) {
  std::fprintf(stderr, "ww_kokkos pdlib shim: %s\n", what);
  return code;
}

std::mutex g_mutex;  // one solver call at a time; contexts are per grid, bound once

// ipar slots of ww_pdlib_jgs_setup (20): sizes and settings.
enum {
  kNth = 0, kNk, kNspec, kNk2, kNp, kNpa, kNe, kNseal, kNsealm, kNsea, kNpGlobal, kNx,
  kNnz, kCountMax, kMethod, kTrunkDigits, kMaxIter, kFlags, kImod, kReserved
};
// bits of ipar[kFlags]: LOGICALs of W3GDATMD/W3IDATMD/w3profsmd_pdlib and the fork's
// W3_REF1 / W3_TRNK / W3_ST4 defines.
enum {
  fBgs = 1 << 0, fTermMaxiter = 1 << 1, fTermDiff = 1 << 2, fTermNorm = 1 << 3,
  fLimiter = 1 << 4, fRefr = 1 << 5, fFreq = 1 << 6, fFlcur = 1 << 7, fFlsou = 1 << 8,
  fGeoAdv = 1 << 9, fRef1 = 1 << 10, fTrnk = 1 << 11, fFllev = 1 << 12, fSt4 = 1 << 13
};
// rpar (4): refpars3, dmin, dth, fachfa. dpar (3, REAL(8)): pmin, diff_thr, norm_thr.
enum { kRefpars3 = 0, kDmin, kDth, kFachfa, kCtmax };

inline bool flag(int f, int bit) { return (f & bit) != 0; }

struct Ctx {
  ww::pdlib::JgsParams p;
  int nk2 = 0, nnz = 0, ne = 0, count_max = 0, nsea = 0, np_global = 0, nsealm = 0;
  int flags = 0, method = 2;
  bool flbpi = false;
  int nbi = 0;
  bool bound = false;

  const int *ine = nullptr, *iplg = nullptr, *ipgl_npa = nullptr, *mapsf = nullptr;
  const int *mapfs = nullptr, *ia_p = nullptr, *ja = nullptr, *i_diag = nullptr;
  const int *jx_to_jsea = nullptr, *isp_prev = nullptr, *isp_next = nullptr, *posi = nullptr;
  const int *mapwn = nullptr, *ccon = nullptr, *ie_cell = nullptr, *pos_cell = nullptr;
  const int *isbpi = nullptr;
  const short* iobp = nullptr;
  const signed char *iobpd = nullptr, *iobdp = nullptr, *iobpa = nullptr;
  const float *ien = nullptr, *si = nullptr, *clats = nullptr, *ecos = nullptr;
  const float *esin = nullptr, *sig = nullptr, *dsip = nullptr, *cg = nullptr, *wn = nullptr;
  const float *tria03 = nullptr, *cx = nullptr, *cy = nullptr;
  const float *ec2 = nullptr, *esc = nullptr, *es2 = nullptr, *cthg0s = nullptr;
  const float *dw = nullptr, *dddx = nullptr, *dddy = nullptr;
  const float *dcxdx = nullptr, *dcxdy = nullptr, *dcydx = nullptr, *dcydy = nullptr;
  const float *bbpi0 = nullptr, *bbpin = nullptr;
  float *va = nullptr, *vaold = nullptr, *aspar = nullptr, *b_jac = nullptr;
  float *u_jac = nullptr, *cad_the = nullptr, *cas_sig = nullptr, *cwnb = nullptr;

  // Shim-owned work. Host memory: only host-accessible execution spaces bind.
  Kokkos::View<int*, M> cell_off;
  Kokkos::View<float*, M> swork;  // Prop work of one spectral chunk
  Kokkos::View<float**, Kokkos::LayoutLeft, M> dmm_all, dwni_all;
  ww::pdlib::JgsWork<M> w;
  ww::pdlib::JacobiVecWork<M> jv;
  int chunk = 0, wr = 0;
  float fachfa = 0.f;  // W3GDATMD FACHFA for the spectral hook (not a JgsParams field)
  ww::pdlib::PropParallArrays ppa;

  // Hooks of the current call.
  WwPdlibVoidFn exchange_va_zero = nullptr, exchange_u_jac = nullptr;
  WwPdlibIntFn allreduce_int = nullptr;
  WwPdlibR8Fn allreduce_norm = nullptr;
  WwPdlibReportFn report = nullptr;
  float rd10 = 0.f, rd20 = 0.f;
};

constexpr int kMaxGrids = 8;
Ctx g_ctx[kMaxGrids];

ww::pdlib::PdlibGeometry<M> geometry(const Ctx& c) {
  ww::pdlib::PdlibGeometry<M> g;
  g.npa = c.p.npa;
  g.np = c.p.np;
  g.ne = c.ne;
  g.np_global = c.np_global;
  g.nth = c.p.nth;
  g.nk = c.p.nk;
  g.nsea = c.nsea;
  g.fsbccfl = 0;
  g.ine = U2<const int>(c.ine, 3, c.ne);
  g.ien = U2<const float>(c.ien, 6, c.ne);
  g.si = U1<const float>(c.si, c.p.npa);
  g.ccon = U1<const int>(c.ccon, c.p.npa);
  g.cell_off = c.cell_off;
  g.ie_cell = U1<const int>(c.ie_cell, c.count_max);
  g.pos_cell = U1<const int>(c.pos_cell, c.count_max);
  g.iplg = U1<const int>(c.iplg, c.p.npa);
  g.ipgl_npa = U1<const int>(c.ipgl_npa, c.np_global);
  g.iobp_loc = U1<const std::int16_t>(reinterpret_cast<const std::int16_t*>(c.iobp), c.p.npa);
  g.iobpd_loc =
      U2<const std::int8_t>(reinterpret_cast<const std::int8_t*>(c.iobpd), c.p.nth, c.p.npa);
  g.iobdp_loc = U1<const std::int8_t>(reinterpret_cast<const std::int8_t*>(c.iobdp), c.p.npa);
  g.iobpa_loc = U1<const std::int8_t>(reinterpret_cast<const std::int8_t*>(c.iobpa), c.p.npa);
  g.mapsf = U2<const int>(c.mapsf, c.nsea, 3);
  g.clats = U1<const float>(c.clats, c.nsea + 1);
  g.ecos = U1<const float>(c.ecos, c.p.nth);
  g.esin = U1<const float>(c.esin, c.p.nth);
  g.mapfs = U2<const int>(c.mapfs, 1, std::max(c.np_global, 1));
  g.index_map = U1<const int>(c.iplg, 0);  // read only under MAPSTA_HACK, refused at setup
  return g;
}

ww::pdlib::JgsMesh<M> jgs_mesh(const Ctx& c) {
  ww::pdlib::JgsMesh<M> m;
  m.ia_p = U1<const int>(c.ia_p, c.p.npa + 1);
  m.ja = U1<const int>(c.ja, c.nnz);
  m.i_diag = U1<const int>(c.i_diag, c.p.npa);
  m.jx_to_jsea = U1<const int>(c.jx_to_jsea, c.p.npa);
  m.isp_prev_dir = U1<const int>(c.isp_prev, c.p.nspec);
  m.isp_next_dir = U1<const int>(c.isp_next, c.p.nspec);
  m.sig = U1<const float>(c.sig, c.p.nk + 2);
  m.dsip = U1<const float>(c.dsip, c.p.nk + 2);
  m.cg = U2<const float>(c.cg, c.p.nk + 2, c.nsea + 1);
  m.wn = U2<const float>(c.wn, c.p.nk + 2, c.nsea + 1);
  return m;
}

ww::pdlib::JgsArrays<M> jgs_arrays(const Ctx& c) {
  ww::pdlib::JgsArrays<M> a;
  a.va = U2<float>(c.va, c.p.nspec, c.nsealm + 1);  // VA(NSPEC,0:NSEALM): column 0 kept
  a.vaold = U2<float>(c.vaold, c.p.nspec, c.p.nseal);
  a.aspar_jac = U2<float>(c.aspar, c.p.nspec, c.nnz);
  a.b_jac = U2<float>(c.b_jac, c.p.nspec, c.p.nseal);
  a.u_jac = flag(c.flags, fBgs) ? U2<float>(c.b_jac, c.p.nspec, 0)
                                : U2<float>(c.u_jac, c.p.nspec, c.p.npa);
  a.cad_the = U2<float>(c.cad_the, c.p.nspec, c.p.nseal);
  a.cas_sig = (c.method == 1) ? U2<float>(c.cas_sig, c.p.nspec, c.p.nseal)
                              : U2<float>(c.cad_the, c.p.nspec, 0);
  a.cwnb_sig_m2 = (c.method == 2) ? U2<float>(c.cwnb, c.p.nspec + c.p.nth, c.p.nseal)
                                  : U2<float>(c.cad_the, c.p.nspec, 0);
  return a;
}

/// The Prop callable of calcarray_jacobi_spectral_1 (pdlib_jacobi_spectral.hpp:94-99). ip
/// arrives chunk-local; the W3ADATMD gradient arrays are indexed by the rank's node id, so
/// ip_base restores it; work is prop_parall_work_reals floats per node of the chunk.
struct Prop {
  ww::pdlib::PropParallArrays a;
  int ip_base = 0;
  float* work = nullptr;
  int wr = 0;
  KOKKOS_FUNCTION void freq_shift(int ip, int isea, float* cas, float* dmm, float dtg) const {
    ww::pdlib::prop_freq_shift(a, ip_base + ip, isea, cas, dmm, dtg, work + (ip - 1) * wr);
  }
  KOKKOS_FUNCTION void freq_shift_m2(int ip, int isea, float* cwnb, float* dw,
                                     float dtg) const {
    ww::pdlib::prop_freq_shift_m2(a, ip_base + ip, isea, cwnb, dw, dtg, work + (ip - 1) * wr);
  }
  KOKKOS_FUNCTION void refraction_pr3(int ip, int isea, float dtg, float* cad,
                                      bool do_limiter) const {
    ww::pdlib::prop_refraction_pr3(a, ip_base + ip, isea, dtg, cad, do_limiter,
                                   work + (ip - 1) * wr);
  }
};

/// The host hooks of the driver (pdlib_jgs_block.hpp:767-777): the MPI statements stay
/// Fortran and run in the order of the Fortran solver; the matrix-building hooks run the
/// translations of the same routines on the same arrays.
struct Hooks {
  Ctx& c;
  const E& exec;

  void exchange_va_zero() { c.exchange_va_zero(); }
  void exchange_u_jac() { c.exchange_u_jac(); }
  int allreduce_sum_int(int v) {
    c.allreduce_int(&v);
    return v;
  }
  double allreduce_norm(double v) {
    c.allreduce_norm(&v);
    return v;
  }
  void report_iterations(int nbiter, int is_converged, double prop_conv) {
    c.report(nbiter, is_converged, prop_conv);
  }

  template <bool kRef1>
  void calcarray_jacobi_vec() {
    const auto g = geometry(c);
    ww::pdlib::JacobiVecMesh<M> m;
    m.tria03 = U1<const float>(c.tria03, c.ne);
    m.posi = U2<const int>(c.posi, 3, c.count_max);
    ww::pdlib::JacobiVecIn<M> in;
    in.nspec = c.p.nspec;
    in.fsgeoadvect = flag(c.flags, fGeoAdv) ? 1 : 0;
    in.flcur = flag(c.flags, fFlcur) ? 1 : 0;
    in.dtg = c.p.dtg;
    in.facx = c.p.facx;
    in.facy = c.p.facy;
    in.cg = U2<const float>(c.cg, c.p.nk + 2, c.nsea + 1);
    in.cx = U1<const float>(c.cx, c.nsea + 1);
    in.cy = U1<const float>(c.cy, c.nsea + 1);
    in.va = U2<const float>(c.va, c.p.nspec, c.nsealm + 1);
    const auto aspar = U2<float>(c.aspar, c.p.nspec, c.nnz);
    const auto bjac = U2<float>(c.b_jac, c.p.nspec, c.p.nseal);
    ww::pdlib::calcarray_jacobi_vec<kRef1>(exec, g, m, in, c.jv, aspar, bjac);
  }

  void calcarray_jacobi_spectral_1() {
    ww::pdlib::JacSpecConfig cfg;
    cfg.nspec = c.p.nspec;
    cfg.nk2 = c.nk2;
    cfg.fsfreqshift = c.p.fsfreqshift;
    cfg.fsrefraction = c.p.fsrefraction;
    cfg.flcur = flag(c.flags, fFlcur);
    cfg.fllev = flag(c.flags, fFllev);
    cfg.freq_shift_method = c.method;
    cfg.fachfa = c.fachfa;
    const int nspec = c.p.nspec, nth = c.p.nth, nk = c.p.nk;
    for (int base = 0; base < c.p.np; base += c.chunk) {
      const int n = std::min(c.chunk, c.p.np - base);
      auto g = geometry(c);
      g.np = n;
      g.iplg = U1<const int>(c.iplg + base, n);
      g.si = U1<const float>(c.si + base, n);
      g.iobp_loc = U1<const std::int16_t>(reinterpret_cast<const std::int16_t*>(c.iobp) + base, n);
      g.iobdp_loc =
          U1<const std::int8_t>(reinterpret_cast<const std::int8_t*>(c.iobdp) + base, n);
      g.iobpa_loc =
          U1<const std::int8_t>(reinterpret_cast<const std::int8_t*>(c.iobpa) + base, n);
      ww::pdlib::JacSpecArrays<M> a;
      a.i_diag = U1<const int>(c.i_diag + base, n);
      a.aspar_jac = U2<float>(c.aspar, nspec, c.nnz);  // indexed by CSR entry, not by node
      a.cas_sig = (c.method == 1)
                      ? U2<float>(c.cas_sig + static_cast<std::size_t>(base) * nspec, nspec, n)
                      : U2<float>(c.va, nspec, 0);
      a.cwnb_sig_m2 =
          (c.method == 2) ? U2<float>(c.cwnb + static_cast<std::size_t>(base) * (nspec + nth),
                                      nspec + nth, n)
                          : U2<float>(c.va, nspec, 0);
      a.cad_the = U2<float>(c.cad_the + static_cast<std::size_t>(base) * nspec, nspec, n);
      ww::pdlib::JacSpecWork<M> wk;
      wk.dmm = U2<float>(c.dmm_all.data() + static_cast<std::size_t>(base) * (c.nk2 + 1),
                         c.nk2 + 1, n);
      wk.dwni_m2 =
          U2<float>(c.dwni_all.data() + static_cast<std::size_t>(base) * nk, nk, n);
      Prop prop{c.ppa, base, c.swork.data(), c.wr};
      ww::pdlib::calcarray_jacobi_spectral_1(exec, g, a, wk, cfg, prop, c.p.dtg);
      exec.fence();
    }
  }

  void apply_boundary_condition() {
    const auto g = geometry(c);
    ww::pdlib::PdlibBoundary<M> b;
    b.flbpi = c.flbpi ? 1 : 0;
    b.nbi = c.nbi;
    b.nspec = c.p.nspec;
    b.isbpi = U1<const int>(c.isbpi, c.nbi);
    b.bbpi0 = U2<const float>(c.bbpi0, c.p.nspec, c.nbi + 1);  // (NSPEC,0:NBI)
    b.bbpin = U2<const float>(c.bbpin, c.p.nspec, c.nbi + 1);
    auto va = U2<float>(c.va, c.p.nspec, c.nsealm + 1);
    ww::pdlib::apply_boundary_condition(exec, g, b, c.rd10, c.rd20, va);
  }
};

template <bool kRef1, bool kTrnk>
int drive(Ctx& c, const E& exec) {
  const auto g = geometry(c);
  const auto m = jgs_mesh(c);
  const auto a = jgs_arrays(c);
  Hooks hooks{c, exec};
  ww::pdlib::JgsSpr4None spr4;  // FLSOU with B_JGS_LIMITER is refused at setup
  return ww::pdlib::pdlib_jacobi_gauss_seidel_block<kRef1, kTrnk, false>(exec, c.p, g, m, a,
                                                                        c.w, hooks, spr4);
}

template <class F>
int run(const char* name, const F& f) {
  try {
    if (!Kokkos::is_initialized()) return fail(WW_KOKKOS_ERR_NOT_INITIALISED, "no Kokkos");
    std::lock_guard<std::mutex> lock(g_mutex);
    ww::timers::Region t(name);
    return f();
  } catch (const std::bad_alloc& e) {
    return fail(WW_KOKKOS_ERR_RUNTIME, e.what());
  } catch (const std::exception& e) {
    return fail(WW_KOKKOS_ERR_KERNEL, e.what());
  } catch (...) {
    return fail(WW_KOKKOS_ERR_KERNEL, "unknown exception");
  }
}

Ctx* ctx_for(int igrid) {
  if (igrid < 1 || igrid > kMaxGrids) return nullptr;
  return &g_ctx[igrid - 1];
}

}  // namespace

// The argument table of ww_pdlib_jgs_setup. Every pointer is the address named in the
// "Fortran" column at the pinned WW3; extents come from the ipar packet. REAL is float,
// INTEGER*2 is short, INTEGER*1 is signed char.
//
// | C argument     | Fortran                                  | where                        |
// |----------------|------------------------------------------|------------------------------|
// | ine            | INE(1,1)                                 | PDLIB/yowelementpool.F90:56  |
// | ien            | PDLIB_IEN(1,1)                           | PDLIB/yownodepool.F90:80     |
// | si             | PDLIB_SI(1)                              | yownodepool.F90:80           |
// | ccon           | PDLIB_CCON(1)                            | yownodepool.F90:81           |
// | iplg           | iplg(1)                                  | yownodepool.F90:116          |
// | ipgl_npa       | ipgl_npa(1)                              | PDLIB/yowrankModule.F90:70   |
// | iobp_loc       | IOBP_LOC(1)  INTEGER*2                   | w3gdatmd.F90:1120            |
// | iobpd/iobdp/   | IOBPD_LOC(1,1) IOBDP_LOC(1) IOBPA_LOC(1)  | w3gdatmd.F90:1119-1122       |
// |  iobpa_loc     |  all INTEGER*1                           |                              |
// | mapsf          | MAPSF(1,1)                               | w3gdatmd.F90:1736            |
// | clats          | CLATS(0)                                 | w3gdatmd.F90:1741            |
// | ecos, esin     | ECOS(1), ESIN(1)                         | w3gdatmd.F90:800             |
// | mapfs          | MAPFS(1,1)                               | w3gdatmd.F90:1735            |
// | ia_p, ja       | PDLIB_IA_P(1), PDLIB_JA(1)               | yownodepool.F90:82, :81      |
// | i_diag         | PDLIB_I_DIAG(1)                          | yownodepool.F90:85           |
// | jx_to_jsea     | JX_TO_JSEA(1)                            | w3parall.F90:83              |
// | isp_prev/next  | ListISPprevDir(1), ListISPnextDir(1)     | w3parall.F90:86              |
// | sig, dsip      | SIG(0), DSIP(0)                          | w3gdatmd.F90:2066, :2068     |
// | cg, wn         | CG(0,0), WN(0,0)                         | w3adatmd.F90:1312, :1325     |
// | va             | VA(1,0)                                  | w3wdatmd.F90:491             |
// | vaold          | VAOLD(1,1)                               | w3wdatmd.F90:505             |
// | aspar_jac      | ASPAR_JAC(1,1)                           | w3profsmd_pdlib.F90:7589     |
// | b_jac          | B_JAC(1,1)                               | w3profsmd_pdlib.F90:7595     |
// | u_jac          | U_JAC(1,1), null with block Gauss-Seidel | w3profsmd_pdlib.F90:7607     |
// | cad_the        | CAD_THE(1,1)                             | w3profsmd_pdlib.F90:7597     |
// | cas_sig        | CAS_SIG(1,1), method 1 (null else)       | w3profsmd_pdlib.F90:7600     |
// | cwnb_sig_m2    | CWNB_SIG_M2(1-NTH,1), method 2 (null     | w3profsmd_pdlib.F90:7603     |
// |                |  else)                                   |                              |
// | tria03         | PDLIB_TRIA03(1)                          | yownodepool.F90:80           |
// | posi           | PDLIB_POSI(1,1)                          | yownodepool.F90:85           |
// | ie_cell/       | PDLIB_IE_CELL(1), PDLIB_POS_CELL(1)      | yownodepool.F90:83           |
// |  pos_cell      |                                          |                              |
// | cx, cy         | CX(0), CY(0)                             | w3adatmd.F90:1008            |
// | mapwn          | MAPWN(1)                                 | w3gdatmd.F90:797             |
// | ec2, esc, es2  | EC2(1), ESC(1), ES2(1)                   | w3gdatmd.F90:800-801         |
// | cthg0s         | CTHG0S(0)                                | w3gdatmd.F90:686             |
// | dw             | DW(0)                                    | w3adatmd.F90:1004            |
// | dddx .. dcydy  | DDDX(1,1) DDDY(1,1) DCXDX(1,1) DCXDY(1,1) | w3adatmd.F90:1370-1392       |
// |                | DCYDX(1,1) DCYDY(1,1)                    |                              |
// | isbpi          | ISBPI(1)                                 | w3odatmd.F90:1450            |
// | bbpi0, bbpin   | BBPI0(1,1), BBPIN(1,1)                   | w3odatmd.F90:1486            |
extern "C" int ww_pdlib_jgs_setup(
    int igrid, const int* ipar, int nipar, const float* rpar, int nrpar, const double* dpar,
    int ndpar, const int* ine, const float* ien, const float* si, const int* ccon,
    const int* iplg, const int* ipgl_npa, const short* iobp_loc, const signed char* iobpd_loc,
    const signed char* iobdp_loc, const signed char* iobpa_loc, const int* mapsf,
    const float* clats, const float* ecos, const float* esin, const int* mapfs,
    const int* ia_p, const int* ja, const int* i_diag, const int* jx_to_jsea,
    const int* isp_prev_dir, const int* isp_next_dir, const float* sig, const float* dsip,
    const float* cg, const float* wn, float* va, float* vaold, float* aspar_jac, float* b_jac,
    float* u_jac, float* cad_the, float* cas_sig, float* cwnb_sig_m2, const float* tria03,
    const int* posi, const int* ie_cell, const int* pos_cell, const float* cx, const float* cy,
    const int* mapwn, const float* ec2, const float* esc, const float* es2,
    const float* cthg0s, const float* dw, const float* dddx, const float* dddy,
    const float* dcxdx, const float* dcxdy, const float* dcydx, const float* dcydy,
    const int* isbpi, const float* bbpi0, const float* bbpin, int flbpi, int nbi) {
  Ctx* c = ctx_for(igrid);
  if (c == nullptr || ipar == nullptr || rpar == nullptr || dpar == nullptr)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "bad grid id or packet");
  if (nipar != WW_PDLIB_JGS_NIPAR || nrpar != WW_PDLIB_JGS_NRPAR || ndpar != WW_PDLIB_JGS_NDPAR)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "packet length");
  ww::pdlib::JgsParams p;
  p.nth = ipar[kNth];
  p.nk = ipar[kNk];
  p.nspec = ipar[kNspec];
  p.np = ipar[kNp];
  p.npa = ipar[kNpa];
  p.nseal = ipar[kNseal];
  p.nx = ipar[kNx];
  p.dtg = 0.f;
  p.fsrefraction = flag(ipar[kFlags], fRefr);
  p.fsfreqshift = flag(ipar[kFlags], fFreq);
  p.lsig = flag(ipar[kFlags], fFlcur) || flag(ipar[kFlags], fFllev);
  p.flsou = flag(ipar[kFlags], fFlsou);
  p.freq_shift_method = ipar[kMethod];
  p.refpars3 = rpar[kRefpars3];
  p.trunk_digits = ipar[kTrunkDigits];
  p.block_gauss_seidel = flag(ipar[kFlags], fBgs);
  p.terminate_maxiter = flag(ipar[kFlags], fTermMaxiter);
  p.terminate_difference = flag(ipar[kFlags], fTermDiff);
  p.terminate_norm = flag(ipar[kFlags], fTermNorm);
  p.limiter = flag(ipar[kFlags], fLimiter);
  p.maxiter = ipar[kMaxIter];
  p.pmin = dpar[0];
  p.diff_thr = dpar[1];
  p.norm_thr = dpar[2];
  p.imod = ipar[kImod];
  if (p.nth <= 0 || p.nk <= 0 || p.nspec != p.nk * p.nth || p.np < 0 || p.npa < p.np ||
      ipar[kNsealm] < p.npa || p.nseal < p.npa)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE,
                "sizes: the solver's own VAOLD/VA node indexing does not fit");
  if (p.freq_shift_method != 1 && p.freq_shift_method != 2)
    return fail(WW_KOKKOS_ERR_UNSUPPORTED, "FreqShiftMethod other than 1 or 2");
  if (p.terminate_norm && p.fsfreqshift && p.freq_shift_method != 1)
    return fail(WW_KOKKOS_ERR_UNSUPPORTED,
                "B_JGS_TERMINATE_NORM with FSFREQSHIFT and FreqShiftMethod /= 1 (the "
                "Fortran reads the unallocated CAS_SIG)");
  if (p.flsou && p.limiter)
    return fail(WW_KOKKOS_ERR_UNSUPPORTED,
                "FLSOU with B_JGS_LIMITER (W3SPR4 per node is not wired under PDLIB)");
  if (va == nullptr || aspar_jac == nullptr || b_jac == nullptr || cad_the == nullptr ||
      iplg == nullptr || ia_p == nullptr || ja == nullptr || i_diag == nullptr ||
      (p.block_gauss_seidel == false && u_jac == nullptr) ||
      (p.fsfreqshift && p.freq_shift_method == 1 && cas_sig == nullptr) ||
      (p.fsfreqshift && p.freq_shift_method == 2 && cwnb_sig_m2 == nullptr))
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "a required array is not allocated");
  *c = Ctx{};
  c->p = p;
  c->nk2 = ipar[kNk2];
  c->nnz = ipar[kNnz];
  c->ne = ipar[kNe];
  c->count_max = ipar[kCountMax];
  c->nsea = ipar[kNsea];
  c->nsealm = ipar[kNsealm];
  c->np_global = ipar[kNpGlobal];
  c->flags = ipar[kFlags];
  c->method = ipar[kMethod];
  c->flbpi = flbpi != 0;
  c->nbi = nbi;
  c->ine = ine;
  c->ien = ien;
  c->si = si;
  c->ccon = ccon;
  c->iplg = iplg;
  c->ipgl_npa = ipgl_npa;
  c->iobp = iobp_loc;
  c->iobpd = iobpd_loc;
  c->iobdp = iobdp_loc;
  c->iobpa = iobpa_loc;
  c->mapsf = mapsf;
  c->clats = clats;
  c->ecos = ecos;
  c->esin = esin;
  c->mapfs = mapfs;
  c->ia_p = ia_p;
  c->ja = ja;
  c->i_diag = i_diag;
  c->jx_to_jsea = jx_to_jsea;
  c->isp_prev = isp_prev_dir;
  c->isp_next = isp_next_dir;
  c->sig = sig;
  c->dsip = dsip;
  c->cg = cg;
  c->wn = wn;
  c->va = va;
  c->vaold = vaold;
  c->aspar = aspar_jac;
  c->b_jac = b_jac;
  c->u_jac = u_jac;
  c->cad_the = cad_the;
  c->cas_sig = cas_sig;
  c->cwnb = cwnb_sig_m2;
  c->tria03 = tria03;
  c->posi = posi;
  c->ie_cell = ie_cell;
  c->pos_cell = pos_cell;
  c->cx = cx;
  c->cy = cy;
  c->mapwn = mapwn;
  c->ec2 = ec2;
  c->esc = esc;
  c->es2 = es2;
  c->cthg0s = cthg0s;
  c->dw = dw;
  c->dddx = dddx;
  c->dddy = dddy;
  c->dcxdx = dcxdx;
  c->dcxdy = dcxdy;
  c->dcydx = dcydx;
  c->dcydy = dcydy;
  c->isbpi = isbpi;
  c->bbpi0 = bbpi0;
  c->bbpin = bbpin;
  c->wr = ww::pdlib::prop_parall_work_reals(p.nk, p.nth, p.nspec);
  c->chunk = std::max(1, std::min(p.np, kSpectralChunkNodes));
  return run("pdlib.setup", [&]() {
    c->cell_off = Kokkos::View<int*, M>("pdlib_cell_off", p.npa + 1);
    auto ho = Kokkos::create_mirror_view_and_copy(Kokkos::HostSpace(), c->cell_off);
    ww::pdlib::build_cell_off(ccon, p.npa, ho.data());
    Kokkos::deep_copy(c->cell_off, ho);
    if (!ww::pdlib::check_cell_adjacency(c->ine, c->ne, p.npa, ho.data(), c->ie_cell,
                                         c->pos_cell))
      return fail(WW_KOKKOS_ERR_BAD_SHAPE, "PDLIB_IE_CELL/POS_CELL do not list INE");
    c->swork = Kokkos::View<float*, M>("pdlib_swork",
                                       static_cast<std::size_t>(c->chunk) * c->wr);
    c->dmm_all = Kokkos::View<float**, Kokkos::LayoutLeft, M>("pdlib_dmm", c->nk2 + 1, p.np);
    c->dwni_all = Kokkos::View<float**, Kokkos::LayoutLeft, M>("pdlib_dwni", p.nk, p.np);
    c->w = ww::pdlib::JgsWork<M>::allocate(p.nspec, p.nk, p.nseal);
    c->jv = ww::pdlib::JacobiVecWork<M>::allocate(p.npa, c->ne, kVecIspBatch);
    c->ppa.nk = p.nk;
    c->ppa.nth = p.nth;
    c->ppa.nspec = p.nspec;
    c->ppa.msea = c->nsea;
    c->ppa.ny = 1;
    c->ppa.lpdlib = 1;
    c->ppa.flcur = flag(c->flags, fFlcur) ? 1 : 0;
    c->ppa.dmin = rpar[kDmin];
    c->ppa.ctmax = rpar[kCtmax];
    c->ppa.dth = rpar[kDth];
    c->ppa.sig = sig;
    c->ppa.dsip = dsip;
    c->ppa.ecos = ecos;
    c->ppa.esin = esin;
    c->ppa.ec2 = ec2;
    c->ppa.esc = esc;
    c->ppa.es2 = es2;
    c->ppa.mapwn = mapwn;
    c->ppa.mapsf = mapsf;
    c->ppa.cthg0s = cthg0s;
    c->ppa.cg = cg;
    c->ppa.wn = wn;
    c->ppa.dw = dw;
    c->ppa.cx = cx;
    c->ppa.cy = cy;
    c->ppa.dddx = dddx;
    c->ppa.dddy = dddy;
    c->ppa.dcxdx = dcxdx;
    c->ppa.dcxdy = dcxdy;
    c->ppa.dcydx = dcydx;
    c->ppa.dcydy = dcydy;
    c->fachfa = rpar[kFachfa];
    c->bound = true;
    return int(WW_KOKKOS_OK);
  });
}

extern "C" int ww_pdlib_jgs_solve(int igrid, WwPdlibVoidFn exchange_va_zero,
                                  WwPdlibVoidFn exchange_u_jac, WwPdlibIntFn allreduce_int,
                                  WwPdlibR8Fn allreduce_norm, WwPdlibReportFn report, float dtg,
                                  float facx, float facy, float vgx, float vgy, float rd10,
                                  float rd20) {
  Ctx* c = ctx_for(igrid);
  if (c == nullptr || !c->bound) return fail(WW_KOKKOS_ERR_NOT_INITIALISED, "grid not bound");
  if (exchange_va_zero == nullptr || allreduce_int == nullptr || allreduce_norm == nullptr ||
      report == nullptr || (!flag(c->flags, fBgs) && exchange_u_jac == nullptr))
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "a solver hook is missing");
  c->exchange_va_zero = exchange_va_zero;
  c->exchange_u_jac = exchange_u_jac;
  c->allreduce_int = allreduce_int;
  c->allreduce_norm = allreduce_norm;
  c->report = report;
  c->rd10 = rd10;
  c->rd20 = rd20;
  c->p.dtg = dtg;
  c->p.facx = facx;
  c->p.facy = facy;
  c->p.vgx = vgx;
  c->p.vgy = vgy;
  return run("pdlib.jgs_solve", [&]() {
    const E exec;
    const bool ref1 = flag(c->flags, fRef1), trnk = flag(c->flags, fTrnk);
    int rc = 0;
    if (ref1 && trnk)
      rc = drive<true, true>(*c, exec);
    else if (ref1)
      rc = drive<true, false>(*c, exec);
    else if (trnk)
      rc = drive<false, true>(*c, exec);
    else
      rc = drive<false, false>(*c, exec);
    if (rc == 2)
      return fail(WW_KOKKOS_ERR_UNSUPPORTED,
                  "the driver hit the CAS_SIG read of B_JGS_TERMINATE_NORM (refused at "
                  "setup; setup and call disagree)");
    return rc;
  });
}
