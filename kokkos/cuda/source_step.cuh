// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#define KOKKOS_INLINE_FUNCTION __host__ __device__ inline
#define KOKKOS_FUNCTION __host__ __device__
#define KOKKOS_FORCEINLINE_FUNCTION __host__ __device__ __forceinline__
#define WW_UNWRAP(...) __VA_ARGS__
#ifdef __CUDA_ARCH__
#define KOKKOS_IF_ON_DEVICE(code) WW_UNWRAP code
#define KOKKOS_IF_ON_HOST(code)
#else
#define KOKKOS_IF_ON_DEVICE(code)
#define KOKKOS_IF_ON_HOST(code) WW_UNWRAP code
#endif
#include <srce_kernel.hpp>
#undef KOKKOS_INLINE_FUNCTION
#undef KOKKOS_FUNCTION
#undef KOKKOS_FORCEINLINE_FUNCTION
#undef KOKKOS_IF_ON_DEVICE
#undef KOKKOS_IF_ON_HOST
#undef WW_UNWRAP

namespace full_case {
// WW3 cd057c92 w3kokkosmd.F90:1631-1754,1928-2119,2305-2573.
// The device owns all pointers. The header views are non-owning and column-major.
struct SourceBindings {
  ww::st4::Fields fields;
  ww::srce::Grid grid;
  ww::snl1::Tables tables;
  ww::snl1::Config config;
};

template <class Spectral>
__global__ void bind_sources(SourceBindings* out, SourceGrid* s, Spectral* g, DiaTables* d) {
  auto& f = out->fields;
  f.sig = {g->sig, shape::freq}; f.sig2 = {s->sig2, shape::bins}; f.dsip = {g->dsip, shape::freq};
  f.dden = {s->dden, shape::nk}; f.dden2 = {s->dden2, shape::bins};
  f.esin = {g->esin, shape::ext}; f.ecos = {g->ecos, shape::ext}; f.th = {s->th, shape::nth};
  f.satweights = {s->satweights, shape::sat, shape::nth}; f.satindices = {s->satindices, shape::sat, shape::nth};
  f.cumulw = {s->cumulw, shape::bins, shape::bins}; f.iktab = {s->iktab, shape::nk, 2000};
  f.dcki = {s->dcki, 2000, 1300}; f.qbi = {s->qbi, 2000, 1300};
  f.taut = {s->taut, 201, 201}; f.tauhft = {s->tauhft, 101, 201};
  f.tauhft2 = {s->tauhft2, 101, 201}; f.fwtable = {s->fwtable, 301};
  out->grid = {g->sig + 1, s->dden, g->ecos, g->esin, g->mapwn};
  out->config = {shape::nk, shape::nth, s->q.xfr, s->q.dth, s->lam, s->snlc1, s->kdcon, s->kdmn,
                 s->snls1, s->snls2, s->snls3, s->fachfe};
  auto& t = out->tables;
  t.nfr = d->nfr; t.nfrhgh = d->nfrhgh; t.nfrchg = d->nfrchg;
  t.nspecx = d->nspecx; t.nspecy = d->nspecy; t.nspec = d->nspec;
  t.dal1 = d->dal1; t.dal2 = d->dal2; t.dal3 = d->dal3;
  for (int j = 0; j < 8; ++j) {
    t.awg[j] = d->awg[j]; t.swg[j] = d->swg[j];
    t.ip[j / 4][j % 4] = {d->ip[j / 4][j % 4], t.nspecx};
    t.im[j / 4][j % 4] = {d->im[j / 4][j % 4], t.nspecx};
    for (int k = 0; k < 2; ++k) t.ic[j][k] = {d->ic[j][k], t.nspec};
  }
  t.af11 = {d->af11, t.nspecx};
}

struct Point {
  ww::srce::PointScalars scalar;
  ww::srce::State state;
  float whitecap[4], bottom[2], ice[2];
  double work[shape::nk];
};

constexpr int dia_length = (shape::change + 1) * shape::nth;
__global__ __launch_bounds__(64) void integrate(const SourceBindings* b, const SourceGrid* src,
    const Dispersion* disp, const float* inputs, float* va, Point* points, int it, float dt,
    float* reals, int nr, int* ints, int ni) {
  const int i = blockIdx.x;
  auto& pt = points[i];
  disp += i;
  const float* x = inputs + i * WW_SRCE_NPIN;
  const ww::srce::PointIn in{it, 0, 0, 0, x[WW_SRCE_IN_D_INP], x[WW_SRCE_IN_U10ABS],
      x[WW_SRCE_IN_U10DIR], x[WW_SRCE_IN_AS], x[WW_SRCE_IN_ICE], dt,
      x[WW_SRCE_IN_DAIR], x[WW_SRCE_IN_COEF]};
  __shared__ float ue[(shape::high + 1) * shape::nth], con[shape::nk];
  __shared__ std::uint64_t context[ww::snl1::kDeviceCtxWords];
  float* work = reals + i * (nr + 6 * dia_length);
  float* sa = work + nr;
  const ww::snl1::TeamScratch scratch{ue, sa, sa + dia_length, nullptr,
      sa + 2 * dia_length, sa + 3 * dia_length, nullptr, sa + 4 * dia_length,
      sa + 5 * dia_length, con, nullptr, context};
  ww::srce::w3srce_team_device<true>(ww_cuda::Block{}, src->p, b->grid, src->q, b->fields,
      b->config, b->tables, b->grid.sig, scratch, in, va + (i + 1) * shape::bins, disp->wn + 1,
      disp->cg + 1, pt.scalar, pt.whitecap, pt.bottom, pt.ice, pt.state, work, ints + i * ni, pt.work);
}
}  // namespace full_case
