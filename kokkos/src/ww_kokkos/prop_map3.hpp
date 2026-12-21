// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <Kokkos_Core.hpp>
#include "prop_map3_core.hpp"

namespace ww::prop {
/// The arrays of W3MAP3, 0-based, values 1-based as in the Fortran:
///   MAPSTA(IY,IX), (NY,NX)        -> mapsta((IX-1)*NY + IY-1), flat, extent NY*NX
///                                    (w3gdatmd.F90:1733; flat so that :415-422
///                                    address as the Fortran does)
///   MAPSF(ISEA,J), (NSEA,3)       -> mapsf(ISEA-1, J-1), LayoutLeft
///   MAPX2, MAPY2, MAPAXY (NY*NX)  -> mapx2/mapy2/mapaxy(I-1) (w3adatmd.F90:1439-1441)
///   MAPCXY(NSEA)                  -> mapcxy(ISEA-1) (w3adatmd.F90:1442)
///   MAPTH2((NK+2)*NTH)            -> mapth2(I-1) (w3adatmd.F90:1443, zeroed at
///                                    allocation, :1447)
///   MAPWN2(NSPEC+NTH)             -> mapwn2(I-1) (w3adatmd.F90:1444)
///   counts                        -> kMap3NCounts ints of caller-owned work, the
///                                    Map3Counts fields in order
template <class MemSpace>
struct Map3Views {
  using I1 = Kokkos::View<const int*, Kokkos::LayoutLeft, MemSpace>;
  using I2 = Kokkos::View<const int**, Kokkos::LayoutLeft, MemSpace>;
  using W1 = Kokkos::View<int*, Kokkos::LayoutLeft, MemSpace>;
  I1 mapsta;
  I2 mapsf;
  W1 mapx2, mapy2, mapaxy, mapcxy, mapth2, mapwn2;
  W1 counts;
};

/// W3MAP3: fills v.mapx2, v.mapy2, v.mapaxy, v.mapcxy (when GTYPE < 3) and
/// v.mapth2, v.mapwn2 (when MAPTH2(1) is 0), and returns the counters in c, which
/// keeps the caller's values when GTYPE >= 3. One kernel of one iteration (see
/// the header), then a fence and a copy of the eight counters to the host.
template <class ExecSpace>
void w3map3(const ExecSpace& exec, const Map3Scalars& s,
            const Map3Views<typename ExecSpace::memory_space>& v, Map3Counts& c) {
  const Map3Scalars sc = s;
  const auto mapsta = v.mapsta;
  const auto mapsf = v.mapsf;
  const auto mapx2 = v.mapx2;
  const auto mapy2 = v.mapy2;
  const auto mapaxy = v.mapaxy;
  const auto mapcxy = v.mapcxy;
  const auto mapth2 = v.mapth2;
  const auto mapwn2 = v.mapwn2;
  const auto counts = v.counts;
  Kokkos::parallel_for(
      "w3map3", Kokkos::RangePolicy<ExecSpace>(exec, 0, 1), KOKKOS_LAMBDA(const int) {
        w3map3_body(sc, mapsta, mapsf, mapx2, mapy2, mapaxy, mapcxy, mapth2, mapwn2, counts);
      });
  exec.fence();
  if (sc.gtype >= 3) return;
  int h[kMap3NCounts];
  Kokkos::View<int*, Kokkos::HostSpace, Kokkos::MemoryTraits<Kokkos::Unmanaged>> hv(h,
                                                                                     kMap3NCounts);
  Kokkos::deep_copy(exec, hv, Kokkos::subview(counts, Kokkos::make_pair(0, kMap3NCounts)));
  exec.fence();
  c.nmx0 = h[0];
  c.nmx1 = h[1];
  c.nmx2 = h[2];
  c.nmy0 = h[3];
  c.nmy1 = h[4];
  c.nmy2 = h[5];
  c.nact = h[6];
  c.ncent = h[7];
}

}  // namespace ww::prop
