// kokkos/src/fortran_iface/srce_shim.cpp
// The bind(C) shim of W3SRCE: the C ABI of ww_kokkos_c.hpp ("W3SRCE") over the
// team kernel of ww_kokkos/srce_kernel.hpp. Marshalling only.
//
// The rules are snl1_shim.cpp's and st4_shim.cpp's: one context per WW3 grid;
// nothing throws across the boundary; Views die inside Kokkos::finalize; inside
// an OpenMP parallel region (W3WAVE's source-term loop under W3_OMPG) the kernel
// runs on Kokkos::Serial. Phase 1 copies one point in, runs, copies it out, and
// the caller serialises the calls (!$OMP CRITICAL (WW_KOKKOS_SRCE)). The kernel
// reads the W3SNL1 and ST4 tables of the same grid (shim_state.hpp). The batched
// entry on the resident VA keeps its per-step inputs on the device and copies one
// only when its bits change (ww_srce_batch_va, WFIP-0005 unit 4); with
// WW_KOKKOS_SRCE_COUNT=1 it counts those copies, and on a host backend what a
// device would copy.
// SPDX-License-Identifier: MIT

#include "fortran_iface/ww_kokkos_c.hpp"
#include "fortran_iface/resident_c.hpp"
#include "fortran_iface/shim_state.hpp"
#include "fortran_iface/timers.hpp"

#include <Kokkos_Core.hpp>

#include <type_traits>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <cstring>
#include <exception>
#include <map>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "ww_kokkos/real.hpp"
#include "ww_kokkos/resident_state.hpp"
#include "ww_kokkos/snl1_team.hpp"
#include "ww_kokkos/srce_fld2.hpp"
#include "ww_kokkos/srce_kernel.hpp"
#include "ww_kokkos/srce_params.hpp"
#include "ww_kokkos/srce_ref1.hpp"

#if defined(WW_SRCE_SERIAL_NESTED)
#include <omp.h>
#endif

namespace ww::srce {
namespace {
#if defined(WW_NATIVE_CUDA_PROP)
#include "../../cuda/generated/K_srce.cu"
#endif

using DeviceSpace = st4::DeviceSpace;
using DevReal1D = Kokkos::View<Real*, DeviceSpace>;
using DevInt1D = Kokkos::View<int*, DeviceSpace>;
using DevDouble1D = Kokkos::View<Db1Real*, DeviceSpace>;
using DevInt8_1D = Kokkos::View<std::int8_t*, DeviceSpace>;
#if defined(KOKKOS_ENABLE_CUDA)
using PinnedReal1D = Kokkos::View<Real*, Kokkos::CudaHostPinnedSpace>;
using PinnedInt1D = Kokkos::View<int*, Kokkos::CudaHostPinnedSpace>;
#endif

/// The per-step inputs of ww_srce_batch_va, in the order run_batch stages them (WFIP-0005
/// unit 4). PSC, WC, TB, TI are inout: the kernel writes them, and they are copied back.
enum BatchIn {
  kInJsea, kInWn1, kInCg1, kInPin, kInPsc, kInWc, kInTb, kInTi,
  kInRef1, kInIobpd, kInIc4, kInBt4In, kInBedform, kInIc1, kNumIn
};
constexpr const char* kInName[kNumIn] = {
    "BJSEA", "BWN1", "BCG1", "BPIN", "BPSC", "BWC", "BTB", "BTI",
    "BREF1", "BIOBPD", "BIC4", "BBT4", "BBEDF", "BIC1"};

/// The bits of one input as its device buffer holds them: what was last copied in, or for an
/// inout input what was last copied back.
struct Shadow {
  bool valid = false;
  std::vector<unsigned char> bytes;
};

struct GridCtx {
  Params p{};
  Ref1Params ref1{};
  Ic4Params ic4{};
  Real sig0 = 0, sig_nkp1 = 0;
  Bt4Params bt4{};
  DevReal1D bt4_fwtable, bt4_erftable;
  Is1Params is1{};
  DevReal1D b_ic4, b_bt4_in, b_bedform, b_ic1;
  DevReal1D sig, dden, ecos, esin;
  DevReal1D sig_ref1;
  DevInt1D mapwn;
  DevReal1D spec, wn1, cg1, whitecap, taubbl, tauice, rw;
  DevInt1D iw;
  DevDouble1D dw;
  Kokkos::View<PointScalars*, DeviceSpace> scal;
  Kokkos::View<State*, DeviceSpace> state;
  int work_reals = -1, work_ints = -1;
  // ww_srce_batch: the same arrays for batch_cap points, point index slowest; b_spec only
  // for ww_srce_batch (ww_srce_batch_va reads the spectra in the resident VA through b_jsea).
  int batch_cap = 0, spec_cap = 0;
  DevReal1D b_spec, b_wn1, b_cg1, b_pin, b_psc, b_whitecap, b_taubbl, b_tauice, b_rw;
  DevInt1D b_shave, b_iw, b_jsea;
  Kokkos::View<ww_srce_ref1_point*, DeviceSpace> b_ref1;
  DevInt8_1D b_iobpd;
  DevDouble1D b_dw;
  Kokkos::View<PointScalars*, DeviceSpace> b_scal;
  Kokkos::View<State*, DeviceSpace> b_state;
#if defined(KOKKOS_ENABLE_CUDA)
  // Persistent pinned host staging buffers for async D2H DMA on CUDA (WW3's Fortran output
  // arrays are pageable, so direct deep_copy(ex, HostUnmanaged, dev) blocks per array).
  PinnedReal1D h_spec, h_psc, h_whitecap, h_taubbl, h_tauice, h_bedform;
  PinnedInt1D h_shave;
#endif
  // ww_srce_batch_va, a step in one launch: the bits each b_* input buffer holds (BatchIn).
  // Invalidated when the buffers are reallocated or another path writes them.
  std::array<Shadow, kNumIn> shadow;
};

// Never destroyed: ww_kokkos_finalize runs from atexit, after the static destructors of
// objects built later, so a static map would be gone when its finalize hook clears it.
std::map<int, GridCtx>& grids() {
  static auto* m = new std::map<int, GridCtx>();
  return *m;
}

std::atomic<int> g_last_error{WW_KOKKOS_OK};
std::atomic<long long> g_count{0}, g_ic4_points{0}, g_ic1_points{0};
struct Ic4InputError {};
struct Ic1InputError {};
std::atomic<long long> g_batch_calls{0}, g_batch_launches{0}, g_batch_points{0};
// ww_srce_batch_va's per-step inputs (BatchIn): copies to the device and their bytes, inputs
// whose bits had not changed and were not copied, and the copies back of the inout ones. On a
// backend that reads host memory nothing is copied; with WW_KOKKOS_SRCE_COUNT=1 the same
// comparison runs there and these say what a device would have copied (g_in_projected).
std::array<std::atomic<long long>, kNumIn> g_in_copies{}, g_in_copy_bytes{}, g_in_same{},
    g_in_same_bytes{};
std::atomic<long long> g_out_copies{0}, g_out_bytes{0};
std::atomic<bool> g_in_projected{false};
bool g_hook_pushed = false;

void set_error(int code, const char* what) {
  g_last_error.store(code, std::memory_order_relaxed);
  std::fprintf(stderr, "ww_kokkos: %s (code %d)\n", what, code);
}
void ok() { g_last_error.store(WW_KOKKOS_OK, std::memory_order_relaxed); }
void release() { grids().clear(); }

bool env_is_one(const char* name) {
  const char* v = std::getenv(name);
  return v != nullptr && std::strcmp(v, "1") == 0;
}
struct Flags {
  bool srce, count, staged;
};
// WW_KOKKOS_SRCE_STAGED=1, a diagnostic read once: on a host backend ww_srce_batch_va stages its
// inputs into the batch buffers and skips unchanged ones, as on a device, instead of reading the
// caller's arrays in place, so the skip is exercised on the CPU (a wrong skip shows as stale
// inputs in the output).
const Flags& flags() {
  static const Flags f{(ww_kokkos_flag("WW_KOKKOS_SRCE") != 0), env_is_one("WW_KOKKOS_SRCE_COUNT"),
                       env_is_one("WW_KOKKOS_SRCE_STAGED")};
  return f;
}
/// The most points per team of the batched launch on a host backend: WW_KOKKOS_SRCE_LANES, 1 to
/// kSrceMaxLanes, read once; kSrceMaxLanes by default (the owner, 2026-10-18), 1 for one point
/// per team. A team of several points runs each point's statements as one point alone runs them
/// (w3srce_lanes), so the value changes which points share a team, never a bit (plan
/// 2026-10-18-005). A device keeps one point per team.
int srce_lanes() {
  static const int lanes = [] {
    int w = kSrceMaxLanes;
    if (const char* v = std::getenv("WW_KOKKOS_SRCE_LANES")) {
      char* end = nullptr;
      const long x = std::strtol(v, &end, 10);
      if (end != v && *end == '\0' && x >= 1 && x <= kSrceMaxLanes)
        w = static_cast<int>(x);
      else
        std::fprintf(stderr, "ww_kokkos: WW_KOKKOS_SRCE_LANES='%s' ignored, using %d\n", v, w);
    }
    return w;
  }();
  return lanes;
}

/// Default CUDA threads per W3SRCE team: 64 (2 warps/team; up to 8 teams/SM on sm_89 under
/// LaunchBounds<256, 2>). The logged RTX 4090 team-size sweep ran under high host load, so it does
/// not establish a speedup (docs/log/2026-12-05-cuda-srce-team-parallel.md). WW_KOKKOS_SRCE_TEAM_SIZE
/// accepts 1 to 1024, or 0 / AUTO for Kokkos::AUTO; unset or invalid uses this default. This changes
/// only how independent work is assigned within a team, never the order of operations within a
/// point.
constexpr int kSrceDeviceTeamSizeDefault = 64;

int srce_device_team_size() {
  static const int size = [] {
    const char* v = std::getenv("WW_KOKKOS_SRCE_TEAM_SIZE");
    if (v == nullptr) return kSrceDeviceTeamSizeDefault;
    if (std::strcmp(v, "AUTO") == 0 || std::strcmp(v, "auto") == 0) return 0;
    char* end = nullptr;
    const long x = std::strtol(v, &end, 10);
    if (end != v && *end == '\0' && x >= 0 && x <= 1024) return static_cast<int>(x);
    std::fprintf(stderr,
                 "ww_kokkos: WW_KOKKOS_SRCE_TEAM_SIZE='%s' ignored, using %d\n", v,
                 kSrceDeviceTeamSizeDefault);
    return kSrceDeviceTeamSizeDefault;
  }();
  return size;
}

template <class ExecSpace, class Policy>
Policy srce_policy(const ExecSpace& ex, int league_size) {
  if constexpr (Kokkos::SpaceAccessibility<ExecSpace, Kokkos::HostSpace>::accessible) {
    return Policy(ex, league_size, Kokkos::AUTO);
  } else {
    const int team_size = srce_device_team_size();
    return team_size == 0 ? Policy(ex, league_size, Kokkos::AUTO)
                          : Policy(ex, league_size, team_size);
  }
}

void print_count() {
  std::fprintf(stderr, "ww_kokkos: W3SRCE IC4 points: %lld\n", g_ic4_points.load());
  if (g_ic1_points.load() > 0)
    std::fprintf(stderr, "ww_kokkos: W3SRCE IC1 points: %lld\n", g_ic1_points.load());
  std::fprintf(stderr, "ww_kokkos: W3SRCE spectra computed: %lld\n", g_count.load());
  // One count per line, "<name>: <n>", the form scripts/ww3-gpu.sh prints.
  std::fprintf(stderr, "ww_kokkos: W3SRCE batched calls: %lld\n", g_batch_calls.load());
  std::fprintf(stderr, "ww_kokkos: W3SRCE batched launches: %lld\n", g_batch_launches.load());
  std::fprintf(stderr, "ww_kokkos: W3SRCE batched points: %lld\n", g_batch_points.load());
  std::fprintf(stderr, "ww_kokkos: W3SRCE batch points per team at most (WW_KOKKOS_SRCE_LANES): %d\n",
               Kokkos::SpaceAccessibility<Kokkos::DefaultExecutionSpace, Kokkos::HostSpace>::accessible
                   ? srce_lanes()
                   : 1);
  if constexpr (!Kokkos::SpaceAccessibility<Kokkos::DefaultExecutionSpace,
                                             Kokkos::HostSpace>::accessible) {
    const int team_size = srce_device_team_size();
    if (team_size == 0)
      std::fprintf(stderr, "ww_kokkos: W3SRCE CUDA team size: AUTO\n");
    else
      std::fprintf(stderr, "ww_kokkos: W3SRCE CUDA team size: %d\n", team_size);
  }
  long long nc = 0, bc = 0, ns = 0, bs = 0;
  for (int k = 0; k < kNumIn; ++k) {
    nc += g_in_copies[k].load();
    bc += g_in_copy_bytes[k].load();
    ns += g_in_same[k].load();
    bs += g_in_same_bytes[k].load();
  }
  if (nc + ns == 0) return;
  const char* how = g_in_projected.load() ? " (host backend: projected for a device, none made)"
                                           : "";
  std::fprintf(stderr, "ww_kokkos: W3SRCE batch input copies H2D%s: %lld\n", how, nc);
  std::fprintf(stderr, "ww_kokkos: W3SRCE batch input bytes H2D%s: %lld\n", how, bc);
  std::fprintf(stderr, "ww_kokkos: W3SRCE batch inputs unchanged, not copied: %lld\n", ns);
  std::fprintf(stderr, "ww_kokkos: W3SRCE batch input bytes unchanged, not copied: %lld\n", bs);
  std::fprintf(stderr, "ww_kokkos: W3SRCE batch output copies D2H%s: %lld\n", how,
               g_out_copies.load());
  std::fprintf(stderr, "ww_kokkos: W3SRCE batch output bytes D2H%s: %lld\n", how,
               g_out_bytes.load());
  for (int k = 0; k < kNumIn; ++k)
    std::fprintf(stderr, "ww_kokkos: W3SRCE batch input %s copied %lld (%lld B), unchanged %lld\n",
                 kInName[k], g_in_copies[k].load(), g_in_copy_bytes[k].load(), g_in_same[k].load());
}

// The default cap: a whole time step in one launch on a backend that reads host memory; 512 MiB
// on a device, enough for bench_small's 9 204 points (~450 MiB) to run in one launch per step
// (~0.16 s/step after team-parallel W3SRCE, well below a display watchdog) so the per-step input
// shadows stay valid across steps. The chunk size changes the launches, not the bits: each team
// computes its own point (PATCH.md section 19).
constexpr long long kBatchMibDefault =
    Kokkos::SpaceAccessibility<Kokkos::DefaultExecutionSpace, Kokkos::HostSpace>::accessible
        ? 1024
        : 512;

/// The batch buffers' cap in bytes: WW_KOKKOS_SRCE_BATCH_MIB, a positive
/// integer, else the default (a value that does not parse is reported once).
long long batch_cap_bytes() {
  static const long long cap = [] {
    long long mib = kBatchMibDefault;
    if (const char* v = std::getenv("WW_KOKKOS_SRCE_BATCH_MIB")) {
      char* end = nullptr;
      const long long x = std::strtoll(v, &end, 10);
      if (end != v && *end == '\0' && x > 0 && x <= (1LL << 30))
        mib = x;
      else
        std::fprintf(stderr, "ww_kokkos: WW_KOKKOS_SRCE_BATCH_MIB='%s' ignored, using %lld\n", v,
                     kBatchMibDefault);
    }
    return mib * 1024 * 1024;
  }();
  return cap;
}

/// Device bytes one point takes in the batch buffers: with its spectrum (ww_srce_batch), or
/// with its column index in the resident VA instead (ww_srce_batch_va).
long long batch_bytes_per_point(const GridCtx& g, bool spec) {
  const Params& p = g.p;
  const long long reals = (spec ? static_cast<long long>(p.nspec) : 0LL) + 2LL * p.nk +
                          WW_SRCE_NPIN + WW_SRCE_NPSC + 4 + 2 + 2 + g.work_reals;
  const long long ints = (spec ? 1LL : 2LL) + g.work_ints;
  return reals * static_cast<long long>(sizeof(Real)) + ints * static_cast<long long>(sizeof(int)) +
         static_cast<long long>(srce_work_doubles(p)) * static_cast<long long>(sizeof(double)) +
         static_cast<long long>(sizeof(PointScalars) + sizeof(State)) +
         (p.ref1 ? static_cast<long long>(sizeof(ww_srce_ref1_point)) + p.nth : 0LL) +
         (p.ic4 ? 7LL * sizeof(float) : 0LL) +
         (p.bt4 ? 5LL * sizeof(float) : 0LL) +
         (p.ic1 ? static_cast<long long>(sizeof(float)) : 0LL);
}

/// Grow the batch buffers of `g` to `n` points (b_spec only when `spec`); they never shrink.
void batch_reserve(GridCtx& g, int n, bool spec) {
  const Params& p = g.p;
  const size_t m = static_cast<size_t>(n);
  if (spec && n > g.spec_cap) {
    g.b_spec = DevReal1D("ww_srce.b_spec", m * p.nspec);
#if defined(KOKKOS_ENABLE_CUDA)
    g.h_spec = PinnedReal1D(Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_srce.h_spec"),
                            m * p.nspec);
#endif
    g.spec_cap = n;
  }
  if (n <= g.batch_cap) return;
  for (Shadow& s : g.shadow) s.valid = false;
  g.b_wn1 = DevReal1D("ww_srce.b_wn1", m * p.nk);
  g.b_cg1 = DevReal1D("ww_srce.b_cg1", m * p.nk);
  g.b_pin = DevReal1D("ww_srce.b_pin", m * WW_SRCE_NPIN);
  g.b_psc = DevReal1D("ww_srce.b_psc", m * WW_SRCE_NPSC);
  g.b_whitecap = DevReal1D("ww_srce.b_whitecap", m * 4);
  g.b_taubbl = DevReal1D("ww_srce.b_taubbl", m * 2);
  g.b_tauice = DevReal1D("ww_srce.b_tauice", m * 2);
  g.b_rw = DevReal1D("ww_srce.b_rw", m * g.work_reals);
  g.b_shave = DevInt1D("ww_srce.b_shave", m);
  g.b_iw = DevInt1D("ww_srce.b_iw", m * g.work_ints);
  g.b_jsea = DevInt1D("ww_srce.b_jsea", m);
  g.b_dw = DevDouble1D("ww_srce.b_dw", m * srce_work_doubles(p));
  g.b_scal = Kokkos::View<PointScalars*, DeviceSpace>("ww_srce.b_scal", m);
  g.b_state = Kokkos::View<State*, DeviceSpace>("ww_srce.b_state", m);
  if (p.ref1) {
    g.b_ref1 = decltype(g.b_ref1)("ww_srce.b_ref1", m);
    g.b_iobpd = DevInt8_1D("ww_srce.b_iobpd", m * p.nth);
  }
  if (p.ic4) g.b_ic4 = DevReal1D("ww_srce.b_ic4", m * 7);
  if (p.bt4) {
    g.b_bt4_in = DevReal1D("ww_srce.b_bt4_in", m * 2);
    g.b_bedform = DevReal1D("ww_srce.b_bedform", m * 3);
  }
  if (p.ic1) g.b_ic1 = DevReal1D("ww_srce.b_ic1", m);
#if defined(KOKKOS_ENABLE_CUDA)
  g.h_psc = PinnedReal1D(Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_srce.h_psc"),
                         m * WW_SRCE_NPSC);
  g.h_whitecap =
      PinnedReal1D(Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_srce.h_whitecap"), m * 4);
  g.h_taubbl =
      PinnedReal1D(Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_srce.h_taubbl"), m * 2);
  g.h_tauice =
      PinnedReal1D(Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_srce.h_tauice"), m * 2);
  g.h_shave = PinnedInt1D(Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_srce.h_shave"), m);
  if (p.bt4)
    g.h_bedform =
        PinnedReal1D(Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_srce.h_bedform"), m * 3);
#endif
  g.batch_cap = n;
}

#if defined(WW_SRCE_SERIAL_NESTED)
bool nested_in_openmp() { return omp_get_level() > 0; }
#endif

template <class V, class T>
V to_device(const char* name, const T* data, int n) {
  V d(name, n);
  Kokkos::View<const T*, Kokkos::HostSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>> h(data, n);
  Kokkos::deep_copy(d, h);
  return d;
}

template <class T>
using HostUnmanaged =
    Kokkos::View<T*, Kokkos::HostSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;

/// The W3FLD2 events of `n` points whose shave word carries Fld2Status << 1 above bit 0: print
/// what the Fortran PRINT* lines say, clear the bits, and make a bin count over the work array a
/// kernel error (the point's FLD2 result was not computed).
void report_fld2(int* shave, int n) {
  for (int i = 0; i < n; ++i) {
    const int st = shave[i] >> 1;
    if (st == 0) continue;
    shave[i] &= 1;
    if (st & ww::fld2::kStatusNoConverge)
      std::printf(" Attn: Stress not converged for windspeed (W3FLD2 on Kokkos)\n");
    if (st & ww::fld2::kStatusBulk)
      std::printf(" Attn: W3FLD2 failed, using bulk stress (on Kokkos)\n");
    if (st & ww::fld2::kStatusCapacity)
      set_error(WW_KOKKOS_ERR_KERNEL,
                "W3FLD2: the extended spectrum is longer than the work array (nkt_max)");
  }
}

/// One point on ExecSpace: stage in, the team kernel, stage out.
template <class ExecSpace>
void run(GridCtx& g, const st4::Params& q, const st4::Fields& f, const snl1::Config& nc,
         const snl1::Tables& nt, const snl1::RealView1D& nsig, const PointIn& in, float* spec,
         const float* wn1, const float* cg1, PointScalars& o, float* whitecap, float* taubbl,
         float* tauice) {
  const ExecSpace ex;
  const Params p = g.p;
  // On Kokkos::Serial (a caller inside an OpenMP region) the work is synchronous: no fence.
  constexpr bool fence = !std::is_same_v<ExecSpace, Kokkos::Serial>;
  ww::timers::Region t_in("srce.h2d", fence);
  Kokkos::deep_copy(ex, g.spec, HostUnmanaged<float>(spec, p.nspec));
  Kokkos::deep_copy(ex, g.wn1, HostUnmanaged<const float>(wn1, p.nk));
  Kokkos::deep_copy(ex, g.cg1, HostUnmanaged<const float>(cg1, p.nk));
  Kokkos::deep_copy(ex, g.whitecap, HostUnmanaged<float>(whitecap, 4));
  Kokkos::deep_copy(ex, g.taubbl, HostUnmanaged<float>(taubbl, 2));
  Kokkos::deep_copy(ex, g.tauice, HostUnmanaged<float>(tauice, 2));
  Kokkos::deep_copy(ex, g.scal, HostUnmanaged<PointScalars>(&o, 1));
  t_in.stop();

  using Policy = Kokkos::TeamPolicy<ExecSpace>;
  using Member = typename Policy::member_type;
  const size_t scratch = snl1::snl1_team_scratch_bytes<ExecSpace>(nc, nt);
  Policy policy(ex, 1, Kokkos::AUTO);
  const int level = scratch <= static_cast<size_t>(policy.scratch_size_max(0)) ? 0 : 1;
  if (scratch > static_cast<size_t>(policy.scratch_size_max(level)))
    throw std::runtime_error("ww_srce: W3SNL1 needs " + std::to_string(scratch) +
                             " B of team scratch, more than this backend offers");
  policy.set_scratch_size(level, Kokkos::PerTeam(scratch));

  const Grid grid{g.sig.data(), g.dden.data(), g.ecos.data(), g.esin.data(), g.mapwn.data(),
                  g.sig_ref1.data(), g.ref1, g.ic4, g.sig0, g.sig_nkp1,
                  g.bt4, g.bt4_fwtable.data(), g.bt4_erftable.data(), g.is1};
  const auto SP = g.spec, W1 = g.wn1, C1 = g.cg1, WC = g.whitecap, TB = g.taubbl, TI = g.tauice,
             RW = g.rw;
  const auto IW = g.iw;
  const auto DW = g.dw;
  const auto SC = g.scal;
  const auto ST = g.state;
  const Real* ns = nsig.data();
  ww::timers::Region t_k("srce.kernel", fence);
  Kokkos::parallel_for(
      "ww_srce", policy, KOKKOS_LAMBDA(const Member& team) {
        const snl1::TeamScratch w = snl1::snl1_team_scratch(team, level, nc, nt);
        w3srce_team(team, p, grid, q, f, nc, nt, ns, w, in, SP.data(), W1.data(), C1.data(),
                    SC(0), WC.data(), TB.data(), TI.data(), ST(0), RW.data(), IW.data(),
                    DW.data());
      });
  // Stream ex serializes the D2H copies below after the kernel; t_k.stop() fences when timers are on.
  t_k.stop();

  ww::timers::Region t_out("srce.d2h", fence);
  Kokkos::deep_copy(ex, HostUnmanaged<float>(spec, p.nspec), g.spec);
  Kokkos::deep_copy(ex, HostUnmanaged<float>(whitecap, 4), g.whitecap);
  Kokkos::deep_copy(ex, HostUnmanaged<float>(taubbl, 2), g.taubbl);
  Kokkos::deep_copy(ex, HostUnmanaged<float>(tauice, 2), g.tauice);
  Kokkos::deep_copy(ex, HostUnmanaged<PointScalars>(&o, 1), g.scal);
  ex.fence();
}

template <class T>
using DevUnmanaged = Kokkos::View<T*, DeviceSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;

/// Whether `nbytes` at `p` differ from the bits of shadow `s`.
bool differs(const Shadow& s, const void* p, size_t nbytes) {
  return !s.valid || s.bytes.size() != nbytes ||
         (nbytes > 0 && std::memcmp(s.bytes.data(), p, nbytes) != 0);
}
void remember(Shadow& s, const void* p, size_t nbytes) {
  const auto* b = static_cast<const unsigned char*>(p);
  s.bytes.assign(b, b + nbytes);
  s.valid = true;
}

/// How run_batch stages ww_srce_batch_va's inputs (WFIP-0005 unit 4).
struct Staging {
  bool in_place;  ///< the backend reads host memory: the kernel uses the caller's arrays
  bool keep;      ///< the shadows are kept (a step in one launch; on a host backend only to count)
};

/// Where the kernel reads input `slot` (n elements at `host`, offset to the chunk): `host` itself
/// in place, else device buffer `dev`, copied into only when the bits differ from those it holds
/// (its shadow). The comparison is the guarantee: a writer of the input missed in WW3 cannot
/// leave stale bits on the device. A copy, or its skip, moves bits and computes nothing.
template <class ExecSpace, class T>
T* stage_in(const ExecSpace& ex, GridCtx& g, const Staging& st, int slot, T* host,
            std::remove_const_t<T>* dev, size_t n) {
  using U = std::remove_const_t<T>;
  const size_t nbytes = n * sizeof(U);
  Shadow& sh = g.shadow[static_cast<size_t>(slot)];
  const bool copy = !st.keep || differs(sh, host, nbytes);
  if (st.in_place && !st.keep) {
    // nothing copied, nothing counted
  } else if (copy) {
    g_in_copies[slot].fetch_add(1, std::memory_order_relaxed);
    g_in_copy_bytes[slot].fetch_add(static_cast<long long>(nbytes), std::memory_order_relaxed);
  } else {
    g_in_same[slot].fetch_add(1, std::memory_order_relaxed);
    g_in_same_bytes[slot].fetch_add(static_cast<long long>(nbytes), std::memory_order_relaxed);
  }
  // A read-only input's buffer now holds the host's bits; an inout one's holds them only after
  // the kernel and the copy back (remember_out), so until then its shadow is void.
  if (!st.keep || !std::is_const_v<T>)
    sh.valid = false;
  else if (copy)
    remember(sh, host, nbytes);
  if (st.in_place) return host;
  if (copy && n > 0) Kokkos::deep_copy(ex, DevUnmanaged<U>(dev, n), HostUnmanaged<const U>(host, n));
  return dev;
}

/// After the kernel (and on a device the copy back): an inout input's shadow takes the bits the
/// device buffer now holds, which are the host's.
void remember_out(GridCtx& g, const Staging& st, int slot, const void* host, size_t nbytes) {
  if (st.keep) remember(g.shadow[static_cast<size_t>(slot)], host, nbytes);
}

/// The time-step arguments of ww_srce_batch, shared by every point.
struct BatchStep {
  int it, inflags24, flogrd57, flogrd58;
  Real dtg;
};

/// Guard for #350: the W3SDS4 slices of the device per-point rw scratch. #350 was the W3SDS4
/// brlambda cache (NSPEC reals) passed through the same shared `sh` buffer as four NK-strided
/// coefficient arrays, so brlambda overran them and W3SDS4 wrote a wrong spectrum; nccmp-tol then
/// failed hs by metres on the RTX 4090. The #394/#395 rework moved brlambda into its own
/// NSPEC-strided slot (srce_detail::DeviceCtx::brlambda) and the ST4 work block past it, which
/// removes the overlap but leaves it unenforced. Re-derive that layout from the real accessors on
/// the host, before rw is allocated, and stop if a slice overruns its slot or the buffer. Both
/// checks are identities of the current layout, so they fire only when a change reintroduces #350.
void check_device_scratch(const Params& p, const st4::Params& q, int work_reals) {
  srce_detail::DeviceCtx c{};
  c.rw = reinterpret_cast<ww::Real*>(static_cast<std::uintptr_t>(16));  // aligned offset base, never read
  const auto off = [&](ww::Real* x) -> long {
    return (reinterpret_cast<std::uintptr_t>(x) - reinterpret_cast<std::uintptr_t>(c.rw)) /
           sizeof(ww::Real);
  };
  const long brlambda_end = off(c.brlambda(p.nspec)) + p.nspec;  // (17 + 1) * nspec
  const long st4w_off = off(c.st4w(p));
  const long sds4_end = st4w_off + st4::sds4_work_reals(q);
  if (brlambda_end > st4w_off)
    throw std::runtime_error(
        "ww_srce: W3SDS4 scratch guard (#350): the brlambda slice overruns the ST4 work block");
  if (sds4_end > work_reals)
    throw std::runtime_error(
        "ww_srce: W3SDS4 scratch guard (#350): the ST4 work block exceeds the per-point rw buffer (" +
        std::to_string(sds4_end) + " > " + std::to_string(work_reals) + ")");
}

/// Points [n0, n0+n) of a ww_srce_batch call on ExecSpace: one copy of each
/// array in, one launch of n teams, team i on point n0+i, one copy out. With `va`
/// (ww_srce_batch_va), team i reads and writes its spectrum in place, column jsea[n0+i]
/// of the resident VA, and the column indices cross instead of the spectra.
template <class ExecSpace>
void run_batch(GridCtx& g, const st4::Params& q, const st4::Fields& f, const snl1::Config& nc,
               const snl1::Tables& nt, const snl1::RealView1D& nsig, const BatchStep& c,
               int n0, int n, float* spec, const float* wn1, const float* cg1,
               const float* pin, float* psc, float* whitecap, float* taubbl, float* tauice,
               int* shave, const ww::resident::DevVa* va = nullptr, const int* jsea = nullptr,
               bool whole = false, const ww_srce_ref1_point* ref1 = nullptr,
               const std::int8_t* iobpd = nullptr,
               const float* ic4 = nullptr, int ice_flags = 0,
               const float* bt4_in = nullptr, float* bedform = nullptr,
               const float* ic1_in = nullptr, int ic1_inflag = 0) {
  const ExecSpace ex;
  const Params p = g.p;
  const size_t o0 = static_cast<size_t>(n0), m = static_cast<size_t>(n);
  const size_t nspec = static_cast<size_t>(p.nspec), nk = static_cast<size_t>(p.nk);
  const auto head = [](const auto& v, size_t len) {
    return Kokkos::subview(v, std::make_pair(static_cast<size_t>(0), len));
  };
  constexpr bool fence = !std::is_same_v<ExecSpace, Kokkos::Serial>;
  const bool resident = va != nullptr;
  // On a host backend the shadows are kept only to count what a device would copy.
  const bool in_place =
      Kokkos::SpaceAccessibility<ExecSpace, Kokkos::HostSpace>::accessible && !flags().staged;
  const Staging st{in_place, whole && (!in_place || flags().count)};
  if (resident && st.in_place && st.keep) g_in_projected.store(true, std::memory_order_relaxed);
  ww::timers::Region t_in("srce.batch.h2d", fence);
  const int* js_p = g.b_jsea.data();
  const Real *w1_p = g.b_wn1.data(), *c1_p = g.b_cg1.data(), *pi_p = g.b_pin.data();
  Real *ps_p = g.b_psc.data(), *wc_p = g.b_whitecap.data(), *tb_p = g.b_taubbl.data(),
       *ti_p = g.b_tauice.data();
  int* sh_p = g.b_shave.data();
  const float* ic4_p = nullptr;
  const float* bt4_in_p = nullptr;
  Real* bedform_p = nullptr;
  const float* ic1_in_p = nullptr;
  const ww_srce_ref1_point* ref1_p = nullptr;
  const std::int8_t* iobpd_p = nullptr;
  const size_t nth = static_cast<size_t>(p.nth);
  if (resident) {
    js_p = stage_in(ex, g, st, kInJsea, jsea + o0, g.b_jsea.data(), m);
    w1_p = stage_in(ex, g, st, kInWn1, wn1 + o0 * nk, g.b_wn1.data(), m * nk);
    c1_p = stage_in(ex, g, st, kInCg1, cg1 + o0 * nk, g.b_cg1.data(), m * nk);
    pi_p = stage_in(ex, g, st, kInPin, pin + o0 * WW_SRCE_NPIN, g.b_pin.data(), m * WW_SRCE_NPIN);
    ps_p = stage_in(ex, g, st, kInPsc, psc + o0 * WW_SRCE_NPSC, g.b_psc.data(), m * WW_SRCE_NPSC);
    wc_p = stage_in(ex, g, st, kInWc, whitecap + o0 * 4, g.b_whitecap.data(), m * 4);
    tb_p = stage_in(ex, g, st, kInTb, taubbl + o0 * 2, g.b_taubbl.data(), m * 2);
    ti_p = stage_in(ex, g, st, kInTi, tauice + o0 * 2, g.b_tauice.data(), m * 2);
    if (ic4) ic4_p = stage_in(ex, g, st, kInIc4, ic4 + o0 * 7, g.b_ic4.data(), m * 7);
    if (bt4_in) bt4_in_p = stage_in(ex, g, st, kInBt4In, bt4_in + o0 * 2, g.b_bt4_in.data(), m * 2);
    if (bedform) bedform_p = stage_in(ex, g, st, kInBedform, bedform + o0 * 3, g.b_bedform.data(), m * 3);
    if (ic1_in) ic1_in_p = stage_in(ex, g, st, kInIc1, ic1_in + o0, g.b_ic1.data(), m);
    if (ref1) {
      ref1_p = stage_in(ex, g, st, kInRef1, ref1 + o0, g.b_ref1.data(), m);
      iobpd_p = stage_in(ex, g, st, kInIobpd, iobpd + o0 * nth, g.b_iobpd.data(), m * nth);
    }
    if (st.in_place) sh_p = shave + o0;
  } else {
    for (Shadow& x : g.shadow) x.valid = false;
    Kokkos::deep_copy(ex, head(g.b_spec, m * nspec),
                      HostUnmanaged<float>(spec + o0 * nspec, m * nspec));
    Kokkos::deep_copy(ex, head(g.b_wn1, m * nk), HostUnmanaged<const float>(wn1 + o0 * nk, m * nk));
    Kokkos::deep_copy(ex, head(g.b_cg1, m * nk), HostUnmanaged<const float>(cg1 + o0 * nk, m * nk));
    Kokkos::deep_copy(ex, head(g.b_pin, m * WW_SRCE_NPIN),
                      HostUnmanaged<const float>(pin + o0 * WW_SRCE_NPIN, m * WW_SRCE_NPIN));
    Kokkos::deep_copy(ex, head(g.b_psc, m * WW_SRCE_NPSC),
                      HostUnmanaged<float>(psc + o0 * WW_SRCE_NPSC, m * WW_SRCE_NPSC));
    Kokkos::deep_copy(ex, head(g.b_whitecap, m * 4), HostUnmanaged<float>(whitecap + o0 * 4, m * 4));
    Kokkos::deep_copy(ex, head(g.b_taubbl, m * 2), HostUnmanaged<float>(taubbl + o0 * 2, m * 2));
    Kokkos::deep_copy(ex, head(g.b_tauice, m * 2), HostUnmanaged<float>(tauice + o0 * 2, m * 2));
  }
  t_in.stop();

  // Dynamic, as W3WAVE's own loop over the sea points (SCHEDULE (DYNAMIC,1)): the cost of a point
  // varies (ice, wind, the DIA's frequency range), and a hybrid CPU's P and E cores run at
  // different speeds, so a static split leaves threads waiting at the end of the launch. Each
  // point owns its slices of every array and its team scratch, so which thread runs it does not
  // change a bit. CUDA ignores the schedule.
  using Policy = Kokkos::TeamPolicy<ExecSpace, Kokkos::Schedule<Kokkos::Dynamic>>;
  using Member = typename Policy::member_type;
  const size_t scratch = snl1::snl1_team_scratch_bytes<ExecSpace>(nc, nt);
  Policy policy = srce_policy<ExecSpace, Policy>(ex, n);
  const int level = scratch <= static_cast<size_t>(policy.scratch_size_max(0)) ? 0 : 1;
  if (scratch > static_cast<size_t>(policy.scratch_size_max(level)))
    throw std::runtime_error("ww_srce_batch: W3SNL1 needs " + std::to_string(scratch) +
                             " B of team scratch, more than this backend offers");
  policy.set_scratch_size(level, Kokkos::PerTeam(scratch));
  // One point per steal, W3WAVE's DYNAMIC,1: Kokkos' automatic chunk (8 at 9 204 points and 32
  // threads) leaves up to eight points' work in the last thread's hands. CUDA does not read it.
  policy.set_chunk_size(1);

  const Grid grid{g.sig.data(), g.dden.data(), g.ecos.data(), g.esin.data(), g.mapwn.data(),
                  g.sig_ref1.data(), g.ref1, g.ic4, g.sig0, g.sig_nkp1,
                  g.bt4, g.bt4_fwtable.data(), g.bt4_erftable.data(), g.is1};
  const auto SP = g.b_spec, RW = g.b_rw;
  const DevUnmanaged<const Real> W1(w1_p, m * nk), C1(c1_p, m * nk), PI(pi_p, m * WW_SRCE_NPIN);
  const DevUnmanaged<Real> PS(ps_p, m * WW_SRCE_NPSC), WC(wc_p, m * 4), TB(tb_p, m * 2),
      TI(ti_p, m * 2);
  const DevUnmanaged<int> SH(sh_p, m);
  const DevUnmanaged<const int> JS(js_p, m);
  const auto IW = g.b_iw;
  const auto DW = g.b_dw;
  const auto SC = g.b_scal;
  const auto ST = g.b_state;
  const ww::resident::DevVa VA = resident ? *va : ww::resident::DevVa();
  const size_t nrw = static_cast<size_t>(g.work_reals), niw = static_cast<size_t>(g.work_ints),
               ndw = static_cast<size_t>(srce_work_doubles(p));
  const Real* ns = nsig.data();
  ww::timers::Region t_k("srce.batch.kernel", fence);
  // A point's inputs, and its INOUT scalars into and out of SC(i): copies, the same for
  // either launch below.
  const auto point_in = KOKKOS_LAMBDA(const size_t ii) {
    const Real* x = PI.data() + ii * WW_SRCE_NPIN;
    PointIn in{c.it,
                     c.inflags24,
                     c.flogrd57,
                     c.flogrd58,
                     x[WW_SRCE_IN_D_INP],
                     x[WW_SRCE_IN_U10ABS],
                     x[WW_SRCE_IN_U10DIR],
                     x[WW_SRCE_IN_AS],
                     x[WW_SRCE_IN_ICE],
                     c.dtg,
                     x[WW_SRCE_IN_DAIR],
                     x[WW_SRCE_IN_COEF]};
    if (ic4_p) {
      for (int j = 0; j < 7; ++j) in.ice_inputs.icecoef[j] = ic4_p[ii * 7 + j];
      for (int j = 0; j < 5; ++j) in.ice_inputs.inflags[j] = (ice_flags & (1 << j)) != 0;
    }
    if (bt4_in_p) {
      in.d50 = bt4_in_p[ii * 2 + 0];
      in.psic = bt4_in_p[ii * 2 + 1];
    }
    if (ic1_in_p) {
      in.icep1 = ic1_in_p[ii];
      in.inflag_icep1 = ic1_inflag;
    }
    if (ref1_p) {
      const auto& r = ref1_p[ii];
      in.use_ref1 = 1;
      in.clats = r.clats;
      in.hpfac = r.hpfac;
      in.hqfac = r.hqfac;
      in.si = make_reflection_area(r.si);
      in.iobp = r.iobp;
      in.iobpd = iobpd_p + ii * nth;
      in.trnx = r.trnx;
      in.trny = r.trny;
      in.berg = r.berg;
      for (int j = 0; j < 4; ++j) in.reflc[j] = r.reflc[j];
      for (int j = 0; j < 6; ++j) in.refld[j] = r.refld[j];
    }
    return in;
  };
  const auto load_scalars = KOKKOS_LAMBDA(const int i) {
    const Real* y = PS.data() + static_cast<size_t>(i) * WW_SRCE_NPSC;
    PointScalars& o = SC(i);
    o = PointScalars{y[WW_SRCE_SC_USTAR],  y[WW_SRCE_SC_USTDIR], y[WW_SRCE_SC_TAUWX],
                     y[WW_SRCE_SC_TAUWY],  y[WW_SRCE_SC_DTDYN],  y[WW_SRCE_SC_FCUT],
                     y[WW_SRCE_SC_TAUOX],  y[WW_SRCE_SC_TAUOY],  y[WW_SRCE_SC_TAUWIX],
                     y[WW_SRCE_SC_TAUWIY], y[WW_SRCE_SC_TAUWNX], y[WW_SRCE_SC_TAUWNY],
                     y[WW_SRCE_SC_PHIAW],  y[WW_SRCE_SC_CHARN],  y[WW_SRCE_SC_TWS],
                     y[WW_SRCE_SC_PHIOC],  y[WW_SRCE_SC_PHIBBL], y[WW_SRCE_SC_PHICE],
                     y[WW_SRCE_SC_TAUOCX], y[WW_SRCE_SC_TAUOCY], y[WW_SRCE_SC_WNMEAN],
                     SH(i),                y[WW_SRCE_SC_FPI],    0};
  };
  const auto store_scalars = KOKKOS_LAMBDA(const int i) {
    Real* y = PS.data() + static_cast<size_t>(i) * WW_SRCE_NPSC;
    const PointScalars& o = SC(i);
    y[WW_SRCE_SC_USTAR] = o.ustar;
    y[WW_SRCE_SC_USTDIR] = o.ustdir;
    y[WW_SRCE_SC_TAUWX] = o.tauwx;
    y[WW_SRCE_SC_TAUWY] = o.tauwy;
    y[WW_SRCE_SC_DTDYN] = o.dtdyn;
    y[WW_SRCE_SC_FCUT] = o.fcut;
    y[WW_SRCE_SC_TAUOX] = o.tauox;
    y[WW_SRCE_SC_TAUOY] = o.tauoy;
    y[WW_SRCE_SC_TAUWIX] = o.tauwix;
    y[WW_SRCE_SC_TAUWIY] = o.tauwiy;
    y[WW_SRCE_SC_TAUWNX] = o.tauwnx;
    y[WW_SRCE_SC_TAUWNY] = o.tauwny;
    y[WW_SRCE_SC_PHIAW] = o.phiaw;
    y[WW_SRCE_SC_CHARN] = o.charn;
    y[WW_SRCE_SC_TWS] = o.tws;
    y[WW_SRCE_SC_PHIOC] = o.phioc;
    y[WW_SRCE_SC_PHIBBL] = o.phibbl;
    y[WW_SRCE_SC_PHICE] = o.phice;
    y[WW_SRCE_SC_TAUOCX] = o.tauocx;
    y[WW_SRCE_SC_TAUOCY] = o.tauocy;
    y[WW_SRCE_SC_WNMEAN] = o.wnmean;
    y[WW_SRCE_SC_FPI] = o.fpi;
    // Bit 0 is SHAVE; bits 1 and up are ww::fld2::Fld2Status << 1, read and cleared by
    // report_fld2 after the launch, so the caller only ever sees 0 or 1.
    SH(i) = o.shave | (o.fld2_status << 1) |
            (o.ic4_status == 201 ? 32 : (o.ic4_status == 1 ? 16 : 0)) |
            (o.ic1_status == ic1_detail::kExtcde ? 128 : (o.ic1_status == 1 ? 64 : 0));
  };
  const auto spectrum = KOKKOS_LAMBDA(const int i) {
    return resident ? VA.data() + static_cast<size_t>(JS(i)) * p.nspec
                    : SP.data() + static_cast<size_t>(i) * p.nspec;
  };
  const auto body = KOKKOS_LAMBDA(const Member& team) {
        const int i = team.league_rank();
        const size_t ii = static_cast<size_t>(i);
        const PointIn in = point_in(ii);
        PointScalars& o = SC(i);
        Kokkos::single(Kokkos::PerTeam(team), [&]() { load_scalars(i); });
        team.team_barrier();
        const snl1::TeamScratch w = snl1::snl1_team_scratch(team, level, nc, nt);
        w3srce_team(team, p, grid, q, f, nc, nt, ns, w, in, spectrum(i), W1.data() + ii * p.nk,
                    C1.data() + ii * p.nk, o, WC.data() + ii * 4,
                    TB.data() + ii * 2, TI.data() + ii * 2, ST(i), RW.data() + ii * nrw,
                    IW.data() + ii * niw, DW.data() + ii * ndw,
                    bedform_p ? bedform_p + ii * 3 : nullptr);
        team.team_barrier();
        Kokkos::single(Kokkos::PerTeam(team), [&]() { store_scalars(i); });
      };
  // With no more points than threads no thread gets a second point under either schedule, and
  // the dynamic one costs a rendezvous of every thread per launch (ww3_ts1, one sea point, 2 161
  // launches: srce.batch.kernel 0.51-0.53 s static, 0.80-0.97 s dynamic, 32 threads). The
  // schedule decides only which thread runs a point, never the point's arithmetic.
  bool launched = false;
  if constexpr (Kokkos::SpaceAccessibility<ExecSpace, Kokkos::HostSpace>::accessible) {
    // Fewer points than lanes x threads: one point per team, so every thread still gets work
    // (ww3_ts1 has one sea point, full 9 520). Like the schedule below, this decides only which
    // points share a team.
    const int lanes = n >= srce_lanes() * ex.concurrency() ? srce_lanes() : 1;
    if (lanes > 1) {
      const int league = (n + lanes - 1) / lanes;
      const auto body_lanes = KOKKOS_LAMBDA(const Member& team) {
        const int i0 = team.league_rank() * lanes;
        const int nl = n - i0 < lanes ? n - i0 : lanes;
        PointIn in[kSrceMaxLanes];
        for (int l = 0; l < nl; ++l) in[l] = point_in(static_cast<size_t>(i0 + l));
        Kokkos::single(Kokkos::PerTeam(team), [&]() {
          for (int l = 0; l < nl; ++l) load_scalars(i0 + l);
        });
        team.team_barrier();
        const snl1::TeamScratch w = snl1::snl1_team_scratch(team, level, nc, nt);
        // SrcePoint holds references, so the team's points are built in place.
        alignas(SrcePoint) unsigned char mem[kSrceMaxLanes * sizeof(SrcePoint)] = {};
        SrcePoint* const x = reinterpret_cast<SrcePoint*>(mem);
        for (int l = 0; l < nl; ++l) {
          const int i = i0 + l;
          const size_t ii = static_cast<size_t>(i);
          new (x + l) SrcePoint(p, grid, q, f, in[l], spectrum(i), W1.data() + ii * p.nk,
                                C1.data() + ii * p.nk, SC(i), WC.data() + ii * 4,
                                TB.data() + ii * 2, TI.data() + ii * 2, ST(i),
                                RW.data() + ii * nrw, IW.data() + ii * niw, DW.data() + ii * ndw,
                                bedform_p ? bedform_p + ii * 3 : nullptr);
        }
        w3srce_lanes(team, nc, nt, ns, w, x, nl);
        team.team_barrier();
        Kokkos::single(Kokkos::PerTeam(team), [&]() {
          for (int l = 0; l < nl; ++l) store_scalars(i0 + l);
        });
      };
      Policy lp = srce_policy<ExecSpace, Policy>(ex, league);
      lp.set_scratch_size(level, Kokkos::PerTeam(scratch));
      lp.set_chunk_size(1);
      if (league > ex.concurrency())
        Kokkos::parallel_for("ww_srce_batch", lp, body_lanes);
      else
        Kokkos::parallel_for("ww_srce_batch", Kokkos::TeamPolicy<ExecSpace>(lp), body_lanes);
      launched = true;
    }
  }
  if (!launched) {
    if constexpr (!Kokkos::SpaceAccessibility<ExecSpace, Kokkos::HostSpace>::accessible) {
      // On CUDA, Kokkos ignores Schedule<Dynamic>; dispatch to team-parallel
      // w3srce_team_device<kStandardLab>, eliminating dead optional-switch paths from the hot
      // standard-lab kernel while keeping all general switches supported. Use LaunchBounds<256, 2>
      // when team_size <= 256 (including AUTO, 32, 64, 128, 256) so ptxas targets <= 128
      // regs/thread (up to 16 warps/SM on sm_89) instead of 222-255 regs/thread.
      const int req_team = srce_device_team_size();
      const bool standard_lab =
          !p.ref1 && !p.ic4 && !p.ic1 && !p.is1 && !p.bt4 && !p.tr1 && !p.fld2 && !p.seed &&
          !ref1_p && !ic4_p && !bt4_in_p && !ic1_in_p &&
          ww::st4::nint(q.ssdsc[0]) == 1 && !q.stab3 &&
          q.sintailpar[0] >= static_cast<Real>(0.5);
      using BoundPolicy = Kokkos::TeamPolicy<ExecSpace, Kokkos::LaunchBounds<256, 2>>;
      using UnboundPolicy = Kokkos::TeamPolicy<ExecSpace>;
      using DevMember = typename BoundPolicy::member_type;
      // Split device scratch across L0 shared memory (~3.6 KB: ue/sh + con[NFR]) and L1
      // per-active-team global scratch (~17.8 KB: DIA sa1..da2m, L2-resident on sm_89),
      // raising active teams/SM at team_size=64 from 3 (smem-limited) to 8 (reg-limited).
      const size_t s0 = snl1::snl1_device_scratch_bytes_l0<ExecSpace>(nc, nt);
      const size_t s1 = snl1::snl1_device_scratch_bytes_l1<ExecSpace>(nc, nt);
      const int l0 = s0 <= static_cast<size_t>(policy.scratch_size_max(0)) ? 0 : 1;
      const int l1 = 1;
      auto configure_dev_scratch = [&](auto& dp) {
        if (l0 == 0) {
          dp.set_scratch_size(0, Kokkos::PerTeam(s0));
          dp.set_scratch_size(1, Kokkos::PerTeam(s1));
        } else {
          dp.set_scratch_size(1, Kokkos::PerTeam(s0 + s1));
        }
      };
      if (standard_lab) {
        const auto body_std = KOKKOS_LAMBDA(const DevMember& team) {
          const int i = team.league_rank();
          const size_t ii = static_cast<size_t>(i);
          const Real* x = PI.data() + ii * WW_SRCE_NPIN;
          const PointIn in{c.it,
                           c.inflags24,
                           c.flogrd57,
                           c.flogrd58,
                           x[WW_SRCE_IN_D_INP],
                           x[WW_SRCE_IN_U10ABS],
                           x[WW_SRCE_IN_U10DIR],
                           x[WW_SRCE_IN_AS],
                           x[WW_SRCE_IN_ICE],
                           c.dtg,
                           x[WW_SRCE_IN_DAIR],
                           x[WW_SRCE_IN_COEF]};
          PointScalars& o = SC(i);
          Kokkos::single(Kokkos::PerTeam(team), [&]() { load_scalars(i); });
          team.team_barrier();
          const snl1::TeamScratch w = snl1::snl1_device_scratch(team, l0, l1, nc, nt);
          w3srce_team_device<true>(team, p, grid, q, f, nc, nt, ns, w, in, spectrum(i),
                                   W1.data() + ii * p.nk, C1.data() + ii * p.nk, o,
                                   WC.data() + ii * 4, TB.data() + ii * 2, TI.data() + ii * 2,
                                   ST(i), RW.data() + ii * nrw, IW.data() + ii * niw,
                                   DW.data() + ii * ndw, nullptr);
          team.team_barrier();
          Kokkos::single(Kokkos::PerTeam(team), [&]() { store_scalars(i); });
        };
#if defined(WW_NATIVE_CUDA_PROP)
        if (resident && req_team == 64 && l0 == 0 && s0 <= 48 * 1024) {
          launch_native_srce<DevMember>(ex.cuda_stream(), n, s0, s1, body_std);
        } else
#endif
        if (req_team <= 256) {
          BoundPolicy dp = srce_policy<ExecSpace, BoundPolicy>(ex, n);
          configure_dev_scratch(dp);
          Kokkos::parallel_for("ww_srce_batch", dp, body_std);
        } else {
          UnboundPolicy dp = srce_policy<ExecSpace, UnboundPolicy>(ex, n);
          configure_dev_scratch(dp);
          Kokkos::parallel_for("ww_srce_batch", dp, body_std);
        }
      } else {
        const auto body_gen = KOKKOS_LAMBDA(const DevMember& team) {
          const int i = team.league_rank();
          const size_t ii = static_cast<size_t>(i);
          const PointIn in = point_in(ii);
          PointScalars& o = SC(i);
          Kokkos::single(Kokkos::PerTeam(team), [&]() { load_scalars(i); });
          team.team_barrier();
          const snl1::TeamScratch w = snl1::snl1_device_scratch(team, l0, l1, nc, nt);
          w3srce_team_device<false>(team, p, grid, q, f, nc, nt, ns, w, in, spectrum(i),
                                    W1.data() + ii * p.nk, C1.data() + ii * p.nk, o,
                                    WC.data() + ii * 4, TB.data() + ii * 2, TI.data() + ii * 2,
                                    ST(i), RW.data() + ii * nrw, IW.data() + ii * niw,
                                    DW.data() + ii * ndw,
                                    bedform_p ? bedform_p + ii * 3 : nullptr);
          team.team_barrier();
          Kokkos::single(Kokkos::PerTeam(team), [&]() { store_scalars(i); });
        };
#if defined(WW_NATIVE_CUDA_PROP)
        if (resident && req_team == 64 && l0 == 0 && s0 <= 48 * 1024) {
          launch_native_srce<DevMember>(ex.cuda_stream(), n, s0, s1, body_gen);
        } else
#endif
        if (req_team <= 256) {
          BoundPolicy dp = srce_policy<ExecSpace, BoundPolicy>(ex, n);
          configure_dev_scratch(dp);
          Kokkos::parallel_for("ww_srce_batch", dp, body_gen);
        } else {
          UnboundPolicy dp = srce_policy<ExecSpace, UnboundPolicy>(ex, n);
          configure_dev_scratch(dp);
          Kokkos::parallel_for("ww_srce_batch", dp, body_gen);
        }
      }
    } else {
      if (n > ex.concurrency())
        Kokkos::parallel_for("ww_srce_batch", policy, body);
      else
        Kokkos::parallel_for("ww_srce_batch", Kokkos::TeamPolicy<ExecSpace>(policy), body);
    }
  }
  // Stream ex serializes the D2H copies below after ww_srce_batch; t_k.stop() fences when
  // WW_KOKKOS_TIMERS=1 so kernel vs D2H timings stay accurate.
  t_k.stop();

  ww::timers::Region t_out("srce.batch.d2h", fence);
  if (!(resident && st.in_place)) {
#if defined(KOKKOS_ENABLE_CUDA)
    if constexpr (std::is_same_v<ExecSpace, Kokkos::Cuda>) {
      if (!resident) Kokkos::deep_copy(ex, head(g.h_spec, m * nspec), head(g.b_spec, m * nspec));
      Kokkos::deep_copy(ex, head(g.h_psc, m * WW_SRCE_NPSC), head(g.b_psc, m * WW_SRCE_NPSC));
      Kokkos::deep_copy(ex, head(g.h_whitecap, m * 4), head(g.b_whitecap, m * 4));
      Kokkos::deep_copy(ex, head(g.h_taubbl, m * 2), head(g.b_taubbl, m * 2));
      Kokkos::deep_copy(ex, head(g.h_tauice, m * 2), head(g.b_tauice, m * 2));
      if (bedform) Kokkos::deep_copy(ex, head(g.h_bedform, m * 3), head(g.b_bedform, m * 3));
      Kokkos::deep_copy(ex, head(g.h_shave, m), head(g.b_shave, m));
      ex.fence("ww_srce_batch.d2h");
      if (!resident) std::memcpy(spec + o0 * nspec, g.h_spec.data(), m * nspec * sizeof(float));
      std::memcpy(psc + o0 * WW_SRCE_NPSC, g.h_psc.data(), m * WW_SRCE_NPSC * sizeof(float));
      std::memcpy(whitecap + o0 * 4, g.h_whitecap.data(), m * 4 * sizeof(float));
      std::memcpy(taubbl + o0 * 2, g.h_taubbl.data(), m * 2 * sizeof(float));
      std::memcpy(tauice + o0 * 2, g.h_tauice.data(), m * 2 * sizeof(float));
      if (bedform) std::memcpy(bedform + o0 * 3, g.h_bedform.data(), m * 3 * sizeof(float));
      std::memcpy(shave + o0, g.h_shave.data(), m * sizeof(int));
    } else
#endif
    {
      if (!resident)
        Kokkos::deep_copy(ex, HostUnmanaged<float>(spec + o0 * nspec, m * nspec),
                          head(g.b_spec, m * nspec));
      Kokkos::deep_copy(ex, HostUnmanaged<float>(psc + o0 * WW_SRCE_NPSC, m * WW_SRCE_NPSC),
                        head(g.b_psc, m * WW_SRCE_NPSC));
      Kokkos::deep_copy(ex, HostUnmanaged<float>(whitecap + o0 * 4, m * 4),
                        head(g.b_whitecap, m * 4));
      Kokkos::deep_copy(ex, HostUnmanaged<float>(taubbl + o0 * 2, m * 2), head(g.b_taubbl, m * 2));
      Kokkos::deep_copy(ex, HostUnmanaged<float>(tauice + o0 * 2, m * 2), head(g.b_tauice, m * 2));
      if (bedform)
        Kokkos::deep_copy(ex, HostUnmanaged<float>(bedform + o0 * 3, m * 3),
                          head(g.b_bedform, m * 3));
      Kokkos::deep_copy(ex, HostUnmanaged<int>(shave + o0, m), head(g.b_shave, m));
      ex.fence("ww_srce_batch.d2h");
    }
  } else {
    ex.fence("ww_srce_batch");
  }
  t_out.stop();
  if (p.ic4) {
    long long exercised = 0;
    for (int i = n0; i < n0 + n; ++i) {
      if (shave[i] & 32) throw Ic4InputError{};
      if (shave[i] & 16) ++exercised;
      shave[i] &= ~48;
    }
    g_ic4_points.fetch_add(exercised, std::memory_order_relaxed);
  }
  if (p.ic1) {
    long long exercised = 0;
    for (int i = n0; i < n0 + n; ++i) {
      if (shave[i] & 128) throw Ic1InputError{};
      if (shave[i] & 64) ++exercised;
      shave[i] &= ~192;
    }
    g_ic1_points.fetch_add(exercised, std::memory_order_relaxed);
  }
  if (p.fld2) report_fld2(shave + o0, n);
  if (resident) {
    if (!st.in_place || st.keep) {
      const int nout = bedform ? 6 : 5;
      const long long bed_bytes = bedform ? static_cast<long long>(m * 3 * sizeof(float)) : 0LL;
      g_out_copies.fetch_add(nout, std::memory_order_relaxed);
      g_out_bytes.fetch_add(static_cast<long long>(m * (WW_SRCE_NPSC + 4 + 2 + 2) * sizeof(float) +
                                                   m * sizeof(int)) + bed_bytes,
                            std::memory_order_relaxed);
    }
    remember_out(g, st, kInPsc, psc + o0 * WW_SRCE_NPSC, m * WW_SRCE_NPSC * sizeof(float));
    remember_out(g, st, kInWc, whitecap + o0 * 4, m * 4 * sizeof(float));
    remember_out(g, st, kInTb, taubbl + o0 * 2, m * 2 * sizeof(float));
    remember_out(g, st, kInTi, tauice + o0 * 2, m * 2 * sizeof(float));
    if (bedform) remember_out(g, st, kInBedform, bedform + o0 * 3, m * 3 * sizeof(float));
  }
}

}  // namespace
}  // namespace ww::srce

using namespace ww::srce;
using ww::Real;
namespace snl1 = ww::snl1;
namespace st4 = ww::st4;

extern "C" {

int ww_srce_init(int igrid, const float* rpar, int nrpar, const int* ipar, int nipar,
                 const float* sig, const float* dden, const float* ecos, const float* esin,
                 const int* mapwn) {
  try {
    grids().erase(igrid);
    if (!Kokkos::is_initialized()) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED, "ww_srce_init before ww_kokkos_init");
      return WW_KOKKOS_ERR_NOT_INITIALISED;
    }
    if (nrpar != NRPAR || nipar != NIPAR || rpar == nullptr || ipar == nullptr ||
        sig == nullptr || dden == nullptr || ecos == nullptr || esin == nullptr ||
        mapwn == nullptr) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_init: RPAR/IPAR length differs from srce_params.hpp");
      return WW_KOKKOS_ERR_BAD_SHAPE;
    }
    if (ipar[I_LAB_SWITCH] != 1) {
      set_error(WW_KOKKOS_ERR_UNSUPPORTED,
                "ww_srce_init: the Kokkos W3SRCE translates switch_lab_shrd's source terms only");
      return WW_KOKKOS_ERR_UNSUPPORTED;
    }
    Params p = unpack(rpar, ipar);
    p.metocean714 = env_is_one("WW_KOKKOS_METOCEAN_714");
    if (p.nk <= 0 || p.nth <= 0 || p.nspec != p.nk * p.nth) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_init: nspec != nk*nth");
      return WW_KOKKOS_ERR_BAD_SHAPE;
    }
    snl1::Config nc;
    snl1::Tables nt;
    snl1::RealView1D nsig;
    st4::Params q;
    st4::Fields f;
    if (!snl1::grid_state(igrid, nc, nt, nsig) || !st4::grid_state(igrid, q, f)) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED,
                "ww_srce_init before ww_snl1_init and ww_st4_commit for this grid");
      return WW_KOKKOS_ERR_NOT_INITIALISED;
    }
    if (nc.nk != p.nk || nc.nth != p.nth || q.nk != p.nk || q.nth != p.nth) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_init: NK/NTH differ from the DIA or ST4 context");
      return WW_KOKKOS_ERR_BAD_SHAPE;
    }
    if (p.fld2) p.nktmax = ww::fld2::nkt_max(p.nk, sig[p.nk - 1], q.xfr);
    GridCtx g;
    g.p = p;
    g.sig = to_device<DevReal1D>("ww_srce.sig", sig, p.nk);
    g.dden = to_device<DevReal1D>("ww_srce.dden", dden, p.nk);
    g.ecos = to_device<DevReal1D>("ww_srce.ecos", ecos, p.nspec);
    g.esin = to_device<DevReal1D>("ww_srce.esin", esin, p.nspec);
    g.mapwn = to_device<DevInt1D>("ww_srce.mapwn", mapwn, p.nspec);
    g.spec = DevReal1D("ww_srce.spec", p.nspec);
    g.wn1 = DevReal1D("ww_srce.wn1", p.nk);
    g.cg1 = DevReal1D("ww_srce.cg1", p.nk);
    g.whitecap = DevReal1D("ww_srce.whitecap", 4);
    g.taubbl = DevReal1D("ww_srce.taubbl", 2);
    g.tauice = DevReal1D("ww_srce.tauice", 2);
    g.work_reals = srce_work_reals(g.p, q);
    g.work_ints = srce_work_ints(p, q);
    check_device_scratch(g.p, q, g.work_reals);  // #350: W3SDS4 team scratch disjoint and in rw
    g.rw = DevReal1D("ww_srce.rw", g.work_reals);
    g.iw = DevInt1D("ww_srce.iw", g.work_ints);
    g.dw = DevDouble1D("ww_srce.dw", srce_work_doubles(p));
    g.scal = Kokkos::View<PointScalars*, DeviceSpace>("ww_srce.scal", 1);
    g.state = Kokkos::View<State*, DeviceSpace>("ww_srce.state", 1);
    grids()[igrid] = std::move(g);
    if (!g_hook_pushed) {
      Kokkos::push_finalize_hook(release);
      g_hook_pushed = true;
      if (flags().count) std::atexit(print_count);
    }
    ok();
    return WW_KOKKOS_OK;
  } catch (const std::bad_alloc& e) {
    grids().erase(igrid);
    set_error(WW_KOKKOS_ERR_RUNTIME, e.what());
    return WW_KOKKOS_ERR_RUNTIME;
  } catch (const std::exception& e) {
    grids().erase(igrid);
    set_error(WW_KOKKOS_ERR_KERNEL, e.what());
    return WW_KOKKOS_ERR_KERNEL;
  } catch (...) {
    grids().erase(igrid);
    set_error(WW_KOKKOS_ERR_KERNEL, "ww_srce_init: unknown exception");
    return WW_KOKKOS_ERR_KERNEL;
  }
}

int ww_srce_ref1_init(int igrid, const float* rpar, int nrpar, const int* ipar, int nipar,
                      const float* sig) {
  try {
    const auto it = grids().find(igrid);
    if (it == grids().end() || !Kokkos::is_initialized()) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED, "ww_srce_ref1_init before ww_srce_init");
      return WW_KOKKOS_ERR_NOT_INITIALISED;
    }
    GridCtx& g = it->second;
    if (nrpar != REF1_NRPAR || nipar != REF1_NIPAR || !rpar || !ipar || !sig) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_ref1_init: invalid W3SREF packet");
      return WW_KOKKOS_ERR_BAD_SHAPE;
    }
    const Ref1Params p = unpack_ref1(rpar, ipar);
    if (p.nk != g.p.nk || p.nth != g.p.nth || p.nspec != g.p.nspec ||
        (p.gtype != kRlgType && p.gtype != kClgType && p.gtype != kUngType &&
         p.gtype != kSmcType)) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_ref1_init: inconsistent W3SREF grid packet");
      return WW_KOKKOS_ERR_BAD_SHAPE;
    }
    g.ref1 = p;
    g.sig_ref1 = to_device<DevReal1D>("ww_srce.sig_ref1", sig, p.nk + 2);
    // VREF is present only for REF1. Reserve again if a caller had already
    // used the source context before registering the reflection packet.
    if (!g.p.ref1) {
      g.p.ref1 = 1;
      g.work_reals += g.p.nspec;
      g.batch_cap = 0;
      g.rw = DevReal1D("ww_srce.rw", g.work_reals);
    }
    ok();
    return WW_KOKKOS_OK;
  } catch (const std::exception& e) {
    set_error(WW_KOKKOS_ERR_KERNEL, e.what());
    return WW_KOKKOS_ERR_KERNEL;
  } catch (...) {
    set_error(WW_KOKKOS_ERR_KERNEL, "ww_srce_ref1_init: unknown exception");
    return WW_KOKKOS_ERR_KERNEL;
  }
}

// W3STR1 indexes SIG near NK/2 and its fixed 100-column SA through NK-1+ISP1.
int ww_srce_tr1_init(int igrid) {
  const auto it = grids().find(igrid);
  if (it == grids().end()) return WW_KOKKOS_ERR_NOT_INITIALISED;
  auto& g = it->second;
  const int nk = g.p.nk;
  if (nk < 4 || nk > kTr1SaCols) return WW_KOKKOS_ERR_BAD_SHAPE;
  if (g.p.tr1) return WW_KOKKOS_OK;
  try {
    const auto sig = g.sig;
    int invalid = 0;
    Kokkos::parallel_reduce(
        "ww_srce.tr1_grid", Kokkos::RangePolicy<Kokkos::DefaultExecutionSpace>(0, 1),
        KOKKOS_LAMBDA(int, int& bad) {
          const int mid = nk / 2;
          const float xis = sig(mid - 1) / sig(mid - 2);
          const float shift = tr1_detail::kLn2 / Kokkos::log(xis);
          if (!(xis > 1 && xis < Kokkos::infinity_v<float>) ||
              !(shift >= 0 && shift < static_cast<float>(nk)) ||
              nk + static_cast<int>(shift) > kTr1SaCols)
            ++bad;
        },
        invalid);
    if (invalid) return WW_KOKKOS_ERR_UNSUPPORTED;
    const int work = g.work_reals + 2 * g.p.nspec + 2 * nk + kTr1SaCols * g.p.nth;
    g.rw = DevReal1D("ww_srce.rw", work);
    g.work_reals = work;
    g.batch_cap = 0;
    g.p.tr1 = 1;
    return WW_KOKKOS_OK;
  } catch (...) {
    return WW_KOKKOS_ERR_KERNEL;
  }
}

int ww_srce_ic4_init(int igrid, int method, const float* ki, const float* fc,
                      const float* cn, float fmin, float kibk, float sig0, float sig_nkp1) {
  const auto it = grids().find(igrid);
  if (it == grids().end()) return WW_KOKKOS_ERR_NOT_INITIALISED;
  if (!ki || !fc || !cn) return WW_KOKKOS_ERR_BAD_SHAPE;
  GridCtx& g = it->second;
  g.ic4.ic4method = method;
  std::copy_n(ki, kNic4, g.ic4.ki);
  std::copy_n(fc, kNic4, g.ic4.fc);
  std::copy_n(cn, kNic42, g.ic4.cn);
  g.ic4.fmin = fmin;
  g.ic4.kibk = kibk;
  g.sig0 = sig0;
  g.sig_nkp1 = sig_nkp1;
  if (!g.p.ic4) {
    const bool had_ic = g.p.ic1 != 0;
    g.p.ic4 = 1;
    if (!had_ic) g.work_reals += 2 * g.p.nspec + g.p.nk;
    g.batch_cap = 0;
  }
  return WW_KOKKOS_OK;
}

int ww_srce_bt4_init(int igrid, const float* sbtcx, float delab, const float* fwtable) {
  try {
    const auto it = grids().find(igrid);
    if (it == grids().end()) return WW_KOKKOS_ERR_NOT_INITIALISED;
    if (!sbtcx || !fwtable) return WW_KOKKOS_ERR_BAD_SHAPE;
    GridCtx& g = it->second;
    g.bt4.nk = g.p.nk;
    g.bt4.nth = g.p.nth;
    g.bt4.nspec = g.p.nspec;
    std::copy_n(sbtcx, 10, g.bt4.sbtcx);
    g.bt4.delab = delab;
    Real erftable[kSizeErfTable + 1]{};
    insbt4(erftable, g.bt4.delxerf);
    g.bt4_fwtable = to_device<DevReal1D>("ww_srce.bt4.fwtable", fwtable, kSizeFwTableBt4 + 1);
    g.bt4_erftable = to_device<DevReal1D>("ww_srce.bt4.erftable", erftable, kSizeErfTable + 1);
    if (!g.p.bt4) {
      g.p.bt4 = 1;
      g.batch_cap = 0;
    }
    return WW_KOKKOS_OK;
  } catch (const std::exception& e) {
    set_error(WW_KOKKOS_ERR_KERNEL, e.what());
    return WW_KOKKOS_ERR_KERNEL;
  } catch (...) {
    set_error(WW_KOKKOS_ERR_KERNEL, "ww_srce_bt4_init: unknown exception");
    return WW_KOKKOS_ERR_KERNEL;
  }
}

int ww_srce_ic1_init(int igrid) {
  const auto it = grids().find(igrid);
  if (it == grids().end()) return WW_KOKKOS_ERR_NOT_INITIALISED;
  GridCtx& g = it->second;
  if (!g.p.ic1) {
    const bool had_ic = g.p.ic4 != 0;
    g.p.ic1 = 1;
    if (!had_ic) g.work_reals += 2 * g.p.nspec + g.p.nk;
    g.batch_cap = 0;
  }
  return WW_KOKKOS_OK;
}

int ww_srce_is1_init(int igrid, float is1c1, float is1c2) {
  const auto it = grids().find(igrid);
  if (it == grids().end()) return WW_KOKKOS_ERR_NOT_INITIALISED;
  GridCtx& g = it->second;
  g.is1.is1c1 = is1c1;
  g.is1.is1c2 = is1c2;
  if (!g.p.is1) {
    g.p.is1 = 1;
    g.work_reals += g.p.nspec;
    g.batch_cap = 0;
  }
  return WW_KOKKOS_OK;
}

void ww_srce_ref1(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float* spec,
             const float* wn1, const float* cg1, float d_inp, float u10abs, float u10dir,
             float as, float ice, float dtg, float dair, float coef, float* ustar,
             float* ustdir, float* tauwx, float* tauwy, float* dtdyn, float* fcut,
             float* tauox, float* tauoy, float* tauwix, float* tauwiy, float* tauwnx,
             float* tauwny, float* phiaw, float* charn, float* tws, float* phioc,
             float* whitecap, float* phibbl, float* taubbl, float* tauice, float* phice,
             float* tauocx, float* tauocy, float* wnmean, float* fpi, int* shave,
             const float* reflc, const int* refld, float clats, float hpfac, float hqfac,
             double si, int iobp, const std::int8_t* iobpd, float trnx, float trny, float berg) {
  try {
    const auto it_g = grids().find(igrid);
    if (it_g == grids().end() || !Kokkos::is_initialized()) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED, "ww_srce_ref1 before ww_srce_init for this grid");
      return;
    }
    GridCtx& g = it_g->second;
    if (g.p.ic4 || g.p.bt4 || g.p.ic1 || g.p.is1) {
      set_error(WW_KOKKOS_ERR_UNSUPPORTED,
                "BT4, IC1, IC4, and IS1 source terms require the resident batch");
      return;
    }
    snl1::Config nc;
    snl1::Tables nt;
    snl1::RealView1D nsig;
    st4::Params q;
    st4::Fields f;
    // The module state of ST4 (the DEL* scalars, TAUHFT...) is read at every
    // call, as ww_sds4() does: the last grid to register it wins, as in WW3.
    if (!snl1::grid_state(igrid, nc, nt, nsig) || !st4::grid_state(igrid, q, f)) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED, "ww_srce: the DIA or ST4 context of this grid is gone");
      return;
    }
    PointIn in{it, inflags24, flogrd57, flogrd58, d_inp, u10abs, u10dir, as,
               ice, dtg, dair, coef};
    DevInt8_1D ref1_iobpd;
    if (g.p.ref1) {
      if (!reflc || !refld || !iobpd || g.sig_ref1.extent(0) != static_cast<size_t>(g.p.nk + 2)) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_ref1: W3SREF inputs are unavailable");
        return;
      }
      in.use_ref1 = 1;
      in.iobp = iobp;
      in.clats = clats;
      in.hpfac = hpfac;
      in.hqfac = hqfac;
      in.si = make_reflection_area(si);
      in.trnx = trnx;
      in.trny = trny;
      in.berg = berg;
      for (int j = 0; j < 4; ++j) in.reflc[j] = reflc[j];
      for (int j = 0; j < 6; ++j) in.refld[j] = refld[j];
      ref1_iobpd = DevInt8_1D("ww_srce.ref1.iobpd", g.p.nth);
      Kokkos::deep_copy(ref1_iobpd,
                        HostUnmanaged<const std::int8_t>(iobpd, static_cast<size_t>(g.p.nth)));
      Kokkos::fence();
      in.iobpd = ref1_iobpd.data();
    }
#if defined(WW_SRCE_SERIAL_NESTED)
    ww::timers::Region t_call("srce.call", !nested_in_openmp());
#else
    ww::timers::Region t_call("srce.call");
#endif
    PointScalars o{*ustar,  *ustdir, *tauwx,  *tauwy, *dtdyn,  *fcut,  *tauox, *tauoy,
                   *tauwix, *tauwiy, *tauwnx, *tauwny, *phiaw, *charn, *tws,  *phioc,
                   *phibbl, *phice,  *tauocx, *tauocy, *wnmean, *shave, *fpi,   0};
#if defined(WW_SRCE_SERIAL_NESTED)
    if (nested_in_openmp())
      run<Kokkos::Serial>(g, q, f, nc, nt, nsig, in, spec, wn1, cg1, o, whitecap, taubbl, tauice);
    else
#endif
      run<Kokkos::DefaultExecutionSpace>(g, q, f, nc, nt, nsig, in, spec, wn1, cg1, o, whitecap,
                                         taubbl, tauice);
    *ustar = o.ustar;
    *ustdir = o.ustdir;
    *tauwx = o.tauwx;
    *tauwy = o.tauwy;
    *dtdyn = o.dtdyn;
    *fcut = o.fcut;
    *tauox = o.tauox;
    *tauoy = o.tauoy;
    *tauwix = o.tauwix;
    *tauwiy = o.tauwiy;
    *tauwnx = o.tauwnx;
    *tauwny = o.tauwny;
    *phiaw = o.phiaw;
    *charn = o.charn;
    *tws = o.tws;
    *phioc = o.phioc;
    *phibbl = o.phibbl;
    *phice = o.phice;
    *tauocx = o.tauocx;
    *tauocy = o.tauocy;
    *wnmean = o.wnmean;
    *fpi = o.fpi;
    *shave = o.shave;
    {
      int st = o.fld2_status << 1;
      report_fld2(&st, 1);
    }
    g_count.fetch_add(1, std::memory_order_relaxed);
    ok();
  } catch (const std::bad_alloc& e) {
    set_error(WW_KOKKOS_ERR_RUNTIME, e.what());
  } catch (const std::exception& e) {
    set_error(WW_KOKKOS_ERR_KERNEL, e.what());
  } catch (...) {
    set_error(WW_KOKKOS_ERR_KERNEL, "ww_srce_ref1: unknown exception");
  }
}

void ww_srce(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float* spec,
             const float* wn1, const float* cg1, float d_inp, float u10abs, float u10dir,
             float as, float ice, float dtg, float dair, float coef, float* ustar,
             float* ustdir, float* tauwx, float* tauwy, float* dtdyn, float* fcut,
             float* tauox, float* tauoy, float* tauwix, float* tauwiy, float* tauwnx,
             float* tauwny, float* phiaw, float* charn, float* tws, float* phioc,
             float* whitecap, float* phibbl, float* taubbl, float* tauice, float* phice,
             float* tauocx, float* tauocy, float* wnmean, float* fpi, int* shave) {
  ww_srce_ref1(igrid, it, inflags24, flogrd57, flogrd58, spec, wn1, cg1, d_inp, u10abs,
               u10dir, as, ice, dtg, dair, coef, ustar, ustdir, tauwx, tauwy, dtdyn, fcut,
               tauox, tauoy, tauwix, tauwiy, tauwnx, tauwny, phiaw, charn, tws, phioc,
               whitecap, phibbl, taubbl, tauice, phice, tauocx, tauocy, wnmean, fpi, shave,
               nullptr, nullptr, 0, 0, 0, 0, 1, nullptr, 0, 0, 0);
}

// ww_srce_batch, called by W3KOKKOS_SRCE_BATCH (w3kokkosmd.F90 on the fork) with
// its pack buffers; IP is the packed index of sea point JSEA (ISEA from
// INIT_GET_ISEA), the points in JSEA order.
// | C         | Fortran                          | Type          | Intent | Shape            |
// | igrid     | IGRID                            | int           | in     |                  |
// | it        | IT                               | int           | in     |                  |
// | inflags24 | INFLAGS2(4) as 0/1               | int           | in     |                  |
// | flogrd57  | FLOGRD(5,7) as 0/1               | int           | in     |                  |
// | flogrd58  | FLOGRD(5,8) as 0/1               | int           | in     |                  |
// | dtg       | DTG (W3WAVE's, 1. when IT = 0)   | float         | in     |                  |
// | npts      | active points of the step        | int           | in     |                  |
// | spec      | BSPEC(:,IP)  = VA(:,JSEA)        | float*        | inout  | nspec x npts     |
// | wn1       | BWN1(:,IP)   = WN(1:NK,ISEA)     | const float*  | in     | nk x npts        |
// | cg1       | BCG1(:,IP)   = CG(1:NK,ISEA)     | const float*  | in     | nk x npts        |
// | pin       | BPIN(:,IP): DW, U10, U10D, AS,   | const float*  | in     | NPIN x npts      |
// |           |   ICE, RHOAIR, ASF of ISEA       |               |        |                  |
// | psc       | BPSC(:,IP): UST, USTDIR (ISEA);  | float*        | inout  | NPSC x npts      |
// |           |   TAUWX .. WNMEAN (JSEA), in the |               |        |                  |
// |           |   order of WwSrceBatchScal       |               |        |                  |
// | whitecap  | BWC(:,IP) = WHITECAP(JSEA,1:4)   | float*        | inout  | 4 x npts         |
// | taubbl    | BTB(:,IP) = TAUBBL(JSEA,1:2)     | float*        | inout  | 2 x npts         |
// | tauice    | BTI(:,IP) = TAUICE(JSEA,1:2)     | float*        | inout  | 2 x npts         |
// | shave     | BSH(IP), SHAVEIO as 0/1          | int*          | out    | npts             |
void ww_srce_batch(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                   int npts, float* spec, const float* wn1, const float* cg1,
                   const float* pin, float* psc, float* whitecap, float* taubbl,
                   float* tauice, int* shave) {
  try {
    const auto it_g = grids().find(igrid);
    if (it_g == grids().end() || !Kokkos::is_initialized()) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED, "ww_srce_batch before ww_srce_init for this grid");
      return;
    }
    if (npts < 0 || (npts > 0 && (spec == nullptr || wn1 == nullptr || cg1 == nullptr ||
                                  pin == nullptr || psc == nullptr || whitecap == nullptr ||
                                  taubbl == nullptr || tauice == nullptr || shave == nullptr))) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch: npts < 0 or a null array");
      return;
    }
    g_batch_calls.fetch_add(1, std::memory_order_relaxed);
    if (npts == 0) {
      ok();
      return;
    }
    GridCtx& g = it_g->second;
    if (g.p.ic4 || g.p.bt4 || g.p.ic1 || g.p.is1) {
      set_error(WW_KOKKOS_ERR_UNSUPPORTED,
                "BT4, IC1, IC4, and IS1 source terms require the resident batch");
      return;
    }
    snl1::Config nc;
    snl1::Tables nt;
    snl1::RealView1D nsig;
    st4::Params q;
    st4::Fields f;
    // Read at every call, as ww_srce() does (the ST4 module state).
    if (!snl1::grid_state(igrid, nc, nt, nsig) || !st4::grid_state(igrid, q, f)) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED,
                "ww_srce_batch: the DIA or ST4 context of this grid is gone");
      return;
    }
    const long long per_point = batch_bytes_per_point(g, true);
    long long fit = batch_cap_bytes() / per_point;
    if (fit < 1) fit = 1;
    const int chunk = static_cast<int>(fit < npts ? fit : npts);
    batch_reserve(g, chunk, true);
    const BatchStep c{it, inflags24, flogrd57, flogrd58, dtg};
#if defined(WW_SRCE_SERIAL_NESTED)
    ww::timers::Region t_call("srce.batch.call", !nested_in_openmp());
#else
    ww::timers::Region t_call("srce.batch.call");
#endif
    for (int n0 = 0; n0 < npts; n0 += chunk) {
      const int n = (npts - n0 < chunk) ? npts - n0 : chunk;
#if defined(WW_SRCE_SERIAL_NESTED)
      if (nested_in_openmp())
        run_batch<Kokkos::Serial>(g, q, f, nc, nt, nsig, c, n0, n, spec, wn1, cg1, pin, psc,
                                  whitecap, taubbl, tauice, shave);
      else
#endif
        run_batch<Kokkos::DefaultExecutionSpace>(g, q, f, nc, nt, nsig, c, n0, n, spec, wn1,
                                                 cg1, pin, psc, whitecap, taubbl, tauice, shave);
      g_batch_launches.fetch_add(1, std::memory_order_relaxed);
    }
    g_batch_points.fetch_add(npts, std::memory_order_relaxed);
    g_count.fetch_add(npts, std::memory_order_relaxed);
    ok();
  } catch (const std::bad_alloc& e) {
    set_error(WW_KOKKOS_ERR_RUNTIME, e.what());
  } catch (const std::exception& e) {
    set_error(WW_KOKKOS_ERR_KERNEL, e.what());
  } catch (...) {
    set_error(WW_KOKKOS_ERR_KERNEL, "ww_srce_batch: unknown exception");
  }
}

// ww_srce_batch_va (resident_c.hpp), called by W3KOKKOS_SRCE_BATCH on the fork branch
// ww3-gpu/kokkos-pnt: ww_srce_batch with the spectra read and written in the resident
// VA (WFIP-0005 unit 2). The arguments are ww_srce_batch's, spec replaced by:
// | C         | Fortran                          | Type          | Intent | Shape            |
// | va        | VA(1,0) (W3WDATMD)               | float*        | inout  | nspec x nsealm+1 |
// | nspec     | SIZE(VA,1)                       | int           | in     |                  |
// | nsealm    | UBOUND(VA,2)                     | int           | in     |                  |
// | jsea      | BJSEA(IP) = JSEA of point IP     | const int*    | in     | npts             |
// The host VA is neither read nor written here: ww::resident::device_va copies it to the
// device only when the host holds the newer bits, and the state is DEVICE afterwards.
// The other arrays (WFIP-0005 unit 4): on a backend that reads host memory (Serial, OpenMP)
// the kernel reads and writes them in place, with no copy. On a device each keeps its batch
// buffer between calls and, when the step runs in one launch, is copied in only when its bits
// differ from those the buffer holds (a host shadow compared with memcmp; for PSC, WC, TB, TI,
// which the kernel writes, the bits copied back). So WN, CG (rewritten by W3ULEV), the
// forcing of BPIN and the packed state cross only on the steps where the host changed them,
// and no writer of them in WW3 has to be listed for the device copy to stay current. PSC, WC,
// TB, TI and SHAVE still come back at every call: W3KOKKOS_SRCE_BATCH unpacks them into
// W3ADATMD, which the output and the next step read on the host.
void ww_srce_batch_ext_va(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                          float* va, int nspec, int nsealm, int npts, const int* jsea,
                          const float* wn1, const float* cg1, const float* pin, float* psc,
                          float* whitecap, float* taubbl, float* tauice, int* shave,
                          const ww_srce_ref1_point* ref1, const std::int8_t* iobpd,
                          const float* ic4, int ice_flags,
                          const float* bt4_in, float* bedform,
                          const float* ic1_in, int ic1_inflag) {
  try {
    const auto it_g = grids().find(igrid);
    if (it_g == grids().end() || !Kokkos::is_initialized()) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED, "ww_srce_batch_va before ww_srce_init for this grid");
      return;
    }
    if (npts < 0 || (npts > 0 && (va == nullptr || jsea == nullptr || wn1 == nullptr ||
                                  cg1 == nullptr || pin == nullptr || psc == nullptr ||
                                  whitecap == nullptr || taubbl == nullptr ||
                                  tauice == nullptr || shave == nullptr))) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch_va: npts < 0 or a null array");
      return;
    }
    GridCtx& g = it_g->second;
    if (npts > 0 && (g.p.ic4 != (ic4 != nullptr))) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch_ext_va: inconsistent IC4 inputs");
      return;
    }
    if (npts > 0 && (g.p.bt4 != (bt4_in != nullptr && bedform != nullptr))) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch_ext_va: inconsistent BT4 inputs");
      return;
    }
    if (npts > 0 && (g.p.ic1 != (ic1_in != nullptr))) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch_ext_va: inconsistent IC1 inputs");
      return;
    }
    if (npts > 0 && ((g.p.ref1 && (!ref1 || !iobpd)) || (!g.p.ref1 && (ref1 || iobpd)))) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch_ref1_va: inconsistent REF1 inputs");
      return;
    }
    if (nspec != g.p.nspec || npts > nsealm) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch_va: SIZE(VA,1) != NSPEC or NPTS > NSEALM");
      return;
    }
    for (int k = 0; k < npts; ++k) {
      if (jsea[k] < 1 || jsea[k] > nsealm) {
        set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch_va: a JSEA outside 1..NSEALM");
        return;
      }
    }
    g_batch_calls.fetch_add(1, std::memory_order_relaxed);
    if (npts == 0) {
      ok();
      return;
    }
    snl1::Config nc;
    snl1::Tables nt;
    snl1::RealView1D nsig;
    st4::Params q;
    st4::Fields f;
    // Read at every call, as ww_srce() does (the ST4 module state).
    if (!snl1::grid_state(igrid, nc, nt, nsig) || !st4::grid_state(igrid, q, f)) {
      set_error(WW_KOKKOS_ERR_NOT_INITIALISED,
                "ww_srce_batch_va: the DIA or ST4 context of this grid is gone");
      return;
    }
#if defined(WW_SRCE_SERIAL_NESTED)
    ww::timers::Region t_call("srce.batch.call", !nested_in_openmp());
#else
    ww::timers::Region t_call("srce.batch.call");
#endif
    ww::resident::DevVa dva;
    const int rc = ww::resident::device_va(igrid, va, nspec, nsealm, dva);
    if (rc != WW_KOKKOS_OK) {
      set_error(rc, "ww_srce_batch_va: the resident VA refused this call");
      return;
    }
    if (dva.stride(1) != static_cast<size_t>(nspec)) {
      set_error(WW_KOKKOS_ERR_BAD_SHAPE, "ww_srce_batch_va: the resident VA is padded");
      return;
    }
    const long long per_point = batch_bytes_per_point(g, false);
    long long fit = batch_cap_bytes() / per_point;
    if (fit < 1) fit = 1;
    const int chunk = static_cast<int>(fit < npts ? fit : npts);
    batch_reserve(g, chunk, false);
    const BatchStep c{it, inflags24, flogrd57, flogrd58, dtg};
    for (int n0 = 0; n0 < npts; n0 += chunk) {
      const int n = (npts - n0 < chunk) ? npts - n0 : chunk;
#if defined(WW_SRCE_SERIAL_NESTED)
      if (nested_in_openmp())
        run_batch<Kokkos::Serial>(g, q, f, nc, nt, nsig, c, n0, n, nullptr, wn1, cg1, pin, psc,
                                  whitecap, taubbl, tauice, shave, &dva, jsea, false, ref1, iobpd,
                                  ic4, ice_flags, bt4_in, bedform, ic1_in, ic1_inflag);
      else
#endif
        run_batch<Kokkos::DefaultExecutionSpace>(g, q, f, nc, nt, nsig, c, n0, n, nullptr, wn1,
                                                 cg1, pin, psc, whitecap, taubbl, tauice, shave,
                                                 &dva, jsea, n0 == 0 && n == npts, ref1, iobpd,
                                                 ic4, ice_flags, bt4_in, bedform, ic1_in,
                                                 ic1_inflag);
      g_batch_launches.fetch_add(1, std::memory_order_relaxed);
    }
    ww::resident::device_written(igrid);
    g_batch_points.fetch_add(npts, std::memory_order_relaxed);
    g_count.fetch_add(npts, std::memory_order_relaxed);
    ok();
  } catch (const Ic4InputError&) {
    set_error(201, "W3SIC4: ICE PARAMETERS REQUIRED BUT NOT SELECTED");
  } catch (const Ic1InputError&) {
    set_error(ic1_detail::kExtcde, "W3SIC1: ICE PARAMETER 1 REQUIRED BUT NOT SELECTED");
  } catch (const std::bad_alloc& e) {
    set_error(WW_KOKKOS_ERR_RUNTIME, e.what());
  } catch (const std::exception& e) {
    set_error(WW_KOKKOS_ERR_KERNEL, e.what());
  } catch (...) {
    set_error(WW_KOKKOS_ERR_KERNEL, "ww_srce_batch_va: unknown exception");
  }
}

void ww_srce_batch_ice_va(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                          float* va, int nspec, int nsealm, int npts, const int* jsea,
                          const float* wn1, const float* cg1, const float* pin, float* psc,
                          float* whitecap, float* taubbl, float* tauice, int* shave,
                          const ww_srce_ref1_point* ref1, const std::int8_t* iobpd,
                          const float* ic4, int ice_flags) {
  ww_srce_batch_ext_va(igrid, it, inflags24, flogrd57, flogrd58, dtg, va, nspec, nsealm,
                       npts, jsea, wn1, cg1, pin, psc, whitecap, taubbl, tauice, shave,
                       ref1, iobpd, ic4, ice_flags, nullptr, nullptr, nullptr, 0);
}

void ww_srce_batch_ref1_va(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                      float* va, int nspec, int nsealm, int npts, const int* jsea,
                      const float* wn1, const float* cg1, const float* pin, float* psc,
                      float* whitecap, float* taubbl, float* tauice, int* shave,
                           const ww_srce_ref1_point* ref1, const std::int8_t* iobpd) {
  ww_srce_batch_ice_va(igrid, it, inflags24, flogrd57, flogrd58, dtg, va, nspec, nsealm,
                       npts, jsea, wn1, cg1, pin, psc, whitecap, taubbl, tauice, shave,
                       ref1, iobpd, nullptr, 0);
}

void ww_srce_batch_va(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                      float* va, int nspec, int nsealm, int npts, const int* jsea,
                      const float* wn1, const float* cg1, const float* pin, float* psc,
                      float* whitecap, float* taubbl, float* tauice, int* shave) {
  ww_srce_batch_ref1_va(igrid, it, inflags24, flogrd57, flogrd58, dtg, va, nspec, nsealm,
                       npts, jsea, wn1, cg1, pin, psc, whitecap, taubbl, tauice, shave,
                       nullptr, nullptr);
}

int ww_srce_enabled(void) { return flags().srce ? 1 : 0; }

int ww_srce_last_error(void) { return g_last_error.load(std::memory_order_relaxed); }

}  // extern "C"
