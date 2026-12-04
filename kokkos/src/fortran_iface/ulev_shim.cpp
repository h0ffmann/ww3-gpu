// kokkos/src/fortran_iface/ulev_shim.cpp
// The bind(C) shim of the ulev wiring unit (PATCH.md section 46): W3ULEV on the
// resident VA. Marshalling only; all arithmetic is in ww_kokkos/updt_w3ulev.hpp.
//
// Memory contract (phase 2). VA is read and written in d_va
// (ww::resident::device_va / device_written), so VA never crosses between host
// and device on a water-level update step once resident. Field arrays (MAPSF,
// MAPSTA, MAPST2, ZB, WLEV, WLV, DW, WN, CG, UST, SIG, DSIP, MAPWN, EWN1, ECG1)
// live in persistent device buffers grown on demand and freed via a Kokkos
// finalize hook. No Unified Memory.
//
// WW_KOKKOS_ULEV_COUNT=1 prints calls, sea points, and field H2D/D2H bytes at
// exit. WW_KOKKOS_TIMERS=1 times ulev.call, ulev.h2d, ulev.kernel and ulev.d2h.
//
// SPDX-License-Identifier: MIT

#include "fortran_iface/ulev_c.hpp"
#include "fortran_iface/timers.hpp"
#include "fortran_iface/ww_kokkos_c.hpp"

#include <Kokkos_Core.hpp>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <new>
#include <string>
#include <type_traits>

#include "ww_kokkos/prop_wavnu1.hpp"
#include "ww_kokkos/real.hpp"
#include "ww_kokkos/resident_state.hpp"
#include "ww_kokkos/updt_w3ulev.hpp"

namespace ww::ulevshim {
namespace {

using ww::Real;
using Exec = Kokkos::DefaultExecutionSpace;
using Mem = Exec::memory_space;
static_assert(std::is_same_v<Real, float>, "the C ABI passes REAL as float");

template <class T>
using H1 = Kokkos::View<T*, Kokkos::LayoutLeft, Kokkos::HostSpace,
                        Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
template <class T>
using H2 = Kokkos::View<T**, Kokkos::LayoutLeft, Kokkos::HostSpace,
                        Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
template <class T>
using D1 = Kokkos::View<T*, Exec>;
template <class T>
using D2 = Kokkos::View<T**, Kokkos::LayoutLeft, Exec>;

std::atomic<long long> g_calls{0}, g_points{0}, g_h2d_bytes{0}, g_d2h_bytes{0};

void print_counts() {
  std::fprintf(stderr, "ww_kokkos: W3ULEV Kokkos calls: %lld\n", g_calls.load());
  std::fprintf(stderr, "ww_kokkos: W3ULEV sea points: %lld\n", g_points.load());
  std::fprintf(stderr, "ww_kokkos: W3ULEV field bytes H2D: %lld\n", g_h2d_bytes.load());
  std::fprintf(stderr, "ww_kokkos: W3ULEV field bytes D2H: %lld\n", g_d2h_bytes.load());
}

[[maybe_unused]] const bool g_count_on = [] {
  const char* v = std::getenv("WW_KOKKOS_ULEV_COUNT");
  const bool c = v != nullptr && std::strcmp(v, "1") == 0;
  if (c) std::atexit(print_counts);
  return c;
}();

struct Bufs {
  D2<int> mapsf, mapsta, mapst2;
  D1<Real> zb, wlv, dw, ust, sig, dsip, ewn1, ecg1;
  D2<Real> wlev, wn, cg;
  D1<int> mapwn;
  bool hook_pushed = false;

  void clear() {
    mapsf = D2<int>();
    mapsta = D2<int>();
    mapst2 = D2<int>();
    zb = D1<Real>();
    wlv = D1<Real>();
    dw = D1<Real>();
    ust = D1<Real>();
    sig = D1<Real>();
    dsip = D1<Real>();
    ewn1 = D1<Real>();
    ecg1 = D1<Real>();
    wlev = D2<Real>();
    wn = D2<Real>();
    cg = D2<Real>();
    mapwn = D1<int>();
  }
};

Bufs& bufs() {
  static auto* b = new Bufs();
  return *b;
}

void release_on_finalize() {
  bufs().clear();
  bufs().hook_pushed = false;
}

template <class T>
void ensure1(D1<T>& v, const char* name, size_t n) {
  if (v.extent(0) != n)
    v = D1<T>(Kokkos::view_alloc(Kokkos::WithoutInitializing, std::string(name)), n);
}

template <class T>
void ensure2(D2<T>& v, const char* name, size_t n0, size_t n1) {
  if (v.extent(0) != n0 || v.extent(1) != n1)
    v = D2<T>(Kokkos::view_alloc(Kokkos::WithoutInitializing, std::string(name)), n0, n1);
}

int fail(int code, const char* msg) {
  std::fprintf(stderr, "ww_kokkos: ww_ulev_va: %s (code %d)\n", msg, code);
  return code;
}

void on_nk_error(void* ctx) { *static_cast<int*>(ctx) = 1; }

}  // namespace
}  // namespace ww::ulevshim

extern "C" int ww_ulev_va(int igrid, const int* ipar, int nipar, const float* rpar, int nrpar,
                          int* tlev, const int* tln, float* va, int nspec, int nsealm,
                          const int* mapsf, int* mapsta, int* mapst2, const float* zb,
                          const float* wlev, float* wlv, float* dw, float* wn, float* cg,
                          float* ust, const float* sig, const float* dsip, const int* mapwn,
                          const float* ewn1, const float* ecg1, int* nk_err) {
  using namespace ww::ulevshim;
  try {
    if (!Kokkos::is_initialized() || Kokkos::is_finalized())
      return fail(WW_KOKKOS_ERR_NOT_INITIALISED, "Kokkos is not initialised");
    if (ipar == nullptr || rpar == nullptr || tlev == nullptr || tln == nullptr ||
        va == nullptr || mapsf == nullptr || mapsta == nullptr || mapst2 == nullptr ||
        zb == nullptr || wlev == nullptr || wlv == nullptr || dw == nullptr || wn == nullptr ||
        cg == nullptr || ust == nullptr || sig == nullptr || dsip == nullptr ||
        mapwn == nullptr || ewn1 == nullptr || ecg1 == nullptr || nk_err == nullptr)
      return fail(WW_KOKKOS_ERR_BAD_SHAPE, "null pointer argument");
    if (nipar != WW_ULEV_NIPAR || nrpar != WW_ULEV_NRPAR)
      return fail(WW_KOKKOS_ERR_BAD_SHAPE, "unexpected ipar/rpar length");

    *nk_err = 0;
    const int nk = ipar[WW_ULEV_NK];
    const int nth = ipar[WW_ULEV_NTH];
    const int nspec_p = ipar[WW_ULEV_NSPEC];
    const int nx = ipar[WW_ULEV_NX];
    const int ny = ipar[WW_ULEV_NY];
    const int nsea = ipar[WW_ULEV_NSEA];
    const int msea = ipar[WW_ULEV_MSEA];
    const int nsealm_p = ipar[WW_ULEV_NSEALM];
    const int nseatm = ipar[WW_ULEV_NSEATM];
    const int iaproc = ipar[WW_ULEV_IAPROC];
    const int naproc = ipar[WW_ULEV_NAPROC];
    const int gtype = ipar[WW_ULEV_GTYPE];
    const int n1max = ipar[WW_ULEV_N1MAX];
    const int nar1d = ipar[WW_ULEV_NAR1D];

    if (nk < 2) {
      *nk_err = 1;
      return WW_KOKKOS_OK;
    }
    if (nth <= 0 || nspec <= 0 || nspec != nspec_p || nspec != nk * nth || nx <= 0 || ny <= 0 ||
        nsea <= 0 || msea < nsea || nsealm < 0 || nsealm != nsealm_p || nseatm < nsea ||
        naproc <= 0 || nar1d <= 0 || n1max < 1 || n1max > nar1d)
      return fail(WW_KOKKOS_ERR_BAD_SHAPE, "bad grid or table extents");

    ww::timers::Region tcall("ulev.call");
    Bufs& b = bufs();
    if (!b.hook_pushed) {
      Kokkos::push_finalize_hook(release_on_finalize);
      b.hook_pushed = true;
    }

    ww::resident::DevVa dva;
    const int st = ww::resident::device_va(igrid, va, nspec, nsealm, dva);
    if (st != WW_KOKKOS_OK) return fail(st, "the resident VA refused this call");

    const size_t snk2 = static_cast<size_t>(nk) + 2;
    const size_t snx = static_cast<size_t>(nx);
    const size_t sny = static_cast<size_t>(ny);
    const size_t snsea = static_cast<size_t>(nsea);
    const size_t smsea = static_cast<size_t>(msea);
    const size_t snsea1 = snsea + 1;
    const size_t snseatm1 = static_cast<size_t>(nseatm) + 1;
    const size_t smapwn = static_cast<size_t>(nspec + nth);
    const size_t snar1 = static_cast<size_t>(nar1d) + 1;

    Exec exec;
    {
      ww::timers::Region th2d("ulev.h2d");
      ensure2(b.mapsf, "ulev.mapsf", smsea, 3);
      ensure2(b.mapsta, "ulev.mapsta", sny, snx);
      ensure2(b.mapst2, "ulev.mapst2", sny, snx);
      ensure1(b.zb, "ulev.zb", smsea);
      ensure2(b.wlev, "ulev.wlev", snx, sny);
      ensure1(b.wlv, "ulev.wlv", snsea);
      ensure1(b.dw, "ulev.dw", snsea1);
      ensure2(b.wn, "ulev.wn", snk2, snsea1);
      ensure2(b.cg, "ulev.cg", snk2, snsea1);
      ensure1(b.ust, "ulev.ust", snseatm1);
      ensure1(b.sig, "ulev.sig", snk2);
      ensure1(b.dsip, "ulev.dsip", snk2);
      ensure1(b.mapwn, "ulev.mapwn", smapwn);
      ensure1(b.ewn1, "ulev.ewn1", snar1);
      ensure1(b.ecg1, "ulev.ecg1", snar1);

      Kokkos::deep_copy(exec, b.mapsf, H2<const int>(mapsf, smsea, 3));
      Kokkos::deep_copy(exec, b.mapsta, H2<int>(mapsta, sny, snx));
      Kokkos::deep_copy(exec, b.mapst2, H2<int>(mapst2, sny, snx));
      Kokkos::deep_copy(exec, b.zb, H1<const Real>(zb, smsea));
      Kokkos::deep_copy(exec, b.wlev, H2<const Real>(wlev, snx, sny));
      Kokkos::deep_copy(exec, b.wlv, H1<Real>(wlv, snsea));
      Kokkos::deep_copy(exec, b.dw, H1<Real>(dw, snsea1));
      Kokkos::deep_copy(exec, b.wn, H2<Real>(wn, snk2, snsea1));
      Kokkos::deep_copy(exec, b.cg, H2<Real>(cg, snk2, snsea1));
      Kokkos::deep_copy(exec, b.ust, H1<Real>(ust, snseatm1));
      Kokkos::deep_copy(exec, b.sig, H1<const Real>(sig, snk2));
      Kokkos::deep_copy(exec, b.dsip, H1<const Real>(dsip, snk2));
      Kokkos::deep_copy(exec, b.mapwn, H1<const int>(mapwn, smapwn));
      Kokkos::deep_copy(exec, b.ewn1, H1<const Real>(ewn1, snar1));
      Kokkos::deep_copy(exec, b.ecg1, H1<const Real>(ecg1, snar1));

      const long long h2d =
          static_cast<long long>((smsea * 3 + sny * snx * 2 + smapwn) * sizeof(int) +
                                 (smsea + snx * sny + snsea + snsea1 + snk2 * snsea1 * 2 +
                                  snseatm1 + snk2 * 2 + snar1 * 2) *
                                     sizeof(Real));
      g_h2d_bytes.fetch_add(h2d, std::memory_order_relaxed);
    }

    ww::updt::UlevHooks hooks{nk_err, &on_nk_error};
    ww::updt::UlevScalars s{};
    s.nk = nk;
    s.nth = nth;
    s.nspec = nspec;
    s.dmin = rpar[WW_ULEV_DMIN];
    s.fachfa = rpar[WW_ULEV_FACHFA];
    s.iaproc = iaproc;
    s.naproc = naproc;
    s.lpdlib = false;
    s.gtype = gtype;

    ww::prop::DispTable disp{};
    disp.ewn1 = b.ewn1.data();
    disp.ecg1 = b.ecg1.data();
    disp.dsie = rpar[WW_ULEV_DSIE];
    disp.n1max = n1max;

    {
      ww::timers::Region tk("ulev.kernel");
      ww::updt::w3ulev<Exec>(exec, hooks, s, disp, tlev, tln, b.mapsf, b.mapsta, b.mapst2, b.zb,
                             b.wlev, b.wlv, b.dw, b.wn, b.cg, b.ust, b.sig, b.dsip, b.mapwn, dva);
      exec.fence();
    }

    ww::resident::device_written(igrid);

    {
      ww::timers::Region td2h("ulev.d2h");
      Kokkos::deep_copy(exec, H2<int>(mapsta, sny, snx), b.mapsta);
      Kokkos::deep_copy(exec, H2<int>(mapst2, sny, snx), b.mapst2);
      Kokkos::deep_copy(exec, H1<Real>(wlv, snsea), b.wlv);
      Kokkos::deep_copy(exec, H1<Real>(dw, snsea1), b.dw);
      Kokkos::deep_copy(exec, H2<Real>(wn, snk2, snsea1), b.wn);
      Kokkos::deep_copy(exec, H2<Real>(cg, snk2, snsea1), b.cg);
      Kokkos::deep_copy(exec, H1<Real>(ust, snseatm1), b.ust);
      exec.fence();

      const long long d2h =
          static_cast<long long>((sny * snx * 2) * sizeof(int) +
                                 (snsea + snsea1 + snk2 * snsea1 * 2 + snseatm1) * sizeof(Real));
      g_d2h_bytes.fetch_add(d2h, std::memory_order_relaxed);
    }

    g_calls.fetch_add(1, std::memory_order_relaxed);
    g_points.fetch_add(nsea, std::memory_order_relaxed);
    return WW_KOKKOS_OK;
  } catch (const std::exception& e) {
    return fail(WW_KOKKOS_ERR_RUNTIME, e.what());
  } catch (...) {
    return fail(WW_KOKKOS_ERR_RUNTIME, "unknown exception");
  }
}
