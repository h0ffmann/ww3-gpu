// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "../src/fortran_iface/prop3_c.hpp"
#include <cfloat>
#include <cmath>
#include <prop_ktp3.hpp>
#include <prop_xyp3.hpp>

namespace full_case {
using ww::Real;

// SHRD keeps the zero column of VA and all spectra on this device.
struct Cols {
  float* va;
  int nspec;
  __device__ Real get(int sea, int, int bin) const {
    return va[static_cast<size_t>(sea) * nspec + bin - 1];
  }
  __device__ void put(int sea, int, int bin, Real value) const {
    va[static_cast<size_t>(sea) * nspec + bin - 1] = value;
  }
};

#include "generated/K_prop3.cu"
}  // namespace full_case
