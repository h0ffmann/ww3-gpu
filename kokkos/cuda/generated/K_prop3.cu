// SPDX-License-Identifier: LGPL-3.0-or-later
// Native launches for the resident shared-memory grid. Included by prop3_shim.cpp.
// Reuse the arithmetic in prop_xyp3.hpp and prop_ktp3.hpp, including serial scans.
namespace native_prop {
using namespace ww::prop;

struct BlockLoops {
  template <class F>
  __device__ void par_nobarrier(int lo, int hi, const F& f) const {
    for (int k = lo + static_cast<int>(threadIdx.x); k < hi; k += static_cast<int>(blockDim.x))
      f(k);
  }
  __device__ void barrier() const { __syncthreads(); }
  template <class F>
  __device__ void par(int lo, int hi, const F& f) const {
    par_nobarrier(lo, hi, f);
    barrier();
  }
  template <class F>
  __device__ void one(const F& f) const {
    if (threadIdx.x == 0) f();
    barrier();
  }
  template <class F>
  __device__ void one_value(const F& f, xyp3_detail::CRange& v) const {
    __shared__ xyp3_detail::CRange result;
    if (threadIdx.x == 0) f(result);
    barrier();
    v = result;
    barrier();
  }
};

__global__ void xyp3(Params p, Grid g, Step s, int k0, const int* lst, Real* wr0,
                     size_t nwr, int* wi0, size_t nwi, size_t nf, int insea, int qoff,
                     Cols col, Real dtg, const int* msta) {
  const int i = static_cast<int>(blockIdx.x);
  const int isp = lst[k0 + i];
  Real* const field = wr0 + static_cast<size_t>(i) * nwr;
  const BlockLoops lp{};
  const int inf = static_cast<int>(nf);
  lp.par(0, inf, [&](int k) { field[k] = Real(0); });
  // MAPSF(:,3) is injective, so the sea points' stores never meet.
  lp.par(1, insea + 1, [&](int isea) {
    const int ixy = g.mapsf[2 * insea + isea - 1];
    field[ixy + qoff] = col.get(isea, k0 + i, isp);
  });
  w3xyp3_loops(lp, p, g, s, isp, dtg, msta, field, field + nf,
               wi0 + static_cast<size_t>(i) * nwi);
}

__global__ void scatter(Grid g, int k0, int m, const int* lst, const Real* wr0,
                        size_t nwr, int insea, int qoff, Cols col, const int* msta) {
  const int isea = static_cast<int>(blockIdx.x * blockDim.x + threadIdx.x) + 1;
  if (isea > insea) return;
  const int ixy = g.mapsf[2 * insea + isea - 1];
  if (msta[ixy - 1] == 0) return;
  for (int i = 0; i < m; ++i)
    col.put(isea, k0 + i, lst[k0 + i],
            wr0[static_cast<size_t>(i) * nwr + static_cast<size_t>(ixy + qoff)]);
}

__global__ void ktp3(Ktp3Params p, Ktp3Grid g, int k0, int m, const int* jsd, const int* isd,
                     const float* psd, Real* w0, size_t nw, float* vad, size_t nspec,
                     const float* cgd, const float* wnd, size_t nk2, int ntimes, int itstep,
                     float facth, float fack, float* cthd, float* ckd) {
  const int i = static_cast<int>(blockIdx.x * blockDim.x + threadIdx.x);
  if (i >= m) return;
  const int j = k0 + i;
  const int js = jsd[j];
  const int is = isd[j];
  const float* const ps = psd + static_cast<size_t>(WW_KTP3_NPSCAL) * j;
  const Ktp3Work w = ktp3_work(w0 + static_cast<size_t>(i) * nw, p.nk, p.nth);
  float* const vcol = vad + static_cast<size_t>(js) * nspec;  // VA(:,JSEA)
  const float* const cgc = cgd + static_cast<size_t>(is) * nk2;  // CG(:,ISEA)
  const float* const wnc = wnd + static_cast<size_t>(is) * nk2;  // WN(:,ISEA)
  Real cth = Real(0), ck = Real(0);
  for (int t = 0; t < ntimes; ++t)
    w3ktp3(p, g, itstep, is, facth, fack, ps[0], cgc, wnc, ps[1], ps[2], ps[3], ps[4],
           ps[5], ps[6], ps[7], ps[8], ps[9], nullptr, nullptr, vcol, cth, ck, w);
  cthd[js - 1] = cth;  // CFLTHMAX(JSEA)
  ckd[js - 1] = ck;    // CFLKMAX(JSEA)
}
}  // namespace native_prop
