// SPDX-License-Identifier: LGPL-3.0-or-later
// Included by iogo_w3outg.hpp. Match the core output kernel's register budget.
static __global__ __launch_bounds__(128, 6) void native_outg(
    w3outg_detail::OutgCorePtrs p, W3OutgScalars s, int nsealm) {
  using namespace w3outg_detail;
  const int j = static_cast<int>(blockIdx.x * blockDim.x + threadIdx.x);
  if (j >= nsealm) return;
  if (j < s.nseal) {
    const OutgOptPtrs opt{};
    const W3OutgLoc loc{};
    w3outg_point_impl<false, false, true>(p, opt, s, loc, j + 1);
  } else {
    w3outg_init_tail(p, s.undef, j);
  }
}
