// kokkos/src/fortran_iface/resident_shim.cpp
// The resident spectrum of WFIP-0005 (units 1 and 2): one VA context per WW3 grid, the
// sync calls of resident_c.hpp that W3WAVE makes at its host statements of VA, and
// ww::resident::device_va() for the kernel shims (resident_state.hpp).
//
// The Fortran owns VA; this file only copies it whole, host to device or back, when the
// other side holds the newer bits, or (ww_va_host_read_cols, the pnt unit) copies back the few
// columns W3IOPE, W3IOBC ('WRITE') or W3IOTR reads without changing which side is newer, or (ww_va_device_zero_cols, the updv
// unit) repeats on d_va the zeroing of whole columns that W3UICE made on the host. A copy moves bits and computes nothing. Every call
// comes from outside an OpenMP parallel region (the Fortran wrappers refuse one), so the
// contexts and counters need no lock. Views die in Kokkos' finalize hook.
//
// SPDX-License-Identifier: MIT

#include "fortran_iface/resident_c.hpp"
#include "fortran_iface/timers.hpp"
#include "fortran_iface/ww_kokkos_c.hpp"
#include "ww_kokkos/resident_state.hpp"

#include <Kokkos_Core.hpp>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <algorithm>
#include <map>
#include <new>
#include <utility>
#include <vector>

namespace ww::resident {
namespace {

// One column list of the partial read and its buffers. Kept for the run: W3IOPE and W3IOBC ask
// for the same columns at every output time, so each list is allocated once.
struct ColSet {
  std::vector<int> cols;
  Kokkos::View<int*, DeviceSpace> d_cols;
  Kokkos::View<float**, Kokkos::LayoutLeft, DeviceSpace> d_buf;
  Kokkos::View<float**, Kokkos::LayoutLeft, Kokkos::HostSpace> h_buf;
};

struct Ctx {
  float* host = nullptr;
  int nspec = 0, nsealm = -1;
  DevVa d;
  Side side = Side::Host;
  // The partial read: every sorted column list asked for, the most recent first. W3IOTR's list
  // changes with the track; past kMaxColSets lists the oldest is dropped.
  std::vector<ColSet> sets;
  // WW_KOKKOS_VA_CHECK=1: the host bits of VA when the two copies were last made equal, kept up to
  // date by the declared host writes of whole columns (the partial read, the zeroed columns).
  std::vector<float> snap;
  bool snap_ok = false;
  size_t count() const { return static_cast<size_t>(nspec) * static_cast<size_t>(nsealm + 1); }
};

// Never destroyed, as every shim's map: the finalize hook and the printer run from atexit.
std::map<int, Ctx>& grids() {
  static auto* m = new std::map<int, Ctx>();
  return *m;
}

// The column lists a grid keeps buffers for: W3IOPE's and W3IOBC's, which repeat, a few of
// W3IOTR's, which follow the track, and ww3_multi's exchanges (PATCH.md section 26), one list per
// neighbouring grid and direction, read and written at each exchange. Sixteen covers a
// DIST MPI `ww3_multi` run of up to four grids without eviction: under MPI a grid exchanges
// with every other grid in four phases (WMIOBS, WMIOHS, WMIOHG, WMIOES, one list each, plus the
// WMIOEG union and the WMWAVE point-output list, PATCH.md section 38), four lists per
// neighbour plus two. Eviction past this cap only re-allocates the buffers of the dropped
// list (the LRU of col_set); no bit depends on the cache.
constexpr size_t kMaxColSets = 16;

struct Counts {
  long long h2d = 0, d2h = 0, host_reads = 0, host_writes = 0, device_calls = 0;
  long long part_calls = 0, part_d2h = 0, part_cols = 0;
  long long zero_calls = 0, zero_launches = 0, zero_cols = 0, zero_checks = 0;
  long long wrote_calls = 0, wrote_h2d = 0, wrote_cols = 0;
  long long va_checks = 0, poisons = 0;
  long long xch_out = 0, xch_in = 0;
  double xch_out_bytes = 0.0, xch_in_bytes = 0.0;
  double h2d_bytes = 0.0, d2h_bytes = 0.0, spectrum_bytes = 0.0, part_bytes = 0.0;
  double wrote_bytes = 0.0;
};
Counts g_n;
bool g_hooks = false;

bool env_is_one(const char* name) {
  const char* v = std::getenv(name);
  return v != nullptr && std::strcmp(v, "1") == 0;
}
bool resident_diag() {
  static const bool on = env_is_one("WW_KOKKOS_VA_RESIDENT");
  return on;
}
bool check_diag() {
  static const bool on = env_is_one("WW_KOKKOS_VA_CHECK");
  return on;
}
bool poison_diag() {
  static const bool on = env_is_one("WW_KOKKOS_VA_POISON");
  return on;
}
bool count_diag() {
  static const bool on = env_is_one("WW_KOKKOS_VA_COUNT");
  return on;
}

void say(const char* what) { std::fprintf(stderr, "ww_kokkos: %s\n", what); }

void release() {
  for (auto& [igrid, c] : grids()) {
    if (c.side == Side::Device)
      std::fprintf(stderr, "ww_kokkos: VA of grid %d was still newer on the device at finalize\n",
                   igrid);
    c.d = DevVa();
    c.sets.clear();
  }
  grids().clear();
}

void report_at_exit() { ww_va_report(); }

void hooks() {
  if (g_hooks) return;
  g_hooks = true;
  if (Kokkos::is_initialized()) Kokkos::push_finalize_hook(release);
  if (count_diag()) std::atexit(report_at_exit);
}

/// The context of `igrid`, bound to va on the first call; nullptr (and a message) when a
/// later call passes another address or shape (ww3_multi re-points VA through W3SETW).
Ctx* bind(int igrid, float* va, int nspec, int nsealm) {
  if (va == nullptr || nspec <= 0 || nsealm < 0) {
    say("ww_va: a null VA or a negative extent");
    return nullptr;
  }
  hooks();
  Ctx& c = grids()[igrid];
  if (c.host == nullptr) {
    c.host = va;
    c.nspec = nspec;
    c.nsealm = nsealm;
    g_n.spectrum_bytes += static_cast<double>(c.count() * sizeof(float));
    return &c;
  }
  if (c.host != va || c.nspec != nspec || c.nsealm != nsealm) {
    std::fprintf(stderr,
                 "ww_kokkos: ww_va: grid %d's VA moved or changed shape (%p %d x 0:%d, bound "
                 "%p %d x 0:%d); the resident spectrum supports one VA per grid\n",
                 igrid, static_cast<void*>(va), nspec, nsealm, static_cast<void*>(c.host),
                 c.nspec, c.nsealm);
    return nullptr;
  }
  return &c;
}

HostVa host_view(const Ctx& c) { return HostVa(c.host, c.nspec, c.nsealm + 1); }

/// WW_KOKKOS_VA_CHECK=1: the two copies were just made equal; remember the host's bits.
void snapshot(Ctx& c) {
  if (!check_diag()) return;
  c.snap.assign(c.host, c.host + c.count());
  c.snap_ok = true;
}

/// Columns of `p` (nspec x 0:nsealm, Fortran order) whose bits differ from the snapshot.
long long cols_differ(const Ctx& c, const float* p) {
  const size_t ns = static_cast<size_t>(c.nspec);
  long long bad = 0;
  for (int j = 0; j <= c.nsealm; ++j)
    if (std::memcmp(p + static_cast<size_t>(j) * ns, c.snap.data() + static_cast<size_t>(j) * ns,
                    ns * sizeof(float)) != 0)
      ++bad;
  return bad;
}

/// WW_KOKKOS_VA_CHECK=1, at every sync call before it copies anything: what the state claims
/// must hold. Unless the state is HOST (a declared host write), the host VA still holds the
/// bits of the last sync, so a host statement that wrote VA with no W3KOKKOS_VA_HOST_WRITE
/// before it is caught at the next call; and with BOTH, d_va holds them too, so a kernel that
/// wrote d_va with no device_written is caught. Reads and compares only: no bit moves.
int check(Ctx& c, int igrid, const char* where) {
  if (!check_diag() || !c.snap_ok || c.side == Side::Host) return WW_KOKKOS_OK;
  ++g_n.va_checks;
  const long long host_bad = cols_differ(c, c.host);
  if (host_bad != 0) {
    std::fprintf(stderr,
                 "ww_kokkos: WW_KOKKOS_VA_CHECK: at %s, %lld columns of the host VA of grid %d "
                 "changed since the last sync, and no W3KOKKOS_VA_HOST_WRITE declared it\n",
                 where, host_bad, igrid);
    return WW_KOKKOS_ERR_KERNEL;
  }
  if (c.side == Side::Both && c.d.data() != nullptr) {
    const auto h = Kokkos::create_mirror_view_and_copy(Kokkos::HostSpace(), c.d);
    const long long dev_bad = cols_differ(c, h.data());
    if (dev_bad != 0) {
      std::fprintf(stderr,
                   "ww_kokkos: WW_KOKKOS_VA_CHECK: at %s, %lld columns of d_va of grid %d differ "
                   "from the host VA while the state says both copies are equal (a kernel wrote "
                   "d_va and did not mark it)\n",
                   where, dev_bad, igrid);
      return WW_KOKKOS_ERR_KERNEL;
    }
  }
  return WW_KOKKOS_OK;
}

void allocate(Ctx& c) {
  if (c.d.data() != nullptr) return;
  c.d = DevVa(Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_va.d_va"), c.nspec,
              c.nsealm + 1);
}

void h2d(Ctx& c) {
  allocate(c);
  ww::timers::Region t("va.h2d");
  Kokkos::deep_copy(c.d, host_view(c));
  Kokkos::fence("ww_va.h2d");
  ++g_n.h2d;
  g_n.h2d_bytes += static_cast<double>(c.count() * sizeof(float));
  c.side = Side::Both;
  snapshot(c);
}

void d2h(Ctx& c) {
  ww::timers::Region t("va.d2h");
  Kokkos::deep_copy(host_view(c), c.d);
  Kokkos::fence("ww_va.d2h");
  ++g_n.d2h;
  g_n.d2h_bytes += static_cast<double>(c.count() * sizeof(float));
  c.side = Side::Both;
  snapshot(c);
}

/// The host side of the protocol: the newer bits onto the Fortran array, then HOST if the
/// statement writes it.
int host_sync(int igrid, float* va, int nspec, int nsealm, bool write) {
  ww::timers::Region t("va.host.call");
  Ctx* c = bind(igrid, va, nspec, nsealm);
  if (c == nullptr) return WW_KOKKOS_ERR_BAD_SHAPE;
  if (const int rc = check(*c, igrid, write ? "a host write" : "a host read"); rc != WW_KOKKOS_OK)
    return rc;
  if (resident_diag()) {
    if (!Kokkos::is_initialized()) return WW_KOKKOS_ERR_NOT_INITIALISED;
    if (c->side == Side::Host) h2d(*c);
    d2h(*c);
  } else if (c->side == Side::Device) {
    d2h(*c);
  }
  if (write) {
    c->side = Side::Host;
    c->snap_ok = false;
  }
  return WW_KOKKOS_OK;
}

/// The buffers of the sorted column list `want` (n > 0 columns), moved to the front of the
/// grid's lists; allocated on its first use, dropping the oldest list past kMaxColSets. The
/// partial reads and the partial writes share the lists.
ColSet& col_set(Ctx& c, const std::vector<int>& want) {
  const int n = static_cast<int>(want.size());
  const auto hit =
      std::find_if(c.sets.begin(), c.sets.end(), [&](const ColSet& s) { return s.cols == want; });
  if (hit != c.sets.end()) {
    std::rotate(c.sets.begin(), hit, hit + 1);
  } else {
    ColSet s;
    s.cols = want;
    s.d_cols = Kokkos::View<int*, DeviceSpace>(
        Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_va.cols"), n);
    Kokkos::deep_copy(s.d_cols, Kokkos::View<const int*, Kokkos::HostSpace,
                                             Kokkos::MemoryTraits<Kokkos::Unmanaged>>(
                                    s.cols.data(), n));
    s.d_buf = Kokkos::View<float**, Kokkos::LayoutLeft, DeviceSpace>(
        Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_va.cols_buf"), c.nspec, n);
    s.h_buf = Kokkos::View<float**, Kokkos::LayoutLeft, Kokkos::HostSpace>(
        Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_va.cols_host"), c.nspec, n);
    if (c.sets.size() >= kMaxColSets) c.sets.pop_back();
    c.sets.insert(c.sets.begin(), std::move(s));
  }
  return c.sets.front();
}

/// The partial read: d_va(:, cols) gathered into d_buf on the device, one copy of d_buf back,
/// and its columns stored into the Fortran array. Bits move and nothing is computed, so each
/// host column copied holds what ww_va_host_read would have put there. The state is left as it
/// was: the other host columns are as stale as before.
int host_read_cols(int igrid, float* va, int nspec, int nsealm, int ncol, const int* cols) {
  ww::timers::Region t("va.host.cols");
  Ctx* c = bind(igrid, va, nspec, nsealm);
  if (c == nullptr) return WW_KOKKOS_ERR_BAD_SHAPE;
  if (ncol < 0 || (ncol > 0 && cols == nullptr)) return WW_KOKKOS_ERR_BAD_SHAPE;
  std::vector<int> want(cols, cols + ncol);
  std::sort(want.begin(), want.end());
  want.erase(std::unique(want.begin(), want.end()), want.end());
  if (!want.empty() && (want.front() < 0 || want.back() > nsealm)) {
    say("ww_va_host_read_cols: a column outside 0..NSEALM");
    return WW_KOKKOS_ERR_BAD_SHAPE;
  }
  if (const int rc = check(*c, igrid, "a partial host read"); rc != WW_KOKKOS_OK) return rc;
  if (resident_diag()) {
    if (!Kokkos::is_initialized()) return WW_KOKKOS_ERR_NOT_INITIALISED;
    if (c->side == Side::Host) h2d(*c);
  } else if (c->side != Side::Device) {
    return WW_KOKKOS_OK;  // the host already holds the newer bits of every column
  }
  if (want.empty()) return WW_KOKKOS_OK;
  const int n = static_cast<int>(want.size());
  ColSet& cs = col_set(*c, want);
  {
    ww::timers::Region tc("va.d2h.cols");
    const DevVa d = c->d;
    const auto dc = cs.d_cols;
    const auto buf = cs.d_buf;
    const size_t ns = static_cast<size_t>(nspec);
    Kokkos::parallel_for(
        "ww_va.gather_cols", Kokkos::RangePolicy<>(0, ns * static_cast<size_t>(n)),
        KOKKOS_LAMBDA(const size_t i) {
          const size_t k = i / ns, s = i % ns;
          buf(s, k) = d(s, dc(k));
        });
    Kokkos::deep_copy(cs.h_buf, buf);
    Kokkos::fence("ww_va.d2h_cols");
  }
  for (int k = 0; k < n; ++k)
    std::memcpy(c->host + static_cast<size_t>(cs.cols[k]) * static_cast<size_t>(nspec),
                &cs.h_buf(0, k), static_cast<size_t>(nspec) * sizeof(float));
  // The host columns just copied are part of what the host holds now.
  if (c->snap_ok)
    for (int k = 0; k < n; ++k)
      std::memcpy(c->snap.data() + static_cast<size_t>(cs.cols[k]) * static_cast<size_t>(nspec),
                  &cs.h_buf(0, k), static_cast<size_t>(nspec) * sizeof(float));
  ++g_n.part_d2h;
  g_n.part_cols += n;
  g_n.part_bytes += static_cast<double>(static_cast<size_t>(n) * static_cast<size_t>(nspec) *
                                        sizeof(float));
  return WW_KOKKOS_OK;
}

/// The partial write: after host statements that wrote the columns cols of VA and no other
/// (ww3_multi's nesting and equal-rank updates, PATCH.md section 26), those host columns packed
/// into the list's h_buf, one copy of it to d_buf, and a scatter into d_va. Bits move and nothing is
/// computed, so each device column holds the host column's bits. The state is left as it was:
/// with DEVICE the other device columns are still the newer ones, with BOTH both copies are equal
/// again, and with HOST d_va is stale anyway and nothing moves.
int host_wrote_cols(int igrid, float* va, int nspec, int nsealm, int ncol, const int* cols) {
  ww::timers::Region t("va.host.wcols");
  Ctx* c = bind(igrid, va, nspec, nsealm);
  if (c == nullptr) return WW_KOKKOS_ERR_BAD_SHAPE;
  if (ncol < 0 || (ncol > 0 && cols == nullptr)) return WW_KOKKOS_ERR_BAD_SHAPE;
  std::vector<int> want(cols, cols + ncol);
  std::sort(want.begin(), want.end());
  want.erase(std::unique(want.begin(), want.end()), want.end());
  if (!want.empty() && (want.front() < 0 || want.back() > nsealm)) {
    say("ww_va_host_wrote_cols: a column outside 0..NSEALM");
    return WW_KOKKOS_ERR_BAD_SHAPE;
  }
  const size_t ns = static_cast<size_t>(nspec);
  // The listed columns are declared written: the snapshot takes their new host bits first, so
  // the check below still catches a column the host wrote and the list misses.
  if (c->snap_ok)
    for (const int j : want)
      std::memcpy(c->snap.data() + static_cast<size_t>(j) * ns,
                  c->host + static_cast<size_t>(j) * ns, ns * sizeof(float));
  if (const int rc = check(*c, igrid, "a partial host write"); rc != WW_KOKKOS_OK) return rc;
  if (c->side == Side::Host || want.empty()) {
    if (resident_diag() && c->side == Side::Host) {
      if (!Kokkos::is_initialized()) return WW_KOKKOS_ERR_NOT_INITIALISED;
      h2d(*c);
    }
    return WW_KOKKOS_OK;
  }
  if (!Kokkos::is_initialized()) return WW_KOKKOS_ERR_NOT_INITIALISED;
  const int n = static_cast<int>(want.size());
  ColSet& cs = col_set(*c, want);
  for (int k = 0; k < n; ++k)
    std::memcpy(&cs.h_buf(0, k), c->host + static_cast<size_t>(cs.cols[k]) * ns,
                ns * sizeof(float));
  {
    ww::timers::Region tc("va.h2d.cols");
    Kokkos::deep_copy(cs.d_buf, cs.h_buf);
    const DevVa d = c->d;
    const auto dc = cs.d_cols;
    const auto buf = cs.d_buf;
    Kokkos::parallel_for(
        "ww_va.scatter_cols", Kokkos::RangePolicy<>(0, ns * static_cast<size_t>(n)),
        KOKKOS_LAMBDA(const size_t i) {
          const size_t k = i / ns, s = i % ns;
          d(s, dc(k)) = buf(s, k);
        });
    Kokkos::fence("ww_va.h2d_cols");
  }
  ++g_n.wrote_h2d;
  g_n.wrote_cols += n;
  g_n.wrote_bytes += static_cast<double>(static_cast<size_t>(n) * ns * sizeof(float));
  if (resident_diag()) d2h(*c);  // a column the host wrote and the list missed is overwritten
  return WW_KOKKOS_OK;
}

/// The device side of a host statement that set whole columns of VA to 0 and wrote nothing else:
/// the same statement, VA(:,JSEA) = 0., on d_va. A store of +0.0f, so the device column holds
/// the bits of the host column. HOST: the host write is the newer one and d_va is stale anyway.
int device_zero_cols(int igrid, float* va, int nspec, int nsealm, int ncol, const int* cols) {
  ww::timers::Region t("va.zero.cols");
  Ctx* c = bind(igrid, va, nspec, nsealm);
  if (c == nullptr) return WW_KOKKOS_ERR_BAD_SHAPE;
  if (ncol < 0 || (ncol > 0 && cols == nullptr)) return WW_KOKKOS_ERR_BAD_SHAPE;
  for (int k = 0; k < ncol; ++k)
    if (cols[k] < 0 || cols[k] > nsealm) {
      say("ww_va_device_zero_cols: a column outside 0..NSEALM");
      return WW_KOKKOS_ERR_BAD_SHAPE;
    }
  if (c->side == Side::Host) return WW_KOKKOS_OK;
  if (!Kokkos::is_initialized()) return WW_KOKKOS_ERR_NOT_INITIALISED;
  const size_t ns = static_cast<size_t>(nspec);
  if (ncol > 0) {
    Kokkos::View<int*, DeviceSpace> dc(
        Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_va.zero"), ncol);
    Kokkos::deep_copy(
        dc, Kokkos::View<const int*, Kokkos::HostSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>>(
                cols, ncol));
    const DevVa d = c->d;
    Kokkos::parallel_for(
        "ww_va.zero_cols", Kokkos::RangePolicy<>(0, ns * static_cast<size_t>(ncol)),
        KOKKOS_LAMBDA(const size_t i) { d(i % ns, dc(i / ns)) = 0.0f; });
    Kokkos::fence("ww_va.zero_cols");
    ++g_n.zero_launches;
    g_n.zero_cols += ncol;
  }
  // The listed columns are 0 on both sides now (the host statement wrote them, declared by
  // ww_va_host_update); a column it zeroed and the list missed shows at the next check.
  if (c->snap_ok)
    for (int k = 0; k < ncol; ++k)
      std::fill_n(c->snap.data() + static_cast<size_t>(cols[k]) * ns, ns, 0.0f);
  if (resident_diag()) {
    // ww_va_host_update made the two copies equal before the host statement, so now they must
    // be equal again: a column the list missed is 0 on the host only, a wrong kernel shows too.
    Kokkos::View<float**, Kokkos::LayoutLeft, Kokkos::HostSpace> back(
        Kokkos::view_alloc(Kokkos::WithoutInitializing, "ww_va.zero_check"), c->nspec,
        c->nsealm + 1);
    Kokkos::deep_copy(back, c->d);
    long long bad = 0;
    for (int j = 0; j <= c->nsealm; ++j)
      if (std::memcmp(&back(0, j), c->host + static_cast<size_t>(j) * ns, ns * sizeof(float)) != 0)
        ++bad;
    ++g_n.zero_checks;
    if (bad != 0) {
      std::fprintf(stderr,
                   "ww_kokkos: ww_va_device_zero_cols: %lld columns of VA differ between the host "
                   "and the device after the update of grid %d\n",
                   bad, igrid);
      return WW_KOKKOS_ERR_KERNEL;
    }
  }
  return WW_KOKKOS_OK;
}

template <class F>
int guarded(F&& f) {
  try {
    return f();
  } catch (const std::bad_alloc& e) {
    say(e.what());
    return WW_KOKKOS_ERR_RUNTIME;
  } catch (const std::exception& e) {
    say(e.what());
    return WW_KOKKOS_ERR_KERNEL;
  } catch (...) {
    say("ww_va: unknown exception");
    return WW_KOKKOS_ERR_KERNEL;
  }
}

}  // namespace

int device_va(int igrid, float* va, int nspec, int nsealm, DevVa& out) {
  return guarded([&]() {
    if (!Kokkos::is_initialized()) return static_cast<int>(WW_KOKKOS_ERR_NOT_INITIALISED);
    Ctx* c = bind(igrid, va, nspec, nsealm);
    if (c == nullptr) return static_cast<int>(WW_KOKKOS_ERR_BAD_SHAPE);
    if (const int rc = check(*c, igrid, "a kernel's sync"); rc != WW_KOKKOS_OK) return rc;
    ++g_n.device_calls;
    if (c->side == Side::Host) h2d(*c);
    out = c->d;
    return static_cast<int>(WW_KOKKOS_OK);
  });
}

void device_written(int igrid) {
  const auto it = grids().find(igrid);
  if (it == grids().end() || it->second.d.data() == nullptr) return;
  Ctx& c = it->second;
  c.side = Side::Device;
  if (poison_diag()) {
    // WW_KOKKOS_VA_POISON=1: the host VA is stale now, so make it unusable. A quiet NaN in every
    // element: a host statement that reads VA before the sync it needs (a missing
    // W3KOKKOS_VA_HOST_READ, a column the partial read misses) propagates NaN into the output.
    // The next full sync copies d_va back over it, so a correct run writes the same bits.
    const std::uint32_t bits = 0x7FC0BAD0u;
    float nan;
    std::memcpy(&nan, &bits, sizeof nan);
    std::fill_n(c.host, c.count(), nan);
    c.snap_ok = false;  // the host part of WW_KOKKOS_VA_CHECK cannot hold over a poisoned array
    ++g_n.poisons;
  }
}

void exchange_moved(double out, double in) {
  if (out > 0.0) {
    ++g_n.xch_out;
    g_n.xch_out_bytes += out;
  }
  if (in > 0.0) {
    ++g_n.xch_in;
    g_n.xch_in_bytes += in;
  }
}

}  // namespace ww::resident

using namespace ww::resident;

extern "C" {

int ww_va_host_read(int igrid, float* va, int nspec, int nsealm) {
  ++g_n.host_reads;
  return guarded([&]() { return host_sync(igrid, va, nspec, nsealm, false); });
}

int ww_va_host_write(int igrid, float* va, int nspec, int nsealm) {
  ++g_n.host_writes;
  return guarded([&]() { return host_sync(igrid, va, nspec, nsealm, true); });
}

int ww_va_host_read_cols(int igrid, float* va, int nspec, int nsealm, int ncol,
                         const int* cols) {
  ++g_n.part_calls;
  return guarded([&]() { return host_read_cols(igrid, va, nspec, nsealm, ncol, cols); });
}

int ww_va_host_wrote_cols(int igrid, float* va, int nspec, int nsealm, int ncol,
                          const int* cols) {
  ++g_n.wrote_calls;
  return guarded([&]() { return host_wrote_cols(igrid, va, nspec, nsealm, ncol, cols); });
}

int ww_va_host_update(int igrid, float* va, int nspec, int nsealm) {
  ++g_n.zero_calls;
  return guarded([&]() {
    if (!resident_diag()) {
      // Bind (or check) only: the statement's writes are repeated on d_va afterwards.
      Ctx* c = bind(igrid, va, nspec, nsealm);
      if (c == nullptr) return static_cast<int>(WW_KOKKOS_ERR_BAD_SHAPE);
      return check(*c, igrid, "a host update");
    }
    ++g_n.host_reads;
    return host_sync(igrid, va, nspec, nsealm, false);
  });
}

int ww_va_device_zero_cols(int igrid, float* va, int nspec, int nsealm, int ncol,
                           const int* cols) {
  return guarded([&]() { return device_zero_cols(igrid, va, nspec, nsealm, ncol, cols); });
}

int ww_va_device(int igrid, int write) {
  return guarded([&]() {
    const auto it = grids().find(igrid);
    if (it == grids().end() || !Kokkos::is_initialized())
      return static_cast<int>(WW_KOKKOS_ERR_NOT_INITIALISED);
    Ctx& c = it->second;
    if (const int rc = check(c, it->first, "a kernel's sync"); rc != WW_KOKKOS_OK) return rc;
    ++g_n.device_calls;
    if (c.side == Side::Host) h2d(c);
    if (write != 0) c.side = Side::Device;
    return static_cast<int>(WW_KOKKOS_OK);
  });
}

void ww_va_report(void) {
  constexpr double mb = 1.0e6;
  std::fprintf(stderr,
               "ww_kokkos: Kokkos VA: resident on %s; H2D %lld (%.2f MB), D2H %lld (%.2f MB); "
               "host reads %lld, host writes %lld, device syncs %lld; partial reads %lld, of which "
               "%lld copied %lld columns (%.4f MB); spectrum %.2f MB%s\n",
               Kokkos::DefaultExecutionSpace::name(), g_n.h2d, g_n.h2d_bytes / mb, g_n.d2h,
               g_n.d2h_bytes / mb, g_n.host_reads, g_n.host_writes, g_n.device_calls,
               g_n.part_calls, g_n.part_d2h, g_n.part_cols, g_n.part_bytes / mb,
               g_n.spectrum_bytes / mb,
               resident_diag() ? " (WW_KOKKOS_VA_RESIDENT=1: both copies at every host call)" : "");
  // One count per line, "<name>: <n>", the form scripts/ww3-gpu.sh prints.
  std::fprintf(stderr, "ww_kokkos: VA host-to-device copies: %lld\n", g_n.h2d);
  std::fprintf(stderr, "ww_kokkos: VA device-to-host copies: %lld\n", g_n.d2h);
  std::fprintf(stderr, "ww_kokkos: VA host sync calls: %lld\n", g_n.host_reads + g_n.host_writes);
  std::fprintf(stderr, "ww_kokkos: VA device sync calls: %lld\n", g_n.device_calls);
  std::fprintf(stderr, "ww_kokkos: VA partial host reads: %lld\n", g_n.part_calls);
  std::fprintf(stderr, "ww_kokkos: VA partial device-to-host copies: %lld\n", g_n.part_d2h);
  std::fprintf(stderr, "ww_kokkos: VA partial columns copied: %lld\n", g_n.part_cols);
  std::fprintf(stderr, "ww_kokkos: VA partial host writes: %lld\n", g_n.wrote_calls);
  std::fprintf(stderr, "ww_kokkos: VA partial host-to-device copies: %lld\n", g_n.wrote_h2d);
  std::fprintf(stderr, "ww_kokkos: VA partial columns stored: %lld (%.4f MB)\n", g_n.wrote_cols,
               g_n.wrote_bytes / 1.0e6);
  std::fprintf(stderr, "ww_kokkos: VA host updates repeated on the device: %lld\n", g_n.zero_calls);
  std::fprintf(stderr, "ww_kokkos: VA device zeroing launches: %lld\n", g_n.zero_launches);
  std::fprintf(stderr, "ww_kokkos: VA device columns zeroed: %lld\n", g_n.zero_cols);
  std::fprintf(stderr, "ww_kokkos: VA zeroing checks run: %lld\n",
               g_n.zero_checks);
  std::fprintf(stderr, "ww_kokkos: VA consistency checks run (WW_KOKKOS_VA_CHECK): %lld\n",
               g_n.va_checks);
  std::fprintf(stderr, "ww_kokkos: VA host copies poisoned (WW_KOKKOS_VA_POISON): %lld\n",
               g_n.poisons);
  // The MPI exchange (ADR-0020 decision 4): the model's messages, apart from the syncs above.
  std::fprintf(stderr, "ww_kokkos: VA MPI exchange buffers filled: %lld (%.4f MB)\n", g_n.xch_out,
               g_n.xch_out_bytes / 1.0e6);
  std::fprintf(stderr, "ww_kokkos: VA MPI exchange buffers read: %lld (%.4f MB)\n", g_n.xch_in,
               g_n.xch_in_bytes / 1.0e6);
}

}  // extern "C"
