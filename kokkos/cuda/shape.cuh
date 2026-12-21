// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
// Compile a fixed allocation profile for either of the two published grids.
namespace shape {
#ifdef WW3_ATLANTIC
constexpr bool month = true;
constexpr int nx = 11, ny = 11, nk = 32, nth = 36;
#else
constexpr bool month = false;
constexpr int nx = 120, ny = 80, nk = 24, nth = 24;
#endif
constexpr int cells = nx * ny, sea = (nx - 2) * (ny - 2);
constexpr int bins = nk * nth, ext = bins + nth, freq = nk + 2;
constexpr int sat = nth - 1, change = nk + 4, high = nk + 7;
constexpr int steps = month ? 3 : 2, interval = month ? 6 : 3;
}
