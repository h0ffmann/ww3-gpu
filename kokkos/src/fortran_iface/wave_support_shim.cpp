// kokkos/src/fortran_iface/wave_support_shim.cpp
// The bind(C) shim of W3WAVE's per-step support routines: the C ABI of
// ww_kokkos_c.hpp ("W3WAVE support") over the headers of
// docs/W3WAVE_SUPPORT_KOKKOS_PLAN_202610.md. Marshalling only: on a host backend
// (OpenMP, Serial) every entry point operates on the caller's Fortran arrays in
// place via unmanaged Views (no copy, no per-call allocation); on a device backend
// (CUDA) device Views and pinned host staging arenas persist across calls and are
// released in Kokkos' finalize hook, read-only host inputs use content-verified
// (std::memcmp + shape) shadow caches, all transfers use stream-ordered
// Kokkos::deep_copy(exec, ...), and all D2H outputs stage through persistent
// Kokkos::CudaHostPinnedSpace buffers with a single trailing exec.fence().
//
// The caller is W3WAVE (w3wavemd.F90) or W3INIT (DISTAB), through the wrappers
// W3KOKKOS_<R> of w3kokkosmd.F90, each inside !$OMP CRITICAL (WW_KOKKOS_WAVE). The
// shim holds no grid state, so no per-grid context: every call carries its sizes.
// Inside an OpenMP parallel region (host builds) the kernels run on Kokkos::Serial,
// as in the other shims; W3GATH and W3SCAT always do in a host build (serial_on_host).
// Nothing throws across the boundary; every entry point returns a WwKokkosStatus.
//
// Two marshalling choices change no arithmetic and are worth knowing:
//  * W3GATH/W3SCAT move one spectral component and run once per component and time
//    step (41 472 calls each on the coast case), so their fixed cost per call is the
//    cost. On a device the shim packs the row VA(ISPEC, 0:NSEA) into a persistent
//    pinned staging buffer and copies it into a (1, NSEA+1) device buffer, calling
//    the launcher with ISPEC = 1 so a call costs O(NSEA), not O(NSPEC*NSEA); static
//    grid maps (MAPSF, MAPSTA) stay shadow-cached on device.
//  * W3UTRN reads TRNY(0) with TRFLAG = 1, 3, 5 when the cell IXY = 1 is a sea point
//    (w3updtmd.F90:2954 at the pin, outside the array, as the Fortran does). The shim
//    reads trny[-1], the same address the Fortran reads, only in that case.
//
// WW_KOKKOS_WAVE_COUNT=1 prints "ww_kokkos: W3<R> calls: N" per routine at exit,
// the evidence that a run exercised the port.
//
// SPDX-License-Identifier: MIT

#include "fortran_iface/timers.hpp"
#include "fortran_iface/ww_kokkos_c.hpp"

#include <Kokkos_Core.hpp>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <mutex>
#include <new>
#include <string>
#include <type_traits>
#include <vector>

#include "ww_kokkos/disp_distab.hpp"
#include "ww_kokkos/prop_map3.hpp"
#include "ww_kokkos/prop_mapt.hpp"
#include "ww_kokkos/real.hpp"
#include "ww_kokkos/updt_dzxy.hpp"
#include "ww_kokkos/updt_utrn.hpp"
#include "ww_kokkos/updt_uwnd.hpp"
#include "ww_kokkos/wave_gath_scat.hpp"

#if defined(KOKKOS_ENABLE_OPENMP) && defined(KOKKOS_ENABLE_SERIAL) && \
    !defined(KOKKOS_ENABLE_CUDA) && !defined(KOKKOS_ENABLE_HIP) && !defined(KOKKOS_ENABLE_SYCL)
#define WW_WAVE_SERIAL_NESTED 1
#include <omp.h>
#endif

namespace ww::waveshim {
namespace {

using ww::Real;
using Host = Kokkos::HostSpace;
#if defined(KOKKOS_ENABLE_CUDA)
using PinnedSpace = Kokkos::CudaHostPinnedSpace;
#else
using PinnedSpace = Kokkos::HostSpace;
#endif

template <class T>
using Borrowed = Kokkos::View<T*, Kokkos::LayoutLeft, Host, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
template <class T>
using HostUnmanaged2 =
    Kokkos::View<T**, Kokkos::LayoutLeft, Host, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
template <class T, class E>
using Unmanaged1E = Kokkos::View<T*, E, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
template <class T, class E>
using Unmanaged2E = Kokkos::View<T**, Kokkos::LayoutLeft, E, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
template <class T, class M>
using Unmanaged1M = Kokkos::View<T*, Kokkos::LayoutLeft, M, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
template <class T, class M>
using Unmanaged2M = Kokkos::View<T**, Kokkos::LayoutLeft, M, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;

/// True when E's kernels can read and write the caller's (host) arrays in place.
template <class E>
constexpr bool kInPlace = Kokkos::SpaceAccessibility<E, Kokkos::HostSpace>::accessible;

enum Routine { GATH, SCAT, UWND, UTRN, DZXY, MAP3, MAPT, DISTAB, NROUTINES };
const char* const kName[NROUTINES] = {"W3GATH", "W3SCAT", "W3UWND", "W3UTRN",
                                      "W3DZXY", "W3MAP3", "W3MAPT", "DISTAB"};
const char* const kRegion[NROUTINES] = {"wave.gath.call", "wave.scat.call", "wave.uwnd.call",
                                        "wave.utrn.call", "wave.dzxy.call", "wave.map3.call",
                                        "wave.mapt.call", "wave.distab.call"};
std::atomic<long long> g_calls[NROUTINES];

void print_counts() {
  for (int r = 0; r < NROUTINES; ++r)
    std::fprintf(stderr, "ww_kokkos: %s calls: %lld\n", kName[r], g_calls[r].load());
}

/// Counts one call; registers the exit print once when WW_KOKKOS_WAVE_COUNT=1.
void count(Routine r) {
  static const bool on = [] {
    const char* v = std::getenv("WW_KOKKOS_WAVE_COUNT");
    const bool c = v != nullptr && std::strcmp(v, "1") == 0;
    if (c) std::atexit(print_counts);
    return c;
  }();
  (void)on;
  g_calls[r].fetch_add(1, std::memory_order_relaxed);
}

int fail(int code, const char* what) {
  std::fprintf(stderr, "ww_kokkos: W3WAVE support: %s (code %d)\n", what, code);
  return code;
}

bool nested_in_openmp() {
#if defined(WW_WAVE_SERIAL_NESTED)
  return omp_get_level() > 0;
#else
  return false;
#endif
}

constexpr size_t align64(size_t n) { return (n + size_t{63}) & ~size_t{63}; }

/// Persistent pinned host staging arena (CudaHostPinnedSpace on CUDA, HostSpace otherwise).
/// Capacity grows monotonically and is released in Kokkos' finalize hook; reserving the exact
/// batch size upfront prevents reallocation mid-batch while async transfers are in flight.
struct PinnedArena {
  Kokkos::View<unsigned char*, PinnedSpace> buf;
  size_t off = 0;

  template <class E>
  void begin(const E& e, size_t total_bytes) {
    off = 0;
    if (total_bytes > buf.extent(0)) {
      e.fence("ww_wave.pinned.grow");
      buf = Kokkos::View<unsigned char*, PinnedSpace>();
      buf = Kokkos::View<unsigned char*, PinnedSpace>(
          Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_wave.pinned"), total_bytes);
    }
  }

  template <class T>
  T* alloc(size_t n) {
    off = align64(off);
    T* p = reinterpret_cast<T*>(buf.data() + off);
    off += n * sizeof(T);
    return p;
  }
};

/// Persistent 1-D device buffer, grown monotonically without initialization.
template <class T, class Mem>
struct Dev1 {
  Kokkos::View<T*, Kokkos::LayoutLeft, Mem> dev;

  template <class E>
  Unmanaged1M<T, Mem> ensure(const E& e, const char* name, size_t n) {
    if (dev.extent(0) < n) {
      dev = Kokkos::View<T*, Kokkos::LayoutLeft, Mem>();
      dev = Kokkos::View<T*, Kokkos::LayoutLeft, Mem>(
          Kokkos::view_alloc(e, Kokkos::WithoutInitializing, std::string(name)), n);
    }
    return Unmanaged1M<T, Mem>(dev.data(), n);
  }
};

/// Persistent 2-D LayoutLeft device buffer, reallocated only when extents differ, never initialized.
template <class T, class Mem>
struct Dev2 {
  Kokkos::View<T**, Kokkos::LayoutLeft, Mem> dev;

  template <class E>
  Unmanaged2M<T, Mem> ensure(const E& e, const char* name, size_t n0, size_t n1) {
    if (dev.extent(0) != n0 || dev.extent(1) != n1) {
      dev = Kokkos::View<T**, Kokkos::LayoutLeft, Mem>();
      dev = Kokkos::View<T**, Kokkos::LayoutLeft, Mem>(
          Kokkos::view_alloc(e, Kokkos::WithoutInitializing, std::string(name)), n0, n1);
    }
    return Unmanaged2M<T, Mem>(dev.data(), n0, n1);
  }
};

/// Content-verified (std::memcmp + shape) 1-D device shadow cache for read-only/inout host inputs.
template <class T, class Mem>
struct Shadow1 {
  Kokkos::View<T*, Kokkos::LayoutLeft, Mem> dev;
  std::vector<T> host_copy;
  size_t n0 = 0;
  bool valid = false;

  bool needs_upload(const T* src, size_t n) const {
    if (!valid || n0 != n || dev.extent(0) < n) return true;
    return n > 0 && std::memcmp(host_copy.data(), src, n * sizeof(T)) != 0;
  }

  size_t h2d_bytes(const T* src, size_t n) const {
    return needs_upload(src, n) ? align64(n * sizeof(T)) : 0;
  }

  template <class E>
  Unmanaged1M<T, Mem> sync(const E& e, const char* name, const T* src, size_t n, PinnedArena& stage) {
    if (!needs_upload(src, n)) return Unmanaged1M<T, Mem>(dev.data(), n);
    if (dev.extent(0) < n) {
      dev = Kokkos::View<T*, Kokkos::LayoutLeft, Mem>();
      dev = Kokkos::View<T*, Kokkos::LayoutLeft, Mem>(
          Kokkos::view_alloc(e, Kokkos::WithoutInitializing, std::string(name)), n);
    }
    host_copy.resize(n);
    if (n > 0) {
      const size_t bytes = n * sizeof(T);
      std::memcpy(host_copy.data(), src, bytes);
      T* pinned = stage.alloc<T>(n);
      std::memcpy(pinned, src, bytes);
      Kokkos::View<const T*, Kokkos::LayoutLeft, PinnedSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>>
          hp(pinned, n);
      Kokkos::deep_copy(e, Unmanaged1M<T, Mem>(dev.data(), n), hp);
    }
    n0 = n;
    valid = true;
    return Unmanaged1M<T, Mem>(dev.data(), n);
  }

  template <class E>
  Unmanaged1M<T, Mem> ensure_writable(const E& e, const char* name, size_t n) {
    if (dev.extent(0) < n) {
      dev = Kokkos::View<T*, Kokkos::LayoutLeft, Mem>();
      dev = Kokkos::View<T*, Kokkos::LayoutLeft, Mem>(
          Kokkos::view_alloc(e, Kokkos::WithoutInitializing, std::string(name)), n);
    }
    valid = false;
    return Unmanaged1M<T, Mem>(dev.data(), n);
  }

  void invalidate() { valid = false; }

  /// Updates the host shadow after device-computed data has been copied back to host `src`.
  void update_from_host(const T* src, size_t n) {
    host_copy.resize(n);
    if (n > 0) std::memcpy(host_copy.data(), src, n * sizeof(T));
    n0 = n;
    valid = (dev.extent(0) >= n);
  }
};

/// Content-verified (std::memcmp + shape) 2-D device shadow cache for read-only host inputs.
template <class T, class Mem>
struct Shadow2 {
  Kokkos::View<T**, Kokkos::LayoutLeft, Mem> dev;
  std::vector<T> host_copy;
  size_t n0 = 0, n1 = 0;
  bool valid = false;

  bool needs_upload(const T* src, size_t m0, size_t m1) const {
    if (!valid || n0 != m0 || n1 != m1 || dev.extent(0) != m0 || dev.extent(1) != m1) return true;
    const size_t count = m0 * m1;
    return count > 0 && std::memcmp(host_copy.data(), src, count * sizeof(T)) != 0;
  }

  size_t h2d_bytes(const T* src, size_t m0, size_t m1) const {
    return needs_upload(src, m0, m1) ? align64(m0 * m1 * sizeof(T)) : 0;
  }

  template <class E>
  Unmanaged2M<T, Mem> sync(const E& e, const char* name, const T* src, size_t m0, size_t m1,
                           PinnedArena& stage) {
    if (!needs_upload(src, m0, m1)) return Unmanaged2M<T, Mem>(dev.data(), m0, m1);
    if (dev.extent(0) != m0 || dev.extent(1) != m1) {
      dev = Kokkos::View<T**, Kokkos::LayoutLeft, Mem>();
      dev = Kokkos::View<T**, Kokkos::LayoutLeft, Mem>(
          Kokkos::view_alloc(e, Kokkos::WithoutInitializing, std::string(name)), m0, m1);
    }
    const size_t count = m0 * m1;
    host_copy.resize(count);
    if (count > 0) {
      const size_t bytes = count * sizeof(T);
      std::memcpy(host_copy.data(), src, bytes);
      T* pinned = stage.alloc<T>(count);
      std::memcpy(pinned, src, bytes);
      Kokkos::View<const T**, Kokkos::LayoutLeft, PinnedSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>>
          hp(pinned, m0, m1);
      Kokkos::deep_copy(e, Unmanaged2M<T, Mem>(dev.data(), m0, m1), hp);
    }
    n0 = m0;
    n1 = m1;
    valid = true;
    return Unmanaged2M<T, Mem>(dev.data(), m0, m1);
  }
};

/// Stages one device View into the pinned D2H arena (async on stream e). Caller fences once
/// after all stage_d2h calls, then memcpy's from the returned pinned pointer.
template <class T, class V, class E>
T* stage_d2h(const E& e, const V& d, PinnedArena& stage) {
  const size_t n = d.size();
  T* pinned = stage.alloc<T>(n);
  if (n > 0) {
    Kokkos::View<T*, Kokkos::LayoutLeft, PinnedSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>> hp(
        pinned, n);
    Kokkos::View<const T*, Kokkos::LayoutLeft, typename V::device_type,
                 Kokkos::MemoryTraits<Kokkos::Unmanaged>>
        flat(d.data(), n);
    Kokkos::deep_copy(e, hp, flat);
  }
  return pinned;
}

/// Persistent device and pinned buffers for all W3WAVE support routines, released in Kokkos'
/// finalize hook. g_buf_mutex serialises their users (the Fortran caller is already inside
/// !$OMP CRITICAL (WW_KOKKOS_WAVE)).
template <class Mem>
struct WaveBuffers {
  PinnedArena h2d;
  PinnedArena d2h;

  // W3GATH / W3SCAT
  Dev2<Real, Mem> gs_row;
  Shadow2<int, Mem> gs_mapsf;
  Shadow1<int, Mem> gs_mapsta;
  Dev1<Real, Mem> gs_field;

  // W3UWND
  Shadow2<int, Mem> uw_mapsf;
  Shadow2<Real, Mem> uw_wx0, uw_wy0, uw_dt0, uw_wxn, uw_wyn, uw_dtn;
  Shadow1<Real, Mem> uw_cx, uw_cy;
  Shadow1<Real, Mem> uw_ua0, uw_uai, uw_ud0, uw_udi, uw_as0, uw_asi;
  Dev1<Real, Mem> uw_ua, uw_ud, uw_as, uw_u10, uw_u10d;

  // W3UTRN (trix/triy also reused as work buffers on host builds)
  Shadow1<Real, Mem> ut_trnx, ut_trny, ut_ice, ut_berg;
  Shadow2<int, Mem> ut_mapsf, ut_mapsta;
  Shadow2<Real, Mem> ut_hpfac, ut_hqfac;
  Dev2<Real, Mem> ut_atrnx, ut_atrny;
  Dev1<Real, Mem> ut_trix, ut_triy;

  // W3DZXY
  Shadow1<Real, Mem> dz_zz;
  Shadow2<int, Mem> dz_mapsta, dz_mapfs;
  Shadow2<Real, Mem> dz_dpdx, dz_dpdy, dz_dqdx, dz_dqdy;
  Dev2<Real, Mem> dz_gx, dz_gy;

  // W3MAP3
  Shadow1<int, Mem> m3_mapsta;
  Shadow2<int, Mem> m3_mapsf;
  Shadow1<int, Mem> m3_mapx2, m3_mapy2, m3_mapaxy, m3_mapth2, m3_mapwn2;
  Dev1<int, Mem> m3_mapcxy, m3_counts;

  // W3MAPT
  Shadow2<int, Mem> mt_mapsf;
  Shadow2<Real, Mem> mt_atrnx, mt_atrny;
  Shadow1<int, Mem> mt_maptrn;

  // DISTAB
  Dev1<Real, Mem> dt_ewn1, dt_ecg1;
};

template <class Mem>
WaveBuffers<Mem>& wave_buffers() {
  static WaveBuffers<Mem>* b = [] {
    auto* p = new WaveBuffers<Mem>();
    Kokkos::push_finalize_hook([p] { *p = WaveBuffers<Mem>(); });
    return p;
  }();
  return *b;
}

std::mutex g_buf_mutex;

/// W3GATH and W3SCAT run on Kokkos::Serial in a host build, as the Fortran runs them: their
/// ISEA loops carry no OpenMP directive (WW3-noaa/model/src/w3wavemd.F90:3163-3166 and
/// :3478-3481 at 03adda91) and W3WAVE's ISPEC loop around them none either. Each call copies
/// one component of 3 791 floats on the coast case, a few microseconds of work, where an
/// OpenMP launch of all the threads costs tens (more on a loaded machine), and they run 2 x
/// 41 472 times there. A copy has no order to keep, so the space changes no bit.
#if defined(WW_WAVE_SERIAL_NESTED)
bool serial_on_host(Routine r) { return r == GATH || r == SCAT; }
#endif

/// Runs f(E()) on Kokkos::Serial inside an OpenMP region (and for serial_on_host), else on
/// the default space, and turns an exception into a status.
template <class F>
int run(Routine r, const F& f) {
  try {
    if (!Kokkos::is_initialized()) return fail(WW_KOKKOS_ERR_NOT_INITIALISED, "before ww_kokkos_init");
    int rc;
#if defined(WW_WAVE_SERIAL_NESTED)
    const bool serial = nested_in_openmp() || serial_on_host(r);
#else
    const bool serial = nested_in_openmp();  // false: no Serial space beside a device
#endif
    ww::timers::Region t(kRegion[r], !serial);
#if defined(WW_WAVE_SERIAL_NESTED)
    if (serial)
      rc = f(Kokkos::Serial());
    else
#endif
      rc = f(Kokkos::DefaultExecutionSpace());
    if (rc == WW_KOKKOS_OK) count(r);
    return rc;
  } catch (const std::bad_alloc& e) {
    return fail(WW_KOKKOS_ERR_RUNTIME, e.what());
  } catch (const std::exception& e) {
    return fail(WW_KOKKOS_ERR_KERNEL, e.what());
  } catch (...) {
    return fail(WW_KOKKOS_ERR_KERNEL, "unknown exception");
  }
}

}  // namespace
}  // namespace ww::waveshim

using namespace ww::waveshim;

extern "C" {

// ww_wave_gath: W3GATH(ISPEC, FIELD), W3_SHRD (w3wavemd.F90, W3GATH).
// | C      | Fortran                 | Type          | Intent | Shape            |
// | ispec  | ISPEC                   | int           | in     | 1..NSPEC         |
// | nspec  | NSPEC                   | int           | in     | rows of VA       |
// | nsea   | NSEA                    | int           | in     |                  |
// | ncol   | SIZE(VA,2) = NSEALM+1   | int           | in     | columns of VA    |
// | msea   | SIZE(MAPSF,1)           | int           | in     | rows of MAPSF    |
// | nx, ny | NX, NY                  | int           | in     |                  |
// | va     | VA(NSPEC,0:NSEALM)      | const float*  | in     | nspec x ncol     |
// | mapsf  | MAPSF(MSEA,3)           | const int*    | in     | msea x 3         |
// | field  | FIELD(1-NY:NY*(NX+2))   | float*        | out    | NY*(NX+3)        |
int ww_wave_gath(int ispec, int nspec, int nsea, int ncol, int msea, int nx, int ny,
                 const float* va, const int* mapsf, float* field) {
  if (ispec < 1 || ispec > nspec || nsea < 0 || ncol < nsea + 1 || msea < nsea || nx < 1 ||
      ny < 1 || va == nullptr || mapsf == nullptr || field == nullptr)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "ww_wave_gath: bad sizes or null pointer");
  return run(GATH, [&](const auto& e) {
    using E = std::decay_t<decltype(e)>;
    const size_t nf = static_cast<size_t>(ny) * static_cast<size_t>(nx + 3);
    const size_t ns = static_cast<size_t>(nspec);
    const size_t n1 = static_cast<size_t>(nsea) + 1;
    if constexpr (kInPlace<E>) {
      // The kernel zeroes FIELD and copies VA(ISPEC, 1:NSEA) into it, at the caller's addresses.
      HostUnmanaged2<const Real> dva(va, ns, static_cast<size_t>(ncol));
      HostUnmanaged2<const int> dmap(mapsf, static_cast<size_t>(msea), 3);
      Borrowed<Real> dfield(field, nf);
      ww::wave::w3gath<E>(e, ispec, nsea, ny, dva, dmap, dfield);
    } else {
      using M = typename E::memory_space;
      std::lock_guard<std::mutex> lock(g_buf_mutex);
      auto& b = wave_buffers<M>();
      const size_t ms = static_cast<size_t>(msea);
      const size_t h2d_bytes = align64(n1 * sizeof(Real)) + b.gs_mapsf.h2d_bytes(mapsf, ms, 3);
      b.h2d.begin(e, h2d_bytes);
      b.d2h.begin(e, align64(nf * sizeof(Real)));

      Real* hrow = b.h2d.template alloc<Real>(n1);
      for (int isea = 0; isea <= nsea; ++isea)
        hrow[static_cast<size_t>(isea)] =
            va[static_cast<size_t>(isea) * ns + static_cast<size_t>(ispec - 1)];

      auto drow = b.gs_row.ensure(e, "ww_wave.va_row", 1, n1);
      auto dfield = b.gs_field.ensure(e, "ww_wave.field", nf);
      Kokkos::View<const Real**, Kokkos::LayoutLeft, PinnedSpace,
                   Kokkos::MemoryTraits<Kokkos::Unmanaged>>
          hrow_v(hrow, 1, n1);
      Kokkos::deep_copy(e, drow, hrow_v);
      auto dmap = b.gs_mapsf.sync(e, "ww_wave.mapsf", mapsf, ms, 3, b.h2d);
      ww::wave::w3gath<E>(e, 1, nsea, ny, drow, dmap, dfield);
      Real* hfield = stage_d2h<Real>(e, dfield, b.d2h);
      e.fence("ww_wave.gath d2h");
      std::memcpy(field, hfield, nf * sizeof(Real));
    }
    return int{WW_KOKKOS_OK};
  });
}

// ww_wave_scat: W3SCAT(ISPEC, MAPSTA, FIELD), W3_SHRD. As ww_wave_gath, and:
// | mapsta | MAPSTA(NY*NX) dummy     | const int*    | in     | NY*NX            |
// | field  | FIELD(1-NY:NY*(NX+2))   | const float*  | in     | NY*(NX+3)        |
// | va     | VA(NSPEC,0:NSEALM)      | float*        | inout  | row ISPEC, 1:NSEA written |
int ww_wave_scat(int ispec, int nspec, int nsea, int ncol, int msea, int nx, int ny,
                 const int* mapsta, const float* field, const int* mapsf, float* va) {
  if (ispec < 1 || ispec > nspec || nsea < 0 || ncol < nsea + 1 || msea < nsea || nx < 1 ||
      ny < 1 || va == nullptr || mapsf == nullptr || field == nullptr || mapsta == nullptr)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "ww_wave_scat: bad sizes or null pointer");
  return run(SCAT, [&](const auto& e) {
    using E = std::decay_t<decltype(e)>;
    const size_t nf = static_cast<size_t>(ny) * static_cast<size_t>(nx + 3);
    const size_t ns = static_cast<size_t>(nspec);
    const size_t n1 = static_cast<size_t>(nsea) + 1;
    const size_t nc = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    if constexpr (kInPlace<E>) {
      // The kernel writes VA(ISPEC, ISEA) where MAPSTA is nonzero, at the caller's addresses.
      HostUnmanaged2<Real> dva(va, ns, static_cast<size_t>(ncol));
      HostUnmanaged2<const int> dmap(mapsf, static_cast<size_t>(msea), 3);
      Borrowed<const int> dsta(mapsta, nc);
      Borrowed<const Real> dfield(field, nf);
      ww::wave::w3scat<E>(e, ispec, nsea, ny, dsta, dfield, dmap, dva);
    } else {
      using M = typename E::memory_space;
      std::lock_guard<std::mutex> lock(g_buf_mutex);
      auto& b = wave_buffers<M>();
      const size_t ms = static_cast<size_t>(msea);
      const size_t h2d_bytes = align64(n1 * sizeof(Real)) + align64(nf * sizeof(Real)) +
                               b.gs_mapsf.h2d_bytes(mapsf, ms, 3) +
                               b.gs_mapsta.h2d_bytes(mapsta, nc);
      b.h2d.begin(e, h2d_bytes);
      b.d2h.begin(e, align64(n1 * sizeof(Real)));

      Real* hrow = b.h2d.template alloc<Real>(n1);
      for (int isea = 0; isea <= nsea; ++isea)
        hrow[static_cast<size_t>(isea)] =
            va[static_cast<size_t>(isea) * ns + static_cast<size_t>(ispec - 1)];
      Real* hfield = b.h2d.template alloc<Real>(nf);
      std::memcpy(hfield, field, nf * sizeof(Real));

      auto drow = b.gs_row.ensure(e, "ww_wave.va_row", 1, n1);
      auto dfield = b.gs_field.ensure(e, "ww_wave.field", nf);
      Kokkos::View<const Real**, Kokkos::LayoutLeft, PinnedSpace,
                   Kokkos::MemoryTraits<Kokkos::Unmanaged>>
          hrow_v(hrow, 1, n1);
      Kokkos::View<const Real*, Kokkos::LayoutLeft, PinnedSpace,
                   Kokkos::MemoryTraits<Kokkos::Unmanaged>>
          hfield_v(hfield, nf);
      Kokkos::deep_copy(e, drow, hrow_v);
      Kokkos::deep_copy(e, dfield, hfield_v);
      auto dmap = b.gs_mapsf.sync(e, "ww_wave.mapsf", mapsf, ms, 3, b.h2d);
      auto dsta = b.gs_mapsta.sync(e, "ww_wave.mapsta", mapsta, nc, b.h2d);
      ww::wave::w3scat<E>(e, 1, nsea, ny, dsta, dfield, dmap, drow);
      Real* hrow_out = stage_d2h<Real>(e, drow, b.d2h);
      e.fence("ww_wave.scat d2h");
      for (int isea = 1; isea <= nsea; ++isea)
        va[static_cast<size_t>(isea) * ns + static_cast<size_t>(ispec - 1)] =
            hrow_out[static_cast<size_t>(isea)];
    }
    return int{WW_KOKKOS_OK};
  });
}

// ww_wave_uwnd: W3UWND(FLFRST, VGX, VGY) under WNT1 (+ RWND), w3updtmd.F90.
// | C            | Fortran                          | Type         | Intent | Shape     |
// | flfrst       | FLFRST                           | int 0/1      | in     |           |
// | dt0n, dt0t   | DSEC21(TW0,TWN), DSEC21(TW0,TIME)| float        | in     | as stored |
// | flcur        | FLCUR (0 without RWND)           | int 0/1      | in     |           |
// | rwindc       | RWINDC (0 without RWND)          | float        | in     |           |
// | nsea, msea   | NSEA, SIZE(MAPSF,1)              | int          | in     |           |
// | nx, ny       | NX, NY                           | int          | in     |           |
// | mapsf        | MAPSF(MSEA,3)                    | const int*   | in     | msea x 3  |
// | wx0..dtn     | WX0, WY0, DT0, WXN, WYN, DTN     | const float* | in     | NX x NY   |
// | cx, cy       | CX(1:NSEA), CY(1:NSEA)           | const float* | in     | NSEA      |
// | ua0..asi     | UA0, UAI, UD0, UDI, AS0, ASI     | float*       | inout  | NSEA      |
// | ua, ud, as   | UA(1:NSEA), UD(1:NSEA), AS(1:NSEA)| float*      | out    | NSEA      |
// | u10, u10d    | U10, U10D                        | float*       | out    | NSEA      |
int ww_wave_uwnd(int flfrst, float dt0n, float dt0t, int flcur, float rwindc, int nsea, int msea,
                 int nx, int ny, const int* mapsf, const float* wx0, const float* wy0,
                 const float* dt0, const float* wxn, const float* wyn, const float* dtn,
                 const float* cx, const float* cy, float* ua0, float* uai, float* ud0,
                 float* udi, float* as0, float* asi, float* ua, float* ud, float* as,
                 float* u10, float* u10d) {
  if (nsea < 1 || msea < nsea || nx < 1 || ny < 1 || !mapsf || !wx0 || !wy0 || !dt0 || !wxn ||
      !wyn || !dtn || !cx || !cy || !ua0 || !uai || !ud0 || !udi || !as0 || !asi || !ua || !ud ||
      !as || !u10 || !u10d)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "ww_wave_uwnd: bad sizes or null pointer");
  return run(UWND, [&](const auto& e) {
    using E = std::decay_t<decltype(e)>;
    const size_t n = static_cast<size_t>(nsea);
    const size_t ms = static_cast<size_t>(msea);
    const size_t mx = static_cast<size_t>(nx);
    const size_t my = static_cast<size_t>(ny);
    const bool first = flfrst != 0;
    const bool cur = flcur != 0;
    if constexpr (kInPlace<E>) {
      ww::updt::w3uwnd<E>(
          e, first, dt0n, dt0t, cur, rwindc, Unmanaged2E<const int, E>(mapsf, ms, 3),
          Unmanaged2E<const Real, E>(wx0, mx, my), Unmanaged2E<const Real, E>(wy0, mx, my),
          Unmanaged2E<const Real, E>(dt0, mx, my), Unmanaged2E<const Real, E>(wxn, mx, my),
          Unmanaged2E<const Real, E>(wyn, mx, my), Unmanaged2E<const Real, E>(dtn, mx, my),
          Unmanaged1E<const Real, E>(cx, n), Unmanaged1E<const Real, E>(cy, n),
          Unmanaged1E<Real, E>(ua0, n), Unmanaged1E<Real, E>(uai, n),
          Unmanaged1E<Real, E>(ud0, n), Unmanaged1E<Real, E>(udi, n),
          Unmanaged1E<Real, E>(as0, n), Unmanaged1E<Real, E>(asi, n),
          Unmanaged1E<Real, E>(ua, n), Unmanaged1E<Real, E>(ud, n), Unmanaged1E<Real, E>(as, n),
          Unmanaged1E<Real, E>(u10, n), Unmanaged1E<Real, E>(u10d, n));
      e.fence("ww_wave.uwnd");
    } else {
      using M = typename E::memory_space;
      std::lock_guard<std::mutex> lock(g_buf_mutex);
      auto& b = wave_buffers<M>();

      // Upload only what w3uwnd reads for this (flfrst, flcur), skipping cache hits.
      size_t h2d_bytes = 0;
      if (first) {
        h2d_bytes += b.uw_mapsf.h2d_bytes(mapsf, ms, 3) + b.uw_wx0.h2d_bytes(wx0, mx, my) +
                     b.uw_wy0.h2d_bytes(wy0, mx, my) + b.uw_dt0.h2d_bytes(dt0, mx, my) +
                     b.uw_wxn.h2d_bytes(wxn, mx, my) + b.uw_wyn.h2d_bytes(wyn, mx, my) +
                     b.uw_dtn.h2d_bytes(dtn, mx, my);
      } else {
        h2d_bytes += b.uw_ua0.h2d_bytes(ua0, n) + b.uw_uai.h2d_bytes(uai, n) +
                     b.uw_ud0.h2d_bytes(ud0, n) + b.uw_udi.h2d_bytes(udi, n) +
                     b.uw_as0.h2d_bytes(as0, n) + b.uw_asi.h2d_bytes(asi, n);
      }
      if (cur) h2d_bytes += b.uw_cx.h2d_bytes(cx, n) + b.uw_cy.h2d_bytes(cy, n);
      const size_t n_d2h_vecs = first ? 11 : 5;
      b.h2d.begin(e, h2d_bytes);
      b.d2h.begin(e, n_d2h_vecs * align64(n * sizeof(Real)));

      Kokkos::View<const int**, Kokkos::LayoutLeft, E> dmap;
      Kokkos::View<const Real**, Kokkos::LayoutLeft, E> dwx0, dwy0, ddt0, dwxn, dwyn, ddtn;
      Kokkos::View<const Real*, E> dcx, dcy;
      Kokkos::View<Real*, E> dua0, duai, dud0, dudi, das0, dasi;
      if (first) {
        dmap = b.uw_mapsf.sync(e, "ww_wave.mapsf", mapsf, ms, 3, b.h2d);
        dwx0 = b.uw_wx0.sync(e, "ww_wave.wx0", wx0, mx, my, b.h2d);
        dwy0 = b.uw_wy0.sync(e, "ww_wave.wy0", wy0, mx, my, b.h2d);
        ddt0 = b.uw_dt0.sync(e, "ww_wave.dt0", dt0, mx, my, b.h2d);
        dwxn = b.uw_wxn.sync(e, "ww_wave.wxn", wxn, mx, my, b.h2d);
        dwyn = b.uw_wyn.sync(e, "ww_wave.wyn", wyn, mx, my, b.h2d);
        ddtn = b.uw_dtn.sync(e, "ww_wave.dtn", dtn, mx, my, b.h2d);
        dua0 = b.uw_ua0.ensure_writable(e, "ww_wave.ua0", n);
        duai = b.uw_uai.ensure_writable(e, "ww_wave.uai", n);
        dud0 = b.uw_ud0.ensure_writable(e, "ww_wave.ud0", n);
        dudi = b.uw_udi.ensure_writable(e, "ww_wave.udi", n);
        das0 = b.uw_as0.ensure_writable(e, "ww_wave.as0", n);
        dasi = b.uw_asi.ensure_writable(e, "ww_wave.asi", n);
      } else {
        dua0 = b.uw_ua0.sync(e, "ww_wave.ua0", ua0, n, b.h2d);
        duai = b.uw_uai.sync(e, "ww_wave.uai", uai, n, b.h2d);
        dud0 = b.uw_ud0.sync(e, "ww_wave.ud0", ud0, n, b.h2d);
        dudi = b.uw_udi.sync(e, "ww_wave.udi", udi, n, b.h2d);
        das0 = b.uw_as0.sync(e, "ww_wave.as0", as0, n, b.h2d);
        dasi = b.uw_asi.sync(e, "ww_wave.asi", asi, n, b.h2d);
      }
      if (cur) {
        dcx = b.uw_cx.sync(e, "ww_wave.cx", cx, n, b.h2d);
        dcy = b.uw_cy.sync(e, "ww_wave.cy", cy, n, b.h2d);
      }
      auto dua = b.uw_ua.ensure(e, "ww_wave.ua", n);
      auto dud = b.uw_ud.ensure(e, "ww_wave.ud", n);
      auto das = b.uw_as.ensure(e, "ww_wave.as", n);
      auto du10 = b.uw_u10.ensure(e, "ww_wave.u10", n);
      auto du10d = b.uw_u10d.ensure(e, "ww_wave.u10d", n);

      ww::updt::w3uwnd<E>(e, first, dt0n, dt0t, cur, rwindc, dmap, dwx0, dwy0, ddt0, dwxn, dwyn,
                          ddtn, dcx, dcy, dua0, duai, dud0, dudi, das0, dasi, dua, dud, das, du10,
                          du10d);

      Real *p_ua0 = nullptr, *p_uai = nullptr, *p_ud0 = nullptr, *p_udi = nullptr,
           *p_as0 = nullptr, *p_asi = nullptr;
      if (first) {
        p_ua0 = stage_d2h<Real>(e, dua0, b.d2h);
        p_uai = stage_d2h<Real>(e, duai, b.d2h);
        p_ud0 = stage_d2h<Real>(e, dud0, b.d2h);
        p_udi = stage_d2h<Real>(e, dudi, b.d2h);
        p_as0 = stage_d2h<Real>(e, das0, b.d2h);
        p_asi = stage_d2h<Real>(e, dasi, b.d2h);
      }
      Real* p_ua = stage_d2h<Real>(e, dua, b.d2h);
      Real* p_ud = stage_d2h<Real>(e, dud, b.d2h);
      Real* p_as = stage_d2h<Real>(e, das, b.d2h);
      Real* p_u10 = stage_d2h<Real>(e, du10, b.d2h);
      Real* p_u10d = stage_d2h<Real>(e, du10d, b.d2h);
      e.fence("ww_wave.uwnd d2h");

      const size_t bytes = n * sizeof(Real);
      if (first) {
        std::memcpy(ua0, p_ua0, bytes); b.uw_ua0.update_from_host(ua0, n);
        std::memcpy(uai, p_uai, bytes); b.uw_uai.update_from_host(uai, n);
        std::memcpy(ud0, p_ud0, bytes); b.uw_ud0.update_from_host(ud0, n);
        std::memcpy(udi, p_udi, bytes); b.uw_udi.update_from_host(udi, n);
        std::memcpy(as0, p_as0, bytes); b.uw_as0.update_from_host(as0, n);
        std::memcpy(asi, p_asi, bytes); b.uw_asi.update_from_host(asi, n);
      }
      std::memcpy(ua, p_ua, bytes);
      std::memcpy(ud, p_ud, bytes);
      std::memcpy(as, p_as, bytes);
      std::memcpy(u10, p_u10, bytes);
      std::memcpy(u10d, p_u10d, bytes);
    }
    return int{WW_KOKKOS_OK};
  });
}

// ww_wave_utrn: W3UTRN(TRNX, TRNY) under IC0, w3updtmd.F90.
// | C             | Fortran                     | Type         | Intent | Shape        |
// | nx, ny, nsea  | NX, NY, NSEA                | int          | in     |              |
// | msea          | SIZE(MAPSF,1)               | int          | in     |              |
// | trflag        | TRFLAG                      | int          | in     |              |
// | fice0, ficen, ficel, ffacberg | same names  | float        | in     |              |
// | flagll        | FLAGLL                      | int 0/1      | in     |              |
// | trnx, trny    | TRNX(NY*NX), TRNY(NY*NX)    | const float* | in     | NY*NX; trny[-1] read as the Fortran's TRNY(0) |
// | mapsf         | MAPSF(MSEA,3)               | const int*   | in     | msea x 3     |
// | mapsta        | MAPSTA(NY,NX)               | const int*   | in     | NY x NX      |
// | hpfac, hqfac  | HPFAC(NY,NX), HQFAC(NY,NX)  | const float* | in     | NY x NX      |
// | ice           | ICE(0:NSEA)                 | const float* | in     | NSEA+1       |
// | berg          | BERG(NSEA)                  | const float* | in     | NSEA         |
// | atrnx, atrny  | ATRNX(NY*NX,-1:1), ATRNY    | float*       | out    | NY*NX x 3    |
int ww_wave_utrn(int nx, int ny, int nsea, int msea, int trflag, float fice0, float ficen,
                 float ficel, float ffacberg, int flagll, const float* trnx, const float* trny,
                 const int* mapsf, const int* mapsta, const float* hpfac, const float* hqfac,
                 const float* ice, const float* berg, float* atrnx, float* atrny) {
  if (nx < 1 || ny < 1 || nsea < 0 || msea < nsea || !trnx || !trny || !mapsf || !mapsta ||
      !hpfac || !hqfac || !ice || !berg || !atrnx || !atrny)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "ww_wave_utrn: bad sizes or null pointer");
  return run(UTRN, [&](const auto& e) {
    using E = std::decay_t<decltype(e)>;
    using M = typename E::memory_space;
    const size_t nc = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    const size_t ms = static_cast<size_t>(msea);
    const size_t my = static_cast<size_t>(ny);
    const size_t mx = static_cast<size_t>(nx);
    const size_t n_ice = static_cast<size_t>(nsea) + 1;
    const size_t n_berg = static_cast<size_t>(nsea > 0 ? nsea : 1);
    ww::updt::UtrnScalars s;
    s.nx = nx;
    s.ny = ny;
    s.nsea = nsea;
    s.trflag = trflag;
    s.fice0 = fice0;
    s.ficen = ficen;
    s.ficel = ficel;
    s.ffacberg = ffacberg;
    s.flagll = flagll != 0;
    const bool bound_mode = (trflag == 1 || trflag == 3 || trflag == 5);
    if (bound_mode) {
      for (int isea = 0; isea < nsea; ++isea) {
        if (mapsf[static_cast<size_t>(2) * ms + static_cast<size_t>(isea)] == 1) {
          s.trny_before = trny[-1];  // the Fortran's TRNY(0), w3updtmd.F90:2954
          break;
        }
      }
    }
    const bool need_sea_trn = (trflag != 0 && nsea > 0);
    const bool need_mapsta = (need_sea_trn && !bound_mode);
    const bool need_ice =
        (trflag >= 3 && (ficen - fice0) >= ww::updt::utrn_detail::kFiceTol);
    const bool need_ice_sea = (need_ice && nsea > 0);

    if constexpr (kInPlace<E>) {
      ww::updt::UtrnViews<M> v;
      v.trnx = Unmanaged1M<const Real, M>(trnx, nc);
      v.trny = Unmanaged1M<const Real, M>(trny, nc);
      v.ice = Unmanaged1M<const Real, M>(ice, n_ice);
      v.berg = Unmanaged1M<const Real, M>(berg, n_berg);
      v.mapsf = Unmanaged2M<const int, M>(mapsf, ms, 3);
      v.mapsta = Unmanaged2M<const int, M>(mapsta, my, mx);
      v.hpfac = Unmanaged2M<const Real, M>(hpfac, my, mx);
      v.hqfac = Unmanaged2M<const Real, M>(hqfac, my, mx);
      v.atrnx = Unmanaged2M<Real, M>(atrnx, nc, 3);
      v.atrny = Unmanaged2M<Real, M>(atrny, nc, 3);
      if (need_ice) {
        std::lock_guard<std::mutex> lock(g_buf_mutex);
        auto& b = wave_buffers<M>();
        v.trix = b.ut_trix.ensure(e, "ww_wave.trix", nc);
        v.triy = b.ut_triy.ensure(e, "ww_wave.triy", nc);
        ww::updt::w3utrn<E>(e, s, v);
      } else {
        ww::updt::w3utrn<E>(e, s, v);
      }
    } else {
      std::lock_guard<std::mutex> lock(g_buf_mutex);
      auto& b = wave_buffers<M>();
      size_t h2d_bytes = 0;
      if (need_sea_trn) {
        h2d_bytes += b.ut_trnx.h2d_bytes(trnx, nc) + b.ut_trny.h2d_bytes(trny, nc) +
                     b.ut_mapsf.h2d_bytes(mapsf, ms, 3);
      }
      if (need_mapsta) h2d_bytes += b.ut_mapsta.h2d_bytes(mapsta, my, mx);
      if (need_ice_sea) {
        h2d_bytes += b.ut_hpfac.h2d_bytes(hpfac, my, mx) + b.ut_hqfac.h2d_bytes(hqfac, my, mx) +
                     b.ut_ice.h2d_bytes(ice, n_ice) + b.ut_berg.h2d_bytes(berg, n_berg);
      }
      b.h2d.begin(e, h2d_bytes);
      b.d2h.begin(e, 2 * align64(nc * 3 * sizeof(Real)));

      ww::updt::UtrnViews<M> v;
      if (need_sea_trn) {
        v.trnx = b.ut_trnx.sync(e, "ww_wave.trnx", trnx, nc, b.h2d);
        v.trny = b.ut_trny.sync(e, "ww_wave.trny", trny, nc, b.h2d);
        v.mapsf = b.ut_mapsf.sync(e, "ww_wave.mapsf", mapsf, ms, 3, b.h2d);
      }
      if (need_mapsta) v.mapsta = b.ut_mapsta.sync(e, "ww_wave.mapsta", mapsta, my, mx, b.h2d);
      if (need_ice_sea) {
        v.hpfac = b.ut_hpfac.sync(e, "ww_wave.hpfac", hpfac, my, mx, b.h2d);
        v.hqfac = b.ut_hqfac.sync(e, "ww_wave.hqfac", hqfac, my, mx, b.h2d);
        v.ice = b.ut_ice.sync(e, "ww_wave.ice", ice, n_ice, b.h2d);
        v.berg = b.ut_berg.sync(e, "ww_wave.berg", berg, n_berg, b.h2d);
      }
      v.atrnx = b.ut_atrnx.ensure(e, "ww_wave.atrnx", nc, 3);
      v.atrny = b.ut_atrny.ensure(e, "ww_wave.atrny", nc, 3);
      if (need_ice) {
        v.trix = b.ut_trix.ensure(e, "ww_wave.trix", nc);
        v.triy = b.ut_triy.ensure(e, "ww_wave.triy", nc);
      }
      ww::updt::w3utrn<E>(e, s, v);
      Real* p_ax = stage_d2h<Real>(e, v.atrnx, b.d2h);
      Real* p_ay = stage_d2h<Real>(e, v.atrny, b.d2h);
      e.fence("ww_wave.utrn d2h");
      const size_t bytes = nc * 3 * sizeof(Real);
      std::memcpy(atrnx, p_ax, bytes);
      std::memcpy(atrny, p_ay, bytes);
    }
    return int{WW_KOKKOS_OK};
  });
}

// ww_wave_dzxy: W3DZXY(ZZ, ZUNIT, DZZDX, DZZDY), w3updtmd.F90; ZUNIT is read only by W3_T.
// | C            | Fortran                      | Type         | Intent | Shape   |
// | nsea, nx, ny | NSEA, NX, NY                 | int          | in     |         |
// | zz           | ZZ(NSEA)                     | const float* | in     | NSEA    |
// | mapsta, mapfs| MAPSTA(NY,NX), MAPFS(NY,NX)  | const int*   | in     | NY x NX |
// | dpdx..dqdy   | DPDX, DPDY, DQDX, DQDY       | const float* | in     | NY x NX |
// | flagll       | FLAGLL                       | int 0/1      | in     |         |
// | iclose       | ICLOSE                       | int          | in     |         |
// | dzzdx, dzzdy | DZZDX(NY,NX), DZZDY(NY,NX)   | float*       | out    | NY x NX |
int ww_wave_dzxy(int nsea, int nx, int ny, const float* zz, const int* mapsta, const int* mapfs,
                 const float* dpdx, const float* dpdy, const float* dqdx, const float* dqdy,
                 int flagll, int iclose, float* dzzdx, float* dzzdy) {
  if (nsea < 1 || nx < 1 || ny < 1 || !zz || !mapsta || !mapfs || !dpdx || !dpdy || !dqdx ||
      !dqdy || !dzzdx || !dzzdy)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "ww_wave_dzxy: bad sizes or null pointer");
  return run(DZXY, [&](const auto& e) {
    using E = std::decay_t<decltype(e)>;
    const size_t n = static_cast<size_t>(nsea);
    const size_t my = static_cast<size_t>(ny);
    const size_t mx = static_cast<size_t>(nx);
    if constexpr (kInPlace<E>) {
      ww::updt::w3dzxy<E>(
          e, Unmanaged1E<const Real, E>(zz, n), Unmanaged2E<const int, E>(mapsta, my, mx),
          Unmanaged2E<const int, E>(mapfs, my, mx), Unmanaged2E<const Real, E>(dpdx, my, mx),
          Unmanaged2E<const Real, E>(dpdy, my, mx), Unmanaged2E<const Real, E>(dqdx, my, mx),
          Unmanaged2E<const Real, E>(dqdy, my, mx), flagll != 0, iclose,
          Unmanaged2E<Real, E>(dzzdx, my, mx), Unmanaged2E<Real, E>(dzzdy, my, mx));
      e.fence("ww_wave.dzxy");
    } else {
      using M = typename E::memory_space;
      std::lock_guard<std::mutex> lock(g_buf_mutex);
      auto& b = wave_buffers<M>();
      const size_t h2d_bytes = b.dz_zz.h2d_bytes(zz, n) + b.dz_mapsta.h2d_bytes(mapsta, my, mx) +
                               b.dz_mapfs.h2d_bytes(mapfs, my, mx) +
                               b.dz_dpdx.h2d_bytes(dpdx, my, mx) +
                               b.dz_dpdy.h2d_bytes(dpdy, my, mx) +
                               b.dz_dqdx.h2d_bytes(dqdx, my, mx) +
                               b.dz_dqdy.h2d_bytes(dqdy, my, mx);
      b.h2d.begin(e, h2d_bytes);
      b.d2h.begin(e, 2 * align64(my * mx * sizeof(Real)));

      auto dzz = b.dz_zz.sync(e, "ww_wave.zz", zz, n, b.h2d);
      auto dsta = b.dz_mapsta.sync(e, "ww_wave.mapsta", mapsta, my, mx, b.h2d);
      auto dfs = b.dz_mapfs.sync(e, "ww_wave.mapfs", mapfs, my, mx, b.h2d);
      auto dpx = b.dz_dpdx.sync(e, "ww_wave.dpdx", dpdx, my, mx, b.h2d);
      auto dpy = b.dz_dpdy.sync(e, "ww_wave.dpdy", dpdy, my, mx, b.h2d);
      auto dqx = b.dz_dqdx.sync(e, "ww_wave.dqdx", dqdx, my, mx, b.h2d);
      auto dqy = b.dz_dqdy.sync(e, "ww_wave.dqdy", dqdy, my, mx, b.h2d);
      auto gx = b.dz_gx.ensure(e, "ww_wave.dzzdx", my, mx);
      auto gy = b.dz_gy.ensure(e, "ww_wave.dzzdy", my, mx);
      ww::updt::w3dzxy<E>(e, dzz, dsta, dfs, dpx, dpy, dqx, dqy, flagll != 0, iclose, gx, gy);
      Real* p_gx = stage_d2h<Real>(e, gx, b.d2h);
      Real* p_gy = stage_d2h<Real>(e, gy, b.d2h);
      e.fence("ww_wave.dzxy d2h");
      const size_t bytes = my * mx * sizeof(Real);
      std::memcpy(dzzdx, p_gx, bytes);
      std::memcpy(dzzdy, p_gy, bytes);
    }
    return int{WW_KOKKOS_OK};
  });
}

// ww_wave_map3: W3MAP3 (w3pro3md.F90), GTYPE < 3 only (the caller keeps the Fortran
// otherwise, where MAPCXY may not be allocated).
// | C              | Fortran                     | Type       | Intent | Shape         |
// | nx, ny, nsea   | NX, NY, NSEA                | int        | in     |               |
// | msea           | SIZE(MAPSF,1)               | int        | in     |               |
// | nk, nth, gtype | NK, NTH, GTYPE              | int        | in     |               |
// | mapsta         | MAPSTA(NY,NX)               | const int* | in     | NY*NX         |
// | mapsf          | MAPSF(MSEA,3)               | const int* | in     | msea x 3      |
// | mapx2, mapy2, mapaxy | same names (W3ADATMD) | int*       | inout  | NY*NX         |
// | mapcxy         | MAPCXY(NSEA)                | int*       | inout  | NSEA          |
// | mapth2         | MAPTH2((NK+2)*NTH)          | int*       | inout  | (NK+2)*NTH    |
// | mapwn2         | MAPWN2(NSPEC+NTH)           | int*       | inout  | NK*NTH+NTH    |
// | counts         | NMX0..NMX2, NMY0..NMY2, NACT, NCENT | int* | out | 8             |
int ww_wave_map3(int nx, int ny, int nsea, int msea, int nk, int nth, int gtype, const int* mapsta,
                 const int* mapsf, int* mapx2, int* mapy2, int* mapaxy, int* mapcxy, int* mapth2,
                 int* mapwn2, int* counts) {
  if (nx < 1 || ny < 1 || nsea < 1 || msea < nsea || nk < 1 || nth < 1 || gtype < 1 ||
      gtype >= 3 || !mapsta || !mapsf || !mapx2 || !mapy2 || !mapaxy || !mapcxy || !mapth2 ||
      !mapwn2 || !counts)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "ww_wave_map3: bad sizes, GTYPE >= 3 or null pointer");
  return run(MAP3, [&](const auto& e) {
    using E = std::decay_t<decltype(e)>;
    using M = typename E::memory_space;
    const size_t nc = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    const size_t ms = static_cast<size_t>(msea);
    const size_t ns = static_cast<size_t>(nsea);
    const size_t nth2 = static_cast<size_t>(nk + 2) * static_cast<size_t>(nth);
    const size_t nwn2 = static_cast<size_t>(nk) * static_cast<size_t>(nth) + static_cast<size_t>(nth);
    ww::prop::Map3Scalars s;
    s.nx = nx;
    s.ny = ny;
    s.nsea = nsea;
    s.nk = nk;
    s.nth = nth;
    s.gtype = gtype;
    ww::prop::Map3Counts c;
    if constexpr (kInPlace<E>) {
      int counts_buf[ww::prop::kMap3NCounts] = {};
      ww::prop::Map3Views<M> v;
      v.mapsta = Unmanaged1M<const int, M>(mapsta, nc);
      v.mapsf = Unmanaged2M<const int, M>(mapsf, ms, 3);
      v.mapx2 = Unmanaged1M<int, M>(mapx2, nc);
      v.mapy2 = Unmanaged1M<int, M>(mapy2, nc);
      v.mapaxy = Unmanaged1M<int, M>(mapaxy, nc);
      v.mapcxy = Unmanaged1M<int, M>(mapcxy, ns);
      v.mapth2 = Unmanaged1M<int, M>(mapth2, nth2);
      v.mapwn2 = Unmanaged1M<int, M>(mapwn2, nwn2);
      v.counts = Unmanaged1M<int, M>(counts_buf, ww::prop::kMap3NCounts);
      ww::prop::w3map3<E>(e, s, v, c);
    } else {
      std::lock_guard<std::mutex> lock(g_buf_mutex);
      auto& b = wave_buffers<M>();
      const size_t h2d_bytes = b.m3_mapsta.h2d_bytes(mapsta, nc) +
                               b.m3_mapsf.h2d_bytes(mapsf, ms, 3) +
                               b.m3_mapx2.h2d_bytes(mapx2, nc) +
                               b.m3_mapy2.h2d_bytes(mapy2, nc) +
                               b.m3_mapaxy.h2d_bytes(mapaxy, nc) +
                               b.m3_mapth2.h2d_bytes(mapth2, nth2) +
                               b.m3_mapwn2.h2d_bytes(mapwn2, nwn2);
      const size_t d2h_bytes = 3 * align64(nc * sizeof(int)) + align64(ns * sizeof(int)) +
                               align64(nth2 * sizeof(int)) + align64(nwn2 * sizeof(int));
      b.h2d.begin(e, h2d_bytes);
      b.d2h.begin(e, d2h_bytes);

      ww::prop::Map3Views<M> v;
      v.mapsta = b.m3_mapsta.sync(e, "ww_wave.mapsta", mapsta, nc, b.h2d);
      v.mapsf = b.m3_mapsf.sync(e, "ww_wave.mapsf", mapsf, ms, 3, b.h2d);
      auto dx2 = b.m3_mapx2.sync(e, "ww_wave.mapx2", mapx2, nc, b.h2d);
      auto dy2 = b.m3_mapy2.sync(e, "ww_wave.mapy2", mapy2, nc, b.h2d);
      auto daxy = b.m3_mapaxy.sync(e, "ww_wave.mapaxy", mapaxy, nc, b.h2d);
      // w3map3_mapcxy zeroes all elements of mapcxy unconditionally (prop_map3.hpp:215).
      auto dcxy = b.m3_mapcxy.ensure(e, "ww_wave.mapcxy", ns);
      auto dth2 = b.m3_mapth2.sync(e, "ww_wave.mapth2", mapth2, nth2, b.h2d);
      auto dwn2 = b.m3_mapwn2.sync(e, "ww_wave.mapwn2", mapwn2, nwn2, b.h2d);
      v.mapx2 = dx2;
      v.mapy2 = dy2;
      v.mapaxy = daxy;
      v.mapcxy = dcxy;
      v.mapth2 = dth2;
      v.mapwn2 = dwn2;
      v.counts = b.m3_counts.ensure(e, "ww_wave.counts", ww::prop::kMap3NCounts);
      b.m3_mapx2.invalidate();
      b.m3_mapy2.invalidate();
      b.m3_mapaxy.invalidate();
      b.m3_mapth2.invalidate();
      b.m3_mapwn2.invalidate();
      ww::prop::w3map3<E>(e, s, v, c);

      int* p_x2 = stage_d2h<int>(e, dx2, b.d2h);
      int* p_y2 = stage_d2h<int>(e, dy2, b.d2h);
      int* p_axy = stage_d2h<int>(e, daxy, b.d2h);
      int* p_cxy = stage_d2h<int>(e, dcxy, b.d2h);
      int* p_th2 = stage_d2h<int>(e, dth2, b.d2h);
      int* p_wn2 = stage_d2h<int>(e, dwn2, b.d2h);
      e.fence("ww_wave.map3 d2h");

      std::memcpy(mapx2, p_x2, nc * sizeof(int)); b.m3_mapx2.update_from_host(mapx2, nc);
      std::memcpy(mapy2, p_y2, nc * sizeof(int)); b.m3_mapy2.update_from_host(mapy2, nc);
      std::memcpy(mapaxy, p_axy, nc * sizeof(int)); b.m3_mapaxy.update_from_host(mapaxy, nc);
      std::memcpy(mapcxy, p_cxy, ns * sizeof(int));
      std::memcpy(mapth2, p_th2, nth2 * sizeof(int)); b.m3_mapth2.update_from_host(mapth2, nth2);
      std::memcpy(mapwn2, p_wn2, nwn2 * sizeof(int)); b.m3_mapwn2.update_from_host(mapwn2, nwn2);
    }
    counts[0] = c.nmx0;
    counts[1] = c.nmx1;
    counts[2] = c.nmx2;
    counts[3] = c.nmy0;
    counts[4] = c.nmy1;
    counts[5] = c.nmy2;
    counts[6] = c.nact;
    counts[7] = c.ncent;
    return int{WW_KOKKOS_OK};
  });
}

// ww_wave_mapt: W3MAPT (w3pro3md.F90).
// | C            | Fortran                    | Type         | Intent | Shape     |
// | nsea, msea   | NSEA, SIZE(MAPSF,1)        | int          | in     |           |
// | ncell        | NY*NX                      | int          | in     |           |
// | mapsf        | MAPSF(MSEA,3)              | const int*   | in     | msea x 3  |
// | atrnx, atrny | ATRNX(NY*NX,-1:1), ATRNY   | const float* | in     | ncell x 3 |
// | maptrn       | MAPTRN(NY*NX), LOGICAL as 0/1 | int*      | inout  | ncell     |
int ww_wave_mapt(int nsea, int msea, int ncell, const int* mapsf, const float* atrnx,
                 const float* atrny, int* maptrn) {
  if (nsea < 0 || msea < nsea || ncell < 1 || !mapsf || !atrnx || !atrny || !maptrn)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "ww_wave_mapt: bad sizes or null pointer");
  return run(MAPT, [&](const auto& e) {
    using E = std::decay_t<decltype(e)>;
    using M = typename E::memory_space;
    const size_t nc = static_cast<size_t>(ncell);
    const size_t ms = static_cast<size_t>(msea);
    if constexpr (kInPlace<E>) {
      ww::prop::w3mapt<E>(e, nsea, Unmanaged2M<const int, M>(mapsf, ms, 3),
                          Unmanaged2M<const Real, M>(atrnx, nc, 3),
                          Unmanaged2M<const Real, M>(atrny, nc, 3),
                          Unmanaged1M<int, M>(maptrn, nc));
    } else {
      if (nsea == 0) return int{WW_KOKKOS_OK};
      std::lock_guard<std::mutex> lock(g_buf_mutex);
      auto& b = wave_buffers<M>();
      const size_t h2d_bytes = b.mt_mapsf.h2d_bytes(mapsf, ms, 3) +
                               b.mt_atrnx.h2d_bytes(atrnx, nc, 3) +
                               b.mt_atrny.h2d_bytes(atrny, nc, 3) +
                               b.mt_maptrn.h2d_bytes(maptrn, nc);
      b.h2d.begin(e, h2d_bytes);
      b.d2h.begin(e, align64(nc * sizeof(int)));

      auto dmap = b.mt_mapsf.sync(e, "ww_wave.mapsf", mapsf, ms, 3, b.h2d);
      auto dax = b.mt_atrnx.sync(e, "ww_wave.atrnx", atrnx, nc, 3, b.h2d);
      auto day = b.mt_atrny.sync(e, "ww_wave.atrny", atrny, nc, 3, b.h2d);
      auto dtr = b.mt_maptrn.sync(e, "ww_wave.maptrn", maptrn, nc, b.h2d);
      b.mt_maptrn.invalidate();
      ww::prop::w3mapt<E>(e, nsea, dmap, dax, day, dtr);
      int* p_tr = stage_d2h<int>(e, dtr, b.d2h);
      e.fence("ww_wave.mapt d2h");
      std::memcpy(maptrn, p_tr, nc * sizeof(int));
      b.mt_maptrn.update_from_host(maptrn, nc);
    }
    return int{WW_KOKKOS_OK};
  });
}

// ww_wave_distab: DISTAB (w3dispmd.F90), the W3DISPMD tables.
// | C       | Fortran             | Type   | Intent | Shape   |
// | nar1d   | NAR1D               | int    | in     | 121     |
// | ewn1    | EWN1(0:NAR1D)       | float* | inout  | NAR1D+1, in: the Fortran's table, compared |
// | ecg1    | ECG1(0:NAR1D)       | float* | inout  | NAR1D+1 |
// | n1max   | N1MAX               | int*   | inout  | 1       |
// | dsie    | DSIE                | float* | inout  | 1       |
int ww_wave_distab(int nar1d, float* ewn1, float* ecg1, int* n1max, float* dsie) {
  if (nar1d != ww::disp::kNar1d || !ewn1 || !ecg1 || !n1max || !dsie)
    return fail(WW_KOKKOS_ERR_BAD_SHAPE, "ww_wave_distab: NAR1D differs from the port's 121");
  return run(DISTAB, [&](const auto& e) {
    using E = std::decay_t<decltype(e)>;
    using M = typename E::memory_space;
    constexpr size_t n = static_cast<size_t>(ww::disp::kNar1d) + 1;
    // The caller's arrays hold the Fortran DISTAB's tables (W3IOGR ran it first):
    // count the values the Kokkos tables change, as the ST4 and FLX table rebuilds do.
    Real fw[n], fc[n];
    std::memcpy(fw, ewn1, n * sizeof(Real));
    std::memcpy(fc, ecg1, n * sizeof(Real));
    ww::disp::DistabScalars s{};
    if constexpr (kInPlace<E>) {
      Kokkos::View<Real*, M, Kokkos::MemoryTraits<Kokkos::Unmanaged>> dw(ewn1, n);
      Kokkos::View<Real*, M, Kokkos::MemoryTraits<Kokkos::Unmanaged>> dc(ecg1, n);
      s = ww::disp::distab<E>(e, dw, dc);
    } else {
      std::lock_guard<std::mutex> lock(g_buf_mutex);
      auto& b = wave_buffers<M>();
      b.d2h.begin(e, 2 * align64(n * sizeof(Real)));
      auto dw = b.dt_ewn1.ensure(e, "ww_wave.ewn1", n);
      auto dc = b.dt_ecg1.ensure(e, "ww_wave.ecg1", n);
      s = ww::disp::distab<E>(e, dw, dc);
      Real* p_w = stage_d2h<Real>(e, dw, b.d2h);
      Real* p_c = stage_d2h<Real>(e, dc, b.d2h);
      e.fence("ww_wave.distab d2h");
      std::memcpy(ewn1, p_w, n * sizeof(Real));
      std::memcpy(ecg1, p_c, n * sizeof(Real));
    }
    long long diff = 0;
    for (size_t i = 0; i < n; ++i) {
      if (std::memcmp(&fw[i], &ewn1[i], sizeof(Real)) != 0) ++diff;
      if (std::memcmp(&fc[i], &ecg1[i], sizeof(Real)) != 0) ++diff;
    }
    if (std::memcmp(&s.dsie, dsie, sizeof(Real)) != 0) ++diff;
    if (s.n1max != *n1max) ++diff;
    std::fprintf(stderr,
                 "ww_kokkos: DISTAB tables rebuilt in C++: %lld of EWN1, ECG1(0:%d), DSIE, N1MAX "
                 "differ from the Fortran's\n",
                 diff, nar1d);
    *n1max = s.n1max;
    *dsie = s.dsie;
    return int{WW_KOKKOS_OK};
  });
}

}  // extern "C"
