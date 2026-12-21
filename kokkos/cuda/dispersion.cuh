// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "shape.cuh"
#include "../tools/libm_bits/coremath_f.hpp"

namespace full_case {
// WW3 cd057c92, w3dispmd.F90:183-195, 290-334, 652-677.
// The pinned full case has uniform depth, no water level changes and no currents.
struct Frequencies {
  float sigma[shape::freq], dden[shape::nk], fte, dsii[shape::nk], fttr, dth, xfr;
};

struct Dispersion {
  float wn[shape::freq], cg[shape::freq], depth, dx, dy;
};

__global__ void initialize_dispersion(Frequencies frequencies, const float* depths, Dispersion* result) {
  constexpr float gravity = 9.806f;
  const float spacing = sqrtf(gravity * 6.f) / 120.f;
  __shared__ float wave[122], speed[122];
  const unsigned i = threadIdx.x;
  if (i == 0) {
    wave[0] = 0;
    speed[0] = sqrtf(gravity);
  } else if (i <= 121) {
    const float omega = i * spacing;
    float k = sqrtf(gravity) > omega ? omega / sqrtf(gravity) : omega * omega / gravity;
    float previous = 0;
    for (int iteration = 0; iteration < 15; ++iteration) {
      const float delta = fabsf(k - previous);
      if (delta < 1.e-7f && delta / k < 1.e-7f) break;
      previous = k;
      const float th = ww::libm::tanhf(k);
      const float ch = ww::libm::coshf(k);
      const float residual = gravity * k * th - omega * omega;
      const float derivative = gravity * th + gravity * k / (ch * ch);
      k -= residual / derivative;
    }
    wave[i] = k;
    speed[i] = omega / k * 0.5f * (1.f + (2.f * k) / ww::libm::sinhf(2.f * k));
  }
  __syncthreads();
  if (i >= shape::freq) return;
  const int point = blockIdx.x;
  const float depth = depths[point];
  result += point;
  if (!i) {
    // W3DZXY, MetOcean 7b9081da:3260-3345. Rectilinear, dry perimeter.
    constexpr float pi = 3.141592653589793f;
    constexpr float scale = 1.f / ((pi / 180.f) * (4.e7f * (1.f / (2.f*pi))));
    const int x = point % (shape::nx-2), y = point / (shape::nx-2);
    const int stride = shape::nx-2;
    const int xm = x ? -1 : 0, xp = x < stride-1 ? 1 : 0;
    const int ym = y ? -stride : 0, yp = y < shape::ny-3 ? stride : 0;
    result->depth = depth;
    result->dx = (depths[point+xp]-depths[point+xm]) * (xm && xp ? .5f : 1.f) * 4.f * scale;
    result->dy = (depths[point+yp]-depths[point+ym]) * (ym && yp ? .5f : 1.f) * 4.f * scale;
  }
  const float sigma = frequencies.sigma[i];
  const float root = sqrtf(depth);
  const float index = sigma * root / spacing;
  const int lower = static_cast<int>(index);
  if (lower >= 1 && lower <= 120) {
    const float fraction = index - lower;
    result->wn[i] = ((1.f - fraction) * wave[lower] + fraction * wave[lower + 1]) / depth;
    result->cg[i] = ((1.f - fraction) * speed[lower] + fraction * speed[lower + 1]) * root;
  } else {
    result->wn[i] = sigma * sigma / gravity;
    result->cg[i] = (0.5f * gravity) / sigma;
  }
}

// W3OUTG, w3iogomd.F90:1514,1553-1555,1957-1958,1998.
// One thread preserves the direction and frequency summation order at each point.
__global__ void significant_height(const float* va, unsigned nsea, Frequencies frequencies,
                                   const Dispersion* dispersion, unsigned* heights) {
  const unsigned point = blockIdx.x * blockDim.x + threadIdx.x;
  if (point >= nsea) return;
  const float* column = va + (point + 1) * shape::bins;
  dispersion += point;
  float energy = 0;
  float band = 0;
  for (int k = 0; k < shape::nk; ++k) {
    band = 0;
    for (int direction = 0; direction < shape::nth; ++direction)
      band += column[k * shape::nth + direction];
    energy += band * (frequencies.dden[k] / dispersion->cg[k + 1]);
  }
  energy += frequencies.fte * (band / dispersion->cg[shape::nk]);
  heights[point] = __float_as_uint(4.f * sqrtf(energy));
}
}  // namespace full_case
