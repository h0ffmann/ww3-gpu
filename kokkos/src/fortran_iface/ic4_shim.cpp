// SPDX-License-Identifier: MIT
#include "ww_kokkos/srce_ic4.hpp"
#include "ww_kokkos/srce_params.hpp"
#include "fortran_iface/ww_kokkos_c.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>


namespace {
using namespace ww::srce;
std::atomic<long long> points{0};

bool count_enabled() {
  static const bool enabled = [] {
    const char* flag = std::getenv("WW_KOKKOS_IC4_COUNT");
    if (!flag || std::strcmp(flag, "1") != 0) return false;
    std::atexit([] { std::fprintf(stderr, "ww_kokkos: W3SIC4 points: %lld\n", points.load()); });
    return true;
  }();
  return enabled;
}

template <class E>
int run(const Params& p, const Ic4Params& ic, const Ic4Point& point,
        const float* sig, const float* dden, const int* mapwn,
        const float* a, const float* cg, float* s, float* d) {
  if constexpr (Kokkos::SpaceAccessibility<E, Kokkos::HostSpace>::accessible) {
    std::vector<float> work(p.nk);
    return w3sic4_point(p, ic, point, sig + 1, sig[0], sig[p.nk + 1],
                       dden, mapwn, a, cg, s, d, work.data());
  } else {
    using Mem = typename E::memory_space;
    using F = Kokkos::View<float*, Mem>;
    using I = Kokkos::View<int*, Mem>;
    const E exec;
    const F dsig("ic4.sig", p.nk + 2), dd("ic4.dden", p.nk), da("ic4.a", p.nspec),
        dcg("ic4.cg", p.nk), ds("ic4.s", p.nspec), ddiag("ic4.d", p.nspec), work("ic4.work", p.nk);
    const I dm("ic4.mapwn", p.nspec), result("ic4.status", 1);
    using HF = Kokkos::View<const float*, Kokkos::HostSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
    using HI = Kokkos::View<const int*, Kokkos::HostSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
    Kokkos::deep_copy(exec, dsig, HF(sig, p.nk + 2));
    Kokkos::deep_copy(exec, dd, HF(dden, p.nk));
    Kokkos::deep_copy(exec, dm, HI(mapwn, p.nspec));
    Kokkos::deep_copy(exec, da, HF(a, p.nspec));
    Kokkos::deep_copy(exec, dcg, HF(cg, p.nk));
    Kokkos::parallel_for("W3SIC4", Kokkos::RangePolicy<E>(exec, 0, 1), KOKKOS_LAMBDA(int) {
      result(0) = w3sic4_point(p, ic, point, dsig.data() + 1, dsig(0), dsig(p.nk + 1),
                              dd.data(), dm.data(), da.data(), dcg.data(), ds.data(),
                              ddiag.data(), work.data());
    });
    exec.fence("W3SIC4");
    const auto status = Kokkos::create_mirror_view_and_copy(Kokkos::HostSpace(), result);
    if (status(0) == 0) {
      using Out = Kokkos::View<float*, Kokkos::HostSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>>;
      Kokkos::deep_copy(exec, Out(s, p.nspec), ds);
      Kokkos::deep_copy(exec, Out(d, p.nspec), ddiag);
      exec.fence("W3SIC4 results");
    }
    return status(0);
  }
}
}  // namespace

extern "C" int ww_ic4_point(int nk, int nth, int nspec, int method,
                            const float* ki, const float* fc, const float* cn, float fmin,
                            float kibk, const float* icecoef, const int* inflags,
                            const float* sig, const float* dden, const int* mapwn,
                            const float* a, const float* cg, float* s, float* d) {
  if (!Kokkos::is_initialized()) return WW_KOKKOS_ERR_NOT_INITIALISED;
  if (nk < 1 || nth < 1 || static_cast<long long>(nk) * nth != nspec ||
      !ki || !fc || !cn || !icecoef || !inflags || !sig || !dden || !mapwn || !a || !cg || !s || !d)
    return WW_KOKKOS_ERR_BAD_SHAPE;
  Params p{};
  p.nk = nk;
  p.nth = nth;
  p.nspec = nspec;
  Ic4Params ic{};
  ic.ic4method = method;
  std::copy_n(ki, kNic4, ic.ki);
  std::copy_n(fc, kNic4, ic.fc);
  std::copy_n(cn, kNic42, ic.cn);
  ic.fmin = fmin;
  ic.kibk = kibk;
  Ic4Point point{};
  std::copy_n(icecoef, 7, point.icecoef);
  for (int j = 0; j < 5; ++j) point.inflags[j] = inflags[j] != 0;
  try {
    const int result = run<Kokkos::DefaultExecutionSpace>(p, ic, point, sig, dden, mapwn, a, cg, s, d);
    if (result == 0 && count_enabled()) points.fetch_add(1, std::memory_order_relaxed);
    return result;
  } catch (...) {
    return WW_KOKKOS_ERR_KERNEL;
  }
}
