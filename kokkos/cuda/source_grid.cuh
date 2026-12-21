// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "shape.cuh"
#include <srce_params.hpp>
#include <st4_params.hpp>
#include <cstdint>
#include <cstring>
#include <istream>
#include <stdexcept>
#include <type_traits>

namespace full_case {
// Pinned ST4 lab switch. WW3 cd057c92 w3iogrmd.F90:1154-1158,
// 1264-1265,1541-1552,1592-1615,1649-1651 and w3gdatmd.F90:2089-2101.
// Keep the tables in Fortran storage order, including the extra endpoint.
struct SourceGrid {
  ww::srce::Params p;
  ww::st4::Params q;
  float snlc1, lam, kdcon, kdmn, snls1, snls2, snls3, fachfe;
  float th[shape::nth], sig2[shape::bins], dden[shape::nk], dden2[shape::bins], fwtable[301];
  int iktab[shape::nk * 2000], satindices[shape::sat * shape::nth];
  float dcki[2000 * 1300], qbi[2000 * 1300], satweights[shape::sat * shape::nth], cumulw[shape::bins * shape::bins];
  float taut[201 * 201], tauhft[101 * 201], tauhft2[101 * 201 * 51];
};

// Stream records straight into their destination to avoid stack copies of
// the large breaking tables. Integer and real words have the same byte order.
class ModelRecord {
  std::istream& input;
  std::uint32_t size, left;

  std::uint32_t marker() {
    std::uint32_t word;
    if (!input.read(reinterpret_cast<char*>(&word), 4))
      throw std::runtime_error("missing source record marker");
    return __builtin_bswap32(word);
  }

 public:
  explicit ModelRecord(std::istream& file) : input(file), size(marker()), left(size) {}
  template <typename T>
  void load(T& dest) {
    static_assert(std::is_trivially_copyable_v<T> && sizeof(T) % 4 == 0);
    auto* bytes = reinterpret_cast<char*>(&dest);
    if (left < sizeof(T) || !input.read(bytes, sizeof(T)))
      throw std::runtime_error("truncated source record");
    left -= sizeof(T);
    for (size_t i = 0; i < sizeof(T); i += 4) {
      std::uint32_t word;
      std::memcpy(&word, bytes + i, 4);
      word = __builtin_bswap32(word);
      std::memcpy(bytes + i, &word, 4);
    }
  }
  template <typename... T>
  void read(T&... fields) {
    (load(fields), ...);
    if (left || marker() != size) throw std::runtime_error("unexpected source record layout");
  }
};

inline void read_sources(std::istream& file, SourceGrid& src) {
  auto& p = src.p;
  auto& q = src.q;
  p.nk = q.nk = q.mk = shape::nk;
  p.nth = q.nth = q.mth = shape::nth;
  p.nspec = q.nspec = q.mspec = shape::bins;
  p.ln1 = 1;
  float common[11], flux, s[67], nonlinear[7], extra[10];
  int dikcumul;
  ModelRecord(file).read(common, src.fwtable);
  p.facp = common[0]; p.xrel = common[1]; p.xflt = common[2];
  p.facsd = common[7]; p.fhmax = common[8]; q.delab = common[10];
  ModelRecord(file).read(flux);
  ModelRecord(file).read(p.slnc1, p.fspm, p.fshf);
  ModelRecord(file).read(s, src.iktab, src.dcki, src.qbi, src.satindices,
                         src.satweights, dikcumul, src.cumulw, q.sintailpar, q.capchnk);
  q.zzwnd = s[0]; q.aalpha = s[1]; q.zz0max = s[2]; q.bbeta = s[3];
  q.ssinthp = s[4]; q.zzalp = s[5]; q.ttauwshelter = s[6];
  std::memcpy(q.sswellf, s + 8, sizeof q.sswellf);
  q.zz0rat = s[16];
  std::memcpy(q.ssdsc, s + 17, sizeof q.ssdsc);
  q.ssdsbr = s[39]; q.ssdsbt = s[40];
  std::memcpy(q.ssdsbm, s + 41, sizeof q.ssdsbm);
  q.ssdsp = s[46]; q.ssdscos = s[47]; q.ssdsdth = s[48];
  q.wwnmeanp = s[49]; q.wwnmeanptail = s[50]; q.sstxftftail = s[52];
  q.sstxftwn = s[55]; q.ssdsbrf1 = s[56]; q.ssdsbck = s[59];
  q.ssdsabk = s[60]; q.ssdspbk = s[61]; q.ssdsbint = s[62];
  p.ffxpm = s[63]; p.ffxfm = s[64]; p.ffxfa = s[65]; q.ssdshck = s[66];
  if (!(q.sintailpar[0] > .5f && q.ttauwshelter > 0))
    throw std::runtime_error("expected full-case ST4 stress tables");
  for (int index : src.satindices)
    if (index < 1 || index > shape::nth) throw std::runtime_error("invalid ST4 direction index");
  ModelRecord(file).read(q.delust, q.deltail, q.deltauw, q.delu, q.delalp, src.taut, src.tauhft);
  ModelRecord(file).read(src.tauhft2);
  ModelRecord(file).read(nonlinear, p.iqtpe, extra);
  src.snlc1 = nonlinear[0]; src.lam = nonlinear[1]; src.kdcon = nonlinear[2];
  src.kdmn = nonlinear[3]; src.snls1 = nonlinear[4]; src.snls2 = nonlinear[5];
  src.snls3 = nonlinear[6];
  ModelRecord(file).read(p.sbtc1);
  ModelRecord(file).read(p.sdbc1, p.sdbc2, p.fdonly);
}
}  // namespace full_case
