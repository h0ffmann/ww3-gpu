// SPDX-License-Identifier: LGPL-3.0-or-later
#include "ww_libm_tables.hpp"
#include <cuda_runtime.h>
#include "dispersion.cuh"
#include "../src/ww_kokkos/prop_map3_core.hpp"
#include "../src/fortran_iface/ww_kokkos_c.hpp"
#include "propagation.cuh"
#include "source_grid.cuh"
#include "dia.cuh"
#include "source_step.cuh"
#include <memory>
#include <sstream>

#include <array>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

// W3IOGR's sequential unformatted records at WW3 cd057c92, lines 599–604,
// 750–753 and 769–771. The pinned fixture uses big-endian four-byte markers.
std::uint32_t read_word(const unsigned char* bytes) {
  return (std::uint32_t{bytes[0]} << 24) | (std::uint32_t{bytes[1]} << 16) |
         (std::uint32_t{bytes[2]} << 8) | std::uint32_t{bytes[3]};
}

template <std::size_t Size>
std::array<unsigned char, Size> read_record(std::istream& input) {
  std::array<unsigned char, 4> marker{};
  std::array<unsigned char, Size> record{};
  if (!input.read(reinterpret_cast<char*>(marker.data()), marker.size()) ||
      read_word(marker.data()) != Size ||
      (Size && !input.read(reinterpret_cast<char*>(record.data()), record.size())) ||
      !input.read(reinterpret_cast<char*>(marker.data()), marker.size()) ||
      read_word(marker.data()) != Size) {
    throw std::runtime_error("unexpected or truncated mod_def.ww3 record");
  }
  return record;
}

struct SpectralGrid {
  ww::prop::Ktp3Params params;
  float sig[shape::freq], dsip[shape::freq], ecos[shape::ext], esin[shape::ext], ec2[shape::ext], esc[shape::ext], es2[shape::ext];
  int mapwn[shape::ext];
  float curvature[shape::sea], clats[(shape::sea+1)];
};

struct Grid {

  std::uint32_t nx, ny, nsea, nth, nk;
  std::string name;
  std::vector<std::uint32_t> mask;
  float dtmax, dtcfli, dth;
  full_case::Frequencies frequencies{};
  float depths[shape::sea]{};
  std::vector<int> sea_xy;
  SpectralGrid pr3{};
  ww::prop::Params spatial{};
  float sx{}, sy{};
  std::unique_ptr<full_case::SourceGrid> sources;
  // W3ODATMD NGRPP (cd057c92:331, MetOcean 7b9081da:324). Output only.
  std::uint32_t output_slots = 20;
};

Grid read_grid(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) throw std::runtime_error("cannot open " + path.string());

  const auto header = read_record<433>(input);
  constexpr std::string_view expected = "WAVEWATCH III MODEL DEFINITION FILE2024-11-25";
  const std::string_view id(reinterpret_cast<const char*>(header.data()), expected.size());
  if (id != expected) throw std::runtime_error("unsupported model definition identifier or version");

  const auto* dims = header.data() + expected.size();
  Grid grid{read_word(dims), read_word(dims + 4), read_word(dims + 8),
                  read_word(dims + 12), read_word(dims + 16),
                  std::string(reinterpret_cast<const char*>(dims + 28), 30), {}, 0, 0, 0};
  if (grid.nx != shape::nx || grid.ny != shape::ny || grid.nsea != shape::sea || grid.nth != shape::nth ||
      grid.nk != shape::nk || read_word(dims + 20) != 0 || read_word(dims + 24) != 0) {
    throw std::runtime_error("expected the full-case dimensions with no boundary points");
  }

  read_record<8>(input);  // Two empty boundary point lists.
  const auto geometry = read_record<12>(input);
  const auto geographic = read_word(geometry.data() + 4);
  if (read_word(geometry.data()) != 1 || geographic > 1 ||
      read_word(geometry.data() + 8) != UINT32_MAX) {
    throw std::runtime_error("expected an open rectilinear grid");
  }
  const auto spacing = read_record<16>(input);  // Rectilinear spacing and origin.
  // W3IOGR writes ZB followed by MAPTMP in Fortran (NY,NX) order.
  // W3IOGO writes the same map with IX as the inner index.
  const auto maps = read_record<shape::month ? 2268 : 224068>(input);
  grid.mask.resize(grid.nx * grid.ny);
  for (std::uint32_t iy = 0; iy < grid.ny; ++iy) {
    for (std::uint32_t ix = 0; ix < grid.nx; ++ix) {
      const auto mask = read_word(maps.data() + 4 * (grid.nsea + ix * grid.ny + iy));
      if (mask != 0 && mask != 1 && mask != 8) {
        throw std::runtime_error("unsupported full-case grid mask");
      }
      grid.mask[iy * grid.nx + ix] = mask;
    }
  }
  // W3IOGR:1041,1073. Validate the inverse map before using its entries
  // for neighbor accesses on the device. The full grid has a dry perimeter.
  const auto cells = grid.nx * grid.ny;
  const auto* inverse = maps.data() + 4 * (grid.nsea + cells);
  const auto* coordinates = inverse + 4 * cells;
  grid.sea_xy.resize(2 * grid.nsea);
  for (unsigned point = 0; point < grid.nsea; ++point) {
    const auto x = read_word(coordinates + 4 * point);
    const auto y = read_word(coordinates + 4 * (grid.nsea + point));
    if (x <= 1 || x >= grid.nx || y <= 1 || y >= grid.ny ||
        grid.mask[(y - 1) * grid.nx + x - 1] != 1 ||
        read_word(inverse + 4 * ((x - 1) * grid.ny + y - 1)) != point + 1)
      throw std::runtime_error("inconsistent full-case sea point map");
    grid.sea_xy[point] = x;
    grid.sea_xy[grid.nsea + point] = y;
  }
  if (read_word(maps.data() + maps.size() - 4) != 0)
    throw std::runtime_error("unsupported transparency tables");
  const auto parameters = read_record<shape::month ? 1140 : 110616>(input);
  read_record<8>(input);
  const auto spectral = read_record<shape::month ? 43200 : 21952>(input);
  auto real = [](const unsigned char* data) {
    const auto bits = read_word(data);
    float value;
    std::memcpy(&value, &bits, sizeof value);
    return value;
  };
  // W3IOGR:917 and 1155. MAPWN and MAPTH each have NSPEC + NTH entries.
  grid.dtcfli = real(parameters.data() + 4);
  grid.dtmax = real(parameters.data() + 8);
  grid.dth = real(spectral.data() + 8 * (grid.nk + 1) * grid.nth);
  if (grid.dtmax != (shape::month ? 1200.f : 2820.f) ||
      grid.dtcfli != (shape::month ? 600.f : 1410.f) ||
      !(std::abs(grid.dth * grid.nth - 6.2831853f) < 1.e-5f))
    throw std::runtime_error("unexpected time steps or angular spacing");
  for (unsigned point = 0; point < grid.nsea; ++point) {
    const float depth = -real(maps.data() + 4 * point);
    if (!std::isfinite(depth) || depth <= 0 || (!shape::month && depth != 500.f))
      throw std::runtime_error("unexpected bathymetry");
    if (shape::month && (grid.sea_xy[point] != 2 + point % 9 ||
                        grid.sea_xy[grid.nsea + point] != 2 + point / 9))
      throw std::runtime_error("expected row-major Atlantic sea points");
    grid.depths[point] = depth;
  }

  // W3IOGR:1155-1158 and W3GDATMD:2058-2072, in four-byte words.
  const unsigned extended = (grid.nk + 1) * grid.nth;
  const unsigned bins = grid.nk * grid.nth;
  const unsigned sigma = 7 * extended + 1 + grid.nth + 2;
  const unsigned dden = sigma + 2 * (grid.nk + 2) + bins + grid.nk;
  for (unsigned k = 0; k < grid.nk + 2; ++k)
    grid.frequencies.sigma[k] = real(spectral.data() + 4 * (sigma + k));
  for (unsigned k = 0; k < grid.nk; ++k)
    grid.frequencies.dden[k] = real(spectral.data() + 4 * (dden + k));
  grid.frequencies.fte = real(spectral.data() + 4 * (dden + grid.nk + bins));
  // W3IOGR:917-920,1155-1157 and W3GDATMD:2058-2072 at cd057c92.
  auto& pr = grid.pr3;
  const auto spec = [&](unsigned i) { return real(spectral.data() + 4 * i); };
  pr.params = {shape::nk, shape::nth, shape::bins, shape::freq, int(read_word(parameters.data() + 52)),
               int(read_word(parameters.data() + 56)), 0, real(parameters.data() + 16),
               real(parameters.data() + 20), spec(dden + grid.nk + bins + 7)};
  const unsigned sine = 2 * extended + 1 + grid.nth;
  for (unsigned i = 0; i < extended; ++i) {
    pr.mapwn[i] = read_word(spectral.data() + 4 * i);
    if (pr.mapwn[i] != int(i / grid.nth + 1))
      throw std::runtime_error("unexpected spectral frequency index");
    pr.esin[i] = spec(sine + i);
    pr.ecos[i] = spec(sine + extended + i);
    pr.es2[i] = spec(sine + 2 * extended + i);
    pr.esc[i] = spec(sine + 3 * extended + i);
    pr.ec2[i] = spec(sine + 4 * extended + i);
  }
  for (unsigned k = 0; k < grid.nk + 2; ++k) {
    pr.sig[k] = grid.frequencies.sigma[k];
    pr.dsip[k] = spec(sigma + grid.nk + 2 + bins + k);
  }
  for (unsigned i = 0; i < grid.nsea; ++i)
    pr.curvature[i] = real(parameters.data() + 4 * (18 + 2 * (grid.nsea + 1) + i + 1));
  for (unsigned i = 0; i <= grid.nsea; ++i)
    pr.clats[i] = real(parameters.data() + 4 * (18 + i));
  read_record<192>(input);
  read_record<0>(input);
  read_record<32>(input);
  grid.sources = std::make_unique<full_case::SourceGrid>();
  auto& src = *grid.sources;
  full_case::read_sources(input, src);
  const auto param = [&](unsigned i) { return real(parameters.data() + 4 * i); };
  auto& p = src.p;
  auto& q = src.q;
  p.dtmax = grid.dtmax;
  p.dtmin = param(3);
  p.dmin = param(4);
  const unsigned ice = 18 + 3 * (grid.nsea + 1) + 5;
  p.iicedisp = read_word(parameters.data() + 4 * ice);
  for (unsigned i = 0; i < 4; ++i) p.icescales[i] = param(ice + 1 + i);
  p.ic_numerics = read_word(parameters.data() + parameters.size() - 12);
  q.aaircmin = param(parameters.size() / 4 - 2);
  q.aairgb = param(parameters.size() / 4 - 1);
  q.dth = grid.dth;
  q.xfr = spec(sigma - 2);
  const unsigned tail = dden + grid.nk + bins;
  q.fte = spec(tail);
  q.ftf = spec(tail + 1);
  p.fttr = spec(tail + 3);
  grid.frequencies.fttr = p.fttr;
  grid.frequencies.dth = grid.dth;
  grid.frequencies.xfr = q.xfr;
  for (unsigned k = 0; k < grid.nk; ++k)
    grid.frequencies.dsii[k] = spec(dden - grid.nk + k);
  p.facti1 = spec(tail + 5);
  p.facti2 = spec(tail + 6);
  p.fachfa = spec(tail + 7);
  src.fachfe = spec(tail + 8);
  for (unsigned i = 0; i < grid.nth; ++i) src.th[i] = spec(2 * extended + 1 + i);
  for (unsigned k = 0; k < grid.nk; ++k) src.dden[k] = spec(dden + k);
  for (unsigned i = 0; i < bins; ++i) {
    src.sig2[i] = spec(sigma + grid.nk + 2 + i);
    src.dden2[i] = spec(dden + grid.nk + i);
  }
  const auto spreading = read_record<8>(input);
  grid.sx = real(spacing.data());
  grid.sy = real(spacing.data() + 4);
  if (geographic) {
    if (grid.sx != .25f || grid.sy != .25f || real(spacing.data() + 8) != (shape::month ? -44.f : -40.f) ||
        real(spacing.data() + 12) != (shape::month ? -34.f : -42.f))
      throw std::runtime_error("expected the South Atlantic GFS grid");
  } else if (shape::month || grid.sx != 20000.f || grid.sy != 20000.f || real(spacing.data() + 8) != 0 ||
      real(spacing.data() + 12) != 0)
    throw std::runtime_error("unexpected Cartesian coordinates");
  grid.spatial = {shape::nx, shape::ny, shape::sea, shape::nk, shape::nth, shape::bins, ww::prop::kIcloseNone,
                  int(read_word(parameters.data() + 44)), int(read_word(parameters.data() + 48)),
                  int(geographic), 0, real(parameters.data()), grid.dth, spec(sigma - 2),
                  real(spreading.data()), real(spreading.data() + 4)};
  return grid;
}

// W3IOGO at cd057c92, lines 2670–2672, 2807 and 2833–2835.
// The HS flag is FLOGRD(2,1), in Fortran array order.
void write_word(std::ostream& output, std::uint32_t value) {
  const unsigned char bytes[] = {static_cast<unsigned char>(value >> 24),
                                 static_cast<unsigned char>(value >> 16),
                                 static_cast<unsigned char>(value >> 8),
                                 static_cast<unsigned char>(value)};
  output.write(reinterpret_cast<const char*>(bytes), sizeof bytes);
}

void write_words(std::ostream& output, const std::vector<std::uint32_t>& words) {
  const auto size = static_cast<std::uint32_t>(words.size() * 4);
  write_word(output, size);
  for (const auto word : words) write_word(output, word);
  write_word(output, size);
}

void write_grid_header(std::ostream& output, const Grid& grid) {
  constexpr std::string_view id = "WAVEWATCH III GRID OUTPUT FILE2019-10-04";
  constexpr std::uint32_t groups = 10;
  constexpr std::uint32_t undefined_bits = 0xc479f99a;  // -999.9f
  constexpr std::uint32_t swell_partitions = 5;
  constexpr auto size = static_cast<std::uint32_t>(id.size() + 30 + 7 * 4);
  write_word(output, size);
  output << id << grid.name;
  for (const auto word : {groups, grid.output_slots, grid.nsea, grid.nx, grid.ny,
                          undefined_bits, swell_partitions}) {
    write_word(output, word);
  }
  write_word(output, size);
}

void write_hs_frame(std::ostream& output, const Grid& grid, std::uint32_t day,
                    std::uint32_t hhmmss, const std::vector<std::uint32_t>& hs_bits) {
  if (hs_bits.size() != grid.nsea) throw std::runtime_error("unexpected HS field size");
  std::vector<std::uint32_t> timestamp_and_flags(2 + 10 * grid.output_slots);
  timestamp_and_flags[0] = day;
  timestamp_and_flags[1] = hhmmss;
  timestamp_and_flags[3] = 1;
  write_words(output, timestamp_and_flags);
  write_words(output, grid.mask);
  write_words(output, hs_bits);
}

void check(cudaError_t status, const char* operation) {
  if (status != cudaSuccess) {
    throw std::runtime_error(std::string(operation) + ": " + cudaGetErrorString(status));
  }
}

struct Step {
  int seconds, before, after;
  float dt, facth, fack;
};

// W3WAVE at cd057c92:1107–1110, 1161–1164, 1865–1878.
// The pinned case starts at midnight and has hourly output through noon.
__global__ void full_case_clock(float dtmax, float dtcfli, float dth, Step* steps) {
  const int hour = blockIdx.x;
  const int count = 1 + static_cast<int>(3600.f / dtmax - 0.001f);
  const float average = 3600.f / count;
  float residual = 0;
  int seconds = hour * 3600;
  for (int i = 0; i < count; ++i) {
    const float dt = roundf(average + residual + 0.0001f);
    residual = residual + average - dt;
    if (fabsf(residual) < 0.001f) residual = 0;
    seconds += static_cast<int>(dt);
    const int local = 1 + static_cast<int>(dt / dtcfli - 0.001f);
    const int before = (local + 1 - static_cast<int>(roundf(seconds / dt)) % 2) / 2;
    steps[hour * count + i] = {seconds, before, local - before, dt,
                               dt / (dth * local), dt / local};
  }
}

void print_schedule(const Grid& grid) {
  // With the validated DTMAX each hourly interval has two global steps.
  std::array<Step, 12 * shape::steps> steps{};
  Step* device = nullptr;
  check(cudaMalloc(&device, sizeof steps), "allocate clock");
  full_case_clock<<<12, 1>>>(grid.dtmax, grid.dtcfli, grid.dth, device);
  const auto status = cudaMemcpy(steps.data(), device, sizeof steps, cudaMemcpyDeviceToHost);
  cudaFree(device);
  check(status, "read full-case clock");
  for (const auto& step : steps)
    std::cout << step.seconds << ' ' << step.dt << ' ' << step.before << ' ' << step.after
              << ' ' << step.facth << ' ' << step.fack << '\n';
}

// W3INITMD:1180–1182 at cd057c92 sets every calm-start bin to positive
// zero. A nonzero or invalid bin requires the general W3OUTG integration.
__global__ void check_calm_columns(const float* spectrum, unsigned int nspec,
                                   unsigned int nsea, unsigned int* column_bits) {
  const unsigned int point = blockIdx.x * blockDim.x + threadIdx.x;
  if (point >= nsea) return;
  const float* column = spectrum + static_cast<size_t>(point + 1) * nspec;
  unsigned int bits = 0;
  for (unsigned int i = 0; i < nspec; ++i) bits |= __float_as_uint(column[i]);
  column_bits[point] = bits;
}

struct Wind {
  float speed, direction, temperature;
  int hours = 12;
  int start = 20250115;
};

// Calendar date of an hourly output or a forcing record. Starts are midnight UTC.
int date_after(int date, int days) {
  int y = date / 10000, m = date / 100 % 100, d = date % 100;
  constexpr int lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  for (;;) {
    if (y < 2015 || y > 2025 || m < 1 || m > 12) throw std::runtime_error("invalid wind date");
    const int length = lengths[m-1] + (m == 2 && y % 4 == 0);
    if (d < 1 || d > length) throw std::runtime_error("invalid day");
    if (d + days <= length) return y*10000 + m*100 + d + days;
    days -= length + 1 - d;
    d = 1;
    if (++m > 12) { ++y; m = 1; }
  }
}

// Accept only the timed bench_small layout, including the runner's hourly HS edit.
Wind read_wind(const std::filesystem::path& path, bool geographic) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot open " + path.string());
  auto expect = [&](const char* expected) {
    std::string token;
    if (!(input >> token) || token != expected)
      throw std::runtime_error(std::string("expected full-case namelist token ") + expected);
  };
  if (shape::month) {
    expect("&DOMAIN_NML"); expect("DOMAIN%START"); expect("=");
    std::string day;
    input >> day;
    if (day.size() != 9 || day[0] != 39 || day.find_first_not_of("0123456789", 1) != std::string::npos)
      throw std::runtime_error("invalid Atlantic start date");
    const int start = std::stoi(day.substr(1));
    const auto end = "'" + std::to_string(date_after(start, 30));
    std::istringstream layout("000000' DOMAIN%STOP = " + end +
        " 000000' / &INPUT_NML INPUT%FORCING%WINDS = 'T' / &OUTPUT_TYPE_NML "
        "TYPE%FIELD%LIST = 'HS T01 T0M1 FP DIR SPR WND DPT ' / &OUTPUT_DATE_NML DATE%FIELD = "
        + day + " 000000' '3600' " + end + " 000000' /");
    for (std::string token; layout >> token;) expect(token.c_str());
    if (input >> day) throw std::runtime_error("unexpected Atlantic namelist data");
    return {0, 0, 0, 720, start};
  }
  if (geographic) {
    std::string stop_day, stop_time;
    for (auto token : {"&DOMAIN_NML", "DOMAIN%START", "=", "'20250115", "000000'",
                       "DOMAIN%STOP", "="}) expect(token);
    input >> stop_day >> stop_time;
    const auto stop = stop_day + " " + stop_time;
    const int hours = stop == "'20250115 120000'" ? 12 : stop == "'20250116 000000'" ? 24 :
                      stop == "'20250122 000000'" ? 168 : 0;
    if (!hours) throw std::runtime_error("unsupported GFS forecast interval");
    std::istringstream gfs(
        "/ &INPUT_NML INPUT%FORCING%WINDS = 'T' / &OUTPUT_TYPE_NML TYPE%FIELD%LIST = 'HS' / "
        "&OUTPUT_DATE_NML DATE%FIELD = '20250115 000000' '3600'");
    for (std::string token; gfs >> token;) expect(token.c_str());
    expect(stop_day.c_str());
    expect(stop_time.c_str());
    expect("/");
    std::string extra;
    if (input >> extra) throw std::runtime_error("unexpected GFS namelist data");
    return {0.f, 0.f, 0.f, hours};
  }
  std::istringstream layout(
      "&DOMAIN_NML DOMAIN%START = '20200101 000000' DOMAIN%STOP = '20200101 120000' / "
      "&INPUT_NML INPUT%FORCING%WINDS = 'H' / &OUTPUT_TYPE_NML TYPE%FIELD%LIST = 'HS' / "
      "&OUTPUT_DATE_NML DATE%FIELD = '20200101 000000' '3600' '20200101 120000' / "
      "&HOMOG_COUNT_NML HOMOG_COUNT%N_WND = 1 / &HOMOG_INPUT_NML "
      "HOMOG_INPUT(1)%NAME = 'WND' HOMOG_INPUT(1)%DATE = '20200101 000000'");
  for (std::string token; layout >> token;) expect(token.c_str());
  auto value = [&](const char* name) {
    expect(name);
    expect("=");
    float number;
    if (!(input >> number) || !std::isfinite(number))
      throw std::runtime_error("invalid homogeneous wind value");
    return number;
  };
  const Wind wind{value("HOMOG_INPUT(1)%VALUE1"), value("HOMOG_INPUT(1)%VALUE2"),
                  value("HOMOG_INPUT(1)%VALUE3")};
  expect("/");
  input >> std::ws;
  if (!input.eof() || wind.speed != 12.f || wind.direction != 270.f || wind.temperature != 0.f)
    throw std::runtime_error("expected the pinned full-case wind");
  return wind;
}

// The staged GFS case uses three-hourly WND records with separate WX and WY arrays.
std::vector<float> read_fields(const std::filesystem::path& path, Wind wind) {
  std::ifstream input(path, std::ios::binary);
  const auto header = read_record<40>(input);
  if (std::memcmp(header.data(), "WAVEWATCH IIIWND", 16) ||
      read_word(header.data() + 16) != shape::nx || read_word(header.data() + 20) != shape::ny)
    throw std::runtime_error("wind.ww3 dimensions differ from grid");
  const unsigned frames = wind.hours / shape::interval + 1;
  std::vector<float> fields(frames * 2 * shape::cells);
  for (unsigned frame = 0; frame < frames; ++frame) {
    const auto stamp = read_record<8>(input);
    if (read_word(stamp.data()) != date_after(wind.start, frame * shape::interval / 24) ||
        read_word(stamp.data() + 4) != (frame * shape::interval % 24) * 10000)
      throw std::runtime_error("unexpected GFS time");
    for (unsigned component = 0; component < 2; ++component) {
      const auto values = read_record<4 * shape::cells>(input);
      for (unsigned i = 0; i < shape::cells; ++i) {
        const auto bits = read_word(values.data() + 4*i);
        auto& value = fields[(frame*2 + component)*shape::cells + i];
        std::memcpy(&value, &bits, sizeof(value));
        if (!std::isfinite(value) || std::abs(value) > 150.f)
          throw std::runtime_error("invalid GFS wind component");
      }
    }
  }
  if (input.peek() != EOF) throw std::runtime_error("unexpected trailing GFS records");
  return fields;
}

// W3UWND at cd057c92:649-669,684,706-712,767-768. WNT1, no current.
__global__ void update_gfs(const float* fields, const int* xy, int step, float* inputs) {
  const int i = blockIdx.x * blockDim.x + threadIdx.x;
  if (i >= shape::sea) return;
  constexpr int stride = shape::steps * shape::interval;
  const int interval = step ? (step - 1) / stride : 0;
  const int cell = xy[i] - 1 + shape::nx * (xy[shape::sea + i] - 1);
  const float* w = fields + interval * (2 * shape::cells) + cell;
  const float x = w[0], y = w[shape::cells], xn = w[(2 * shape::cells)], yn = w[3 * shape::cells];
  const float a = sqrtf(x*x + y*y), b = sqrtf(xn*xn + yn*yn);
  constexpr float pi = 3.141592653589793f, tpi = 2.f*pi;
  float d = a > 1.e-7f ? fmodf(tpi + ww::libm::atan2f(y,x), tpi) : 0.f;
  const float dn = b > 1.e-7f ? fmodf(tpi + ww::libm::atan2f(yn,xn), tpi) : d;
  if (a <= 1.e-7f) d = dn;
  float delta = dn - d;
  if (fabsf(delta) > pi) delta -= copysignf(tpi, delta);
  const float rd = float((step - interval*stride)*(3600/shape::steps)) / (3600.f*shape::interval);
  float* packet = inputs + i * WW_SRCE_NPIN;
  packet[WW_SRCE_IN_U10ABS] = fmaxf(.001f, a + rd*(b-a));
  packet[WW_SRCE_IN_U10DIR] = d + rd*delta;
}

// WW3 cd057c92, w3fldsmd.F90:2391–2400, w3updtmd.F90:649–671,767–768.
// A single homogeneous record supplies both endpoints. No currents are active.
__global__ void initialize_forcing(Wind wind, const full_case::Dispersion* disp, unsigned nsea, float* inputs) {
  const unsigned point = blockIdx.x * blockDim.x + threadIdx.x;
  if (point >= nsea) return;
  const float angle = (270.f - wind.direction) * (0.7853981633974483f / 45.f);
  float sine, cosine;
  ww::libm::sincosf<true>(angle, &sine, &cosine);
  const float x = wind.speed * cosine;
  const float y = wind.speed * sine;
  const float speed = sqrtf(x * x + y * y);
  constexpr float two_pi = 2.f * 3.141592653589793f;
  const float direction = speed > 1.e-7f ? fmodf(two_pi + ww::libm::atan2f(y, x), two_pi) : 0.f;
  // W3KOKKOS_SRCE_BATCH, w3kokkosmd.F90:2410–2416. Ice is absent,
  // air density uses constants.F90:64 and ASF is one under STAB0.
  float* packet = inputs + point * WW_SRCE_NPIN;
  packet[WW_SRCE_IN_D_INP] = disp[point].depth;
  packet[WW_SRCE_IN_U10ABS] = fmaxf(speed, 0.001f);
  packet[WW_SRCE_IN_U10DIR] = direction;
  packet[WW_SRCE_IN_AS] = wind.temperature;
  packet[WW_SRCE_IN_ICE] = 0.f;
  packet[WW_SRCE_IN_DAIR] = 1.225f;
  packet[WW_SRCE_IN_COEF] = 1.f;
}

// Match the column-major indexing used by the shared W3MAP3 arithmetic.
struct MapView {
  int* data;
  int size;
  template <int N>
  __device__ MapView(int (&array)[N]) : data(array), size(N) {}
  __device__ int& operator()(int i) const { return data[i]; }
  __device__ int extent(int) const { return size; }
};

struct SeaCoordinates {
  int values[3 * shape::sea];
  __device__ int operator()(int point, int column) const { return values[point + shape::sea * column]; }
};

struct PropagationMaps {
  SeaCoordinates sea;
  int status[shape::cells], x[shape::cells], y[shape::cells], active[shape::cells];
  int center[shape::sea], direction[shape::bins + 2 * shape::nth], frequency[shape::ext], counts[8];
};

__global__ void initialize_maps(PropagationMaps* maps) {
  constexpr ww::prop::Map3Scalars grid{shape::nx, shape::ny, shape::sea, shape::nk, shape::nth, 1};
  for (int point = 0; point < grid.nsea; ++point) {
    const int cell = (maps->sea(point, 0) - 1) * grid.ny + maps->sea(point, 1);
    maps->sea.values[2 * grid.nsea + point] = cell;
    maps->status[cell - 1] = 1;
  }
  ww::prop::w3map3_body<MapView, SeaCoordinates, MapView>(grid, maps->status, maps->sea, maps->x, maps->y, maps->active,
                        maps->center, maps->direction, maps->frequency, maps->counts);
}

// W3WAVE:1866-1878,1961-1966,2389-2394. Flat bottom, no currents.
__global__ void spectral_split(const SpectralGrid* grid, const PropagationMaps* maps,
                               const full_case::Dispersion* dispersion,
                               const Step* clock, int index, bool after, float* bins,
                               float* scratch) {
  const int point = blockIdx.x * blockDim.x + threadIdx.x;
  if (point >= shape::sea) return;
  dispersion += point;
  const auto step = clock[index];
  const auto& p = grid->params;
  if (!p.flcth && !p.flck) return;
  const ww::prop::Ktp3Grid g{grid->sig, grid->dsip, grid->ecos, grid->esin, grid->ec2,
                            grid->esc, grid->es2, grid->mapwn, maps->direction, maps->frequency};
  const auto work = ww::prop::ktp3_work(
      scratch + point * ww::prop::ktp3_work_reals(p.nk, p.nth), p.nk, p.nth);
  float cth = 0, ck = 0;
  for (int i = 0; i < (after ? step.after : step.before); ++i)
    ww::prop::w3ktp3(p, g, index + 1, point + 1, step.facth, step.fack, grid->curvature[point],
                     dispersion->cg, dispersion->wn, dispersion->depth, dispersion->dx, dispersion->dy, 0, 0, 0, 0, 0, 0,
                     nullptr, nullptr, bins + (point + 1) * p.nspec, cth, ck, work);
}

struct SpatialGrid {
  float clats[(shape::sea+1)], cg[(shape::sea+1) * shape::freq], dpdx[shape::cells], dqdy[shape::cells], cross[shape::cells], area[shape::cells];
  float transmission[3 * shape::cells];
  int maptrn[shape::cells], list[shape::bins];
};

// cd057c92: w3gsrumd.F90:4312-4322, w3updtmd.F90:2917-2925,
// w3pro3md.F90:604-617. Cartesian full case with TRFLAG=0 and no ice.
__global__ void spatial_grid(SpatialGrid* g, const full_case::Dispersion* dispersion,
                             float sx, float sy, const SpectralGrid* spectral) {
  const unsigned i = blockIdx.x * blockDim.x + threadIdx.x;
  if (i < shape::bins) g->list[i] = i + 1;
  if (i <= shape::sea) g->clats[i] = spectral->clats[i];
  if (i < (shape::sea+1) * shape::freq) g->cg[i] = dispersion[i < shape::freq ? 0 : i/shape::freq - 1].cg[i % shape::freq];
  if (i < 3 * shape::cells) g->transmission[i] = 1.f;
  if (i < shape::cells) {
    const float area = sx * sy;
    g->area[i] = area;
    g->dpdx[i] = sy / area;
    g->dqdy[i] = sx / area;
    g->cross[i] = -0.f;
    g->maptrn[i] = 0;
  }
}

// MetOcean 7b9081da w3iogomd.F90:1567-1590,1973-2059,2092-2205,3242-3251.
// One thread per sea point preserves the direction and frequency sum order.
__global__ void atlantic_fields(const float* va, const float* inputs, const SpectralGrid* g,
                                full_case::Frequencies f, const full_case::Dispersion* disp,
                                unsigned* out) {
  constexpr int nk = shape::nk, nth = shape::nth, n = shape::sea;
  constexpr float pi = 3.141592653589793f, tpi = 2.f*pi, rade = 180.f/pi;
  const int i = blockIdx.x * blockDim.x + threadIdx.x;
  if (i >= n) return;
  const auto& water = disp[i];
  const float* x = inputs + i * WW_SRCE_NPIN;
  float sn, cs;
  ww::libm::sincosf<true>(x[WW_SRCE_IN_U10DIR], &sn, &cs);
  va += (i + 1) * shape::bins;
  float et = 0, etr = 0, et1 = 0, et02 = 0, etx = 0, ety = 0;
  float ab = 0, abx = 0, aby = 0, ebd[nk];
  for (int k = 0; k < nk; ++k) {
    ab = abx = aby = 0;
    for (int d = 0; d < nth; ++d) {
      const float a = va[k*nth+d];
      ab += a;
      abx += a*g->ecos[d];
      aby += a*g->esin[d];
    }
    const float sig = f.sigma[k+1], factor = f.dden[k]/water.cg[k+1], e = ab*factor;
    et += e;
    etr += e/sig;
    et1 += e*sig;
    et02 += e*(sig*sig);
    etx += abx*factor;
    ety += aby*factor;
    ebd[k] = e/f.dsii[k];
  }
  const float sig = f.sigma[nk], cg = water.cg[nk], band = ab/cg;
  et += f.fte*band;
  etr += f.fttr*band;
  et1 += .3333f*(sig*sig)*f.dth*sig*band;
  et02 += band*.5f*((sig*sig)*(sig*sig))*f.dth;
  etx += f.fte*abx/cg;
  ety += f.fte*aby/cg;
  const float t0m1 = et > 1.e-7f ? etr/et*tpi : tpi/sig;
  const float t01 = et02 > 1.e-7f && et > 0 ? tpi*et/et1 : tpi/sig;
  const float dir = fabsf(etx)+fabsf(ety) > 1.e-7f ? ww::libm::atan2f(ety,etx) : 0.f;
  float spr = et > 1.e-7f ? rade*sqrtf(fmaxf(0.f,2.f*(1.f-
      sqrtf(fmaxf(0.f,(etx*etx+ety*ety)/(et*et)))))) : 0.f;
  if (spr < .01f*rade*f.dth) spr = 0;
  int k = nk-1;
  for (int j = nk-2; j >= 0; --j)
    if (ebd[j] > ebd[k]) k = j;
  float fp = -999.9f;
  if (k != nk-1) {
    const float xl = 1.f/f.xfr-1.f, xh = f.xfr-1.f;
    const float el = k ? ebd[k-1]-ebd[k] : -ebd[k], eh = ebd[k+1]-ebd[k];
    const float denom = xl*eh-xh*el;
    fp = f.sigma[k+1]*(1.f/tpi)*(1.f+.5f*((xl*xl)*eh-(xh*xh)*el)/
        copysignf(fmaxf(fabsf(denom),1.e-15f),denom));
  }
  const float fields[] = {water.depth, x[WW_SRCE_IN_U10ABS]*cs, x[WW_SRCE_IN_U10ABS]*sn,
                          4.f*sqrtf(et), t0m1, t01, fp, dir, spr};
  for (int j = 0; j < 9; ++j) out[j*n+i] = __float_as_uint(fields[j]);
}

class Spectrum {
 public:
  Spectrum(const Grid& grid, Wind wind, const std::vector<float>& fields) {
    // W3WDATMD:491 includes the column at index zero. The LN1 calm start
    // without a restart file sets every bin to +0 (W3INITMD:1180–1182).
    const std::size_t bytes = std::size_t{grid.nth} * grid.nk * (grid.nsea + 1) * sizeof(float);
    check(cudaMalloc(&bins_, bytes), "allocate device spectrum");
    try {
      check(cudaMalloc(&sources_, sizeof(*sources_)), "allocate source tables");
      check(cudaMemcpy(sources_, grid.sources.get(), sizeof(*sources_), cudaMemcpyHostToDevice),
            "upload source tables");
      check(cudaMalloc(&spectral_, sizeof(grid.pr3)), "allocate spectral grid");
      check(cudaMemcpy(spectral_, &grid.pr3, sizeof(grid.pr3), cudaMemcpyHostToDevice),
            "upload spectral grid");
      check(cudaMalloc(&dia_, sizeof(*dia_)), "allocate DIA addresses");
      full_case::initialize_dia<<<1, 1>>>(sources_, spectral_->sig, dia_);
      check(cudaGetLastError(), "initialize DIA");
      int high;
      check(cudaMemcpy(&high, &dia_->nfrhgh, sizeof(high), cudaMemcpyDeviceToHost), "read DIA extent");
      if (high != shape::high) throw std::runtime_error("unsupported full-case DIA extent");
      const auto& src = *grid.sources;
      if (ww::st4::nint(src.q.ssdsc[0]) != 1 || src.q.stab3)
        throw std::runtime_error("unsupported ST4 switch combination");
      nr_ = ww::srce::srce_work_reals(src.p, src.q);
      ni_ = ww::srce::srce_work_ints(src.p, src.q);
      check(cudaMalloc(&bindings_, sizeof(*bindings_)), "allocate source bindings");
      check(cudaMemset(bindings_, 0, sizeof(*bindings_)), "clear source bindings");
      full_case::bind_sources<<<1, 1>>>(bindings_, sources_, spectral_, dia_);
      check(cudaGetLastError(), "bind source tables");
      check(cudaMalloc(&points_, grid.nsea * sizeof(*points_)), "allocate source state");
      check(cudaMemset(points_, 0, grid.nsea * sizeof(*points_)), "clear source state");
      check(cudaMalloc(&source_r_, grid.nsea * (nr_ + 6 * full_case::dia_length) * sizeof(float)),
            "allocate source work");
      check(cudaMalloc(&source_i_, grid.nsea * ni_ * sizeof(int)), "allocate source indices");
      check(cudaMalloc(&hs_, (shape::month ? 9 : 1) * grid.nsea * sizeof(unsigned)), "allocate output fields");
      start_ = wind.start;
      schedule_.resize(shape::steps * wind.hours);
      check(cudaMalloc(&clock_, schedule_.size() * sizeof(Step)), "allocate forecast clock");
      full_case_clock<<<wind.hours, 1>>>(grid.dtmax, grid.dtcfli, grid.dth, clock_);
      check(cudaGetLastError(), "forecast clock");
      check(cudaMalloc(&scratch_, scratch_size * sizeof(float)),
            "allocate spectral propagation work");
      check(cudaMalloc(&maps_, sizeof(*maps_)), "allocate propagation maps");
      check(cudaMemset(maps_, 0, sizeof(*maps_)), "clear propagation maps");
      check(cudaMemcpy(maps_->sea.values, grid.sea_xy.data(), grid.sea_xy.size() * sizeof(int),
                       cudaMemcpyHostToDevice), "upload sea coordinates");
      initialize_maps<<<1, 1>>>(maps_);
      check(cudaGetLastError(), "initialize propagation maps");
      auto& counts = counts_;
      check(cudaMemcpy(counts, maps_->counts, sizeof(counts), cudaMemcpyDeviceToHost),
            "read propagation map counts");
      if (counts[6] != static_cast<int>(grid.nsea) ||
          counts[7] != static_cast<int>((grid.nx - 4) * (grid.ny - 4)))
        throw std::runtime_error("unexpected active or interior sea point count");
      check(cudaMemset(bins_, 0, bytes), "initialize calm spectrum");
      check(cudaMalloc(&dispersion_, grid.nsea * sizeof(*dispersion_)), "allocate dispersion state");
      check(cudaMemcpy(scratch_, grid.depths, sizeof(grid.depths), cudaMemcpyHostToDevice), "upload depths");
      full_case::initialize_dispersion<<<shape::sea, 128>>>(grid.frequencies, scratch_, dispersion_);
      check(cudaMalloc(&spatial_, sizeof(*spatial_)), "allocate Cartesian metrics");
      spatial_grid<<<((shape::sea+1) * shape::freq + 127) / 128, 128>>>(spatial_, dispersion_, grid.sx, grid.sy, spectral_);
      check(cudaGetLastError(), "initialize Cartesian metrics");
      check(cudaMemcpy(schedule_.data(), clock_, schedule_.size() * sizeof(Step), cudaMemcpyDeviceToHost),
            "read launch schedule");
      check(cudaMalloc(&indices_, chunk * nwi * sizeof(int)), "allocate spatial indices");
      check(cudaMalloc(&inputs_, grid.nsea * WW_SRCE_NPIN * sizeof(float)), "allocate source inputs");
      if (!fields.empty()) {
        const auto size = fields.size() * sizeof(float);
        check(cudaMalloc(&wind_, size), "allocate GFS fields");
        check(cudaMemcpy(wind_, fields.data(), size, cudaMemcpyHostToDevice), "upload GFS");
      }
      initialize_forcing<<<(grid.nsea + 127) / 128, 128>>>(wind, dispersion_, grid.nsea, inputs_);
      check(cudaDeviceSynchronize(), "complete calm initialization");
    } catch (...) {
      release();
      throw;
    }
  }

  Spectrum(const Spectrum&) = delete;
  Spectrum& operator=(const Spectrum&) = delete;
  ~Spectrum() { release(); }

 private:
  void release() {
    cudaFree(wind_);
    cudaFree(indices_);
    cudaFree(spatial_);
    cudaFree(hs_);
    cudaFree(source_i_);
    cudaFree(source_r_);
    cudaFree(points_);
    cudaFree(bindings_);
    cudaFree(dia_);
    cudaFree(sources_);
    cudaFree(spectral_);
    cudaFree(clock_);
    cudaFree(scratch_);
    cudaFree(maps_);
    cudaFree(inputs_);
    cudaFree(dispersion_);
    cudaFree(bins_);
  }

 public:
  void propagate_spectral(const Grid& grid, int index, bool after) const {
    spectral_split<<<shape::month ? shape::sea : (grid.nsea + 127) / 128, shape::month ? 1 : 128>>>(
        spectral_, maps_, dispersion_, clock_, index, after, bins_, scratch_);
    check(cudaGetLastError(), "W3KTP3");
  }

  void propagate(const Grid& grid, int index) const {
    propagate_spectral(grid, index, false);
    const auto* a = spatial_;
    const auto* m = maps_;
    const auto& c = counts_;
    const ww::prop::Grid geometry{
        m->sea.values, a->clats, spectral_->sig, spectral_->ecos, spectral_->esin,
        a->dpdx, a->cross, a->cross, a->dqdy, a->area, a->transmission, a->transmission,
        m->x, m->y, m->active, c[0], c[1], c[2], c[3], c[4], c[5], c[6],
        m->center, c[7], a->maptrn};
    const auto& clock = schedule_[index];
    ww::prop::Step step{};
    step.cg = a->cg;
    step.dsec_day = static_cast<float>(clock.seconds);
    const full_case::Cols columns{bins_, shape::bins};
    for (int k = 0; k < shape::bins; k += chunk) {
      full_case::native_prop::xyp3<<<chunk, 128>>>(
          grid.spatial, geometry, step, k, a->list, scratch_, nwr, indices_, nwi,
          nf, shape::sea, shape::ny-1, columns, clock.dt, m->status);
      check(cudaGetLastError(), "W3XYP3");
      full_case::native_prop::scatter<<<(shape::sea + 127) / 128, 128>>>(
          geometry, k, chunk, a->list, scratch_, nwr, shape::sea, shape::ny-1, columns, m->status);
      check(cudaGetLastError(), "scatter propagated bins");
    }
    propagate_spectral(grid, index, true);
  }

  // The calm-start spectrum has positive zero in all bins and zero energy.
  // Export only an HS frame, never a full-spectrum host copy.
  void write_initial_grid(const Grid& grid, const std::filesystem::path& path) const {
    std::vector<std::uint32_t> checks(grid.nsea);
    unsigned int* column_bits = nullptr;
    const auto bytes = grid.nsea * sizeof(unsigned int);
    check(cudaMalloc(&column_bits, bytes), "allocate calm-start check");
    check_calm_columns<<<(grid.nsea + 127) / 128, 128>>>(
        bins_, grid.nth * grid.nk, grid.nsea, column_bits);
    const auto status = cudaMemcpy(checks.data(), column_bits, bytes, cudaMemcpyDeviceToHost);
    cudaFree(column_bits);
    check(status, "read calm-start check");
    for (const auto bits : checks) {
      if (bits != 0) throw std::runtime_error("non-calm spectrum in initial output");
    }
    auto output = begin_output(grid, path);
    write_height(output, grid, 0);
    output.close();
  }

  void forecast(const Grid& grid, const std::filesystem::path& path) const {
    auto output = begin_output(grid, path);
    // W3WAVE:1109-1117,2430,2466. The time-zero pass initializes stress.
    source(grid, 0, 1.f, 0);
    write_height(output, grid, 0);
    for (int i = 0; i < static_cast<int>(schedule_.size()); ++i) {
      propagate(grid, i);
      source(grid, 1 + i % shape::steps, schedule_[i].dt, i + 1);
      if (schedule_[i].seconds % 3600 == 0)
        write_height(output, grid, schedule_[i].seconds / 3600);
    }
    output.close();
  }

 private:
  void source(const Grid& grid, int it, float dt, int step) const {
    if (wind_) {
      update_gfs<<<(grid.nsea + 127) / 128, 128>>>(wind_, maps_->sea.values, step, inputs_);
      check(cudaGetLastError(), "W3UWND");
    }
    full_case::integrate<<<grid.nsea, 64>>>(bindings_, sources_, dispersion_, inputs_,
        bins_, points_, it, dt, source_r_, nr_, source_i_, ni_);
    check(cudaGetLastError(), "W3SRCE");
  }

  static std::ofstream begin_output(const Grid& grid, const std::filesystem::path& path) {
    if (std::filesystem::exists(path)) throw std::runtime_error("output already exists");
    std::ofstream output(path, std::ios::binary);
    output.exceptions(std::ios::failbit | std::ios::badbit);
    write_grid_header(output, grid);
    return output;
  }

  void write_height(std::ostream& output, const Grid& grid, unsigned hour) const {
    if constexpr (shape::month) {
      atlantic_fields<<<1, 128>>>(bins_, inputs_, spectral_, grid.frequencies, dispersion_, hs_);
      check(cudaGetLastError(), "W3OUTG Atlantic");
      std::vector<unsigned> fields(9 * grid.nsea);
      check(cudaMemcpy(fields.data(), hs_, fields.size()*sizeof(unsigned), cudaMemcpyDeviceToHost),
            "read Atlantic fields");
      std::vector<std::uint32_t> flags(2 + 10 * grid.output_slots);
      flags[0] = date_after(start_, hour / 24);
      flags[1] = (hour % 24) * 10000;
      for (int j : {0, 1, 20, 31, 41, 51, 61, 71}) flags[2+j] = 1;
      write_words(output, flags);
      write_words(output, grid.mask);
      for (auto it = fields.begin(); it != fields.end(); it += grid.nsea)
        write_words(output, std::vector<std::uint32_t>(it, it + grid.nsea));
      return;
    }
    full_case::significant_height<<<(grid.nsea + 127) / 128, 128>>>(
        bins_, grid.nsea, grid.frequencies, dispersion_, hs_);
    check(cudaGetLastError(), "W3OUTG");
    std::vector<std::uint32_t> heights(grid.nsea);
    check(cudaMemcpy(heights.data(), hs_, grid.nsea * sizeof(unsigned), cudaMemcpyDeviceToHost),
          "read significant wave height");
    write_hs_frame(output, grid, wind_ ? date_after(start_, hour / 24) : 20200101,
                   (hour % 24) * 10000, heights);
  }

  float* wind_ = nullptr;
  int nr_ = 0, ni_ = 0;
  full_case::SourceBindings* bindings_ = nullptr;
  full_case::Point* points_ = nullptr;
  float* source_r_ = nullptr;
  int* source_i_ = nullptr;
  unsigned* hs_ = nullptr;
  static constexpr int chunk = shape::month ? shape::bins : 288;
  static constexpr int nf = shape::ny * (shape::nx + 3);
  static constexpr int nwr = nf + ww::prop::xyp3_work_reals(shape::nx, shape::ny, shape::sea);
  static constexpr int nwi = ww::prop::xyp3_work_ints(shape::nx, shape::ny, shape::sea);
  static_assert(shape::bins % chunk == 0);
  static constexpr auto spectral_size = shape::sea * ww::prop::ktp3_work_reals(shape::nk, shape::nth);
  static constexpr auto scratch_size = spectral_size > chunk * nwr ? spectral_size : chunk * nwr;
  int start_ = 0;
  int counts_[ww::prop::kMap3NCounts]{};
  std::vector<Step> schedule_;
  SpatialGrid* spatial_ = nullptr;
  int* indices_ = nullptr;
  full_case::DiaTables* dia_ = nullptr;
  full_case::SourceGrid* sources_ = nullptr;
  SpectralGrid* spectral_ = nullptr;
  Step* clock_ = nullptr;
  float* scratch_ = nullptr;
  PropagationMaps* maps_ = nullptr;
  float* inputs_ = nullptr;
  float* bins_ = nullptr;
  full_case::Dispersion* dispersion_ = nullptr;
};

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc < 3 || argc > 4) {
      std::cerr << "usage: ww3_cuda --inspect-grid|--inspect-clock|--forecast|--initialize-only CASE_DIR [INITIAL_GRID | --metocean-output]\n";
      return 64;
    }
    const std::string_view mode(argv[1]);
    const bool metocean_output = mode == "--forecast" && argc == 4 &&
                                 std::string_view(argv[3]) == "--metocean-output";
    if ((mode != "--forecast" && mode != "--inspect-grid" && mode != "--inspect-clock" && mode != "--initialize-only") ||
        (argc == 4 && !metocean_output && mode != "--initialize-only")) {
      std::cerr << "ww3_cuda: invalid command or output path\n";
      return 64;
    }
    const std::filesystem::path dir(argv[2]);
    Grid grid = read_grid(dir / "mod_def.ww3");
    if (metocean_output) grid.output_slots = 25;
    const char* physics = std::getenv("WW_KOKKOS_METOCEAN_714");
    if (grid.sources) grid.sources->p.metocean714 = physics && std::string_view(physics) == "1";
    std::cout << grid.nx << " x " << grid.ny << ", " << grid.nsea << " sea points, "
              << grid.nth << " directions, " << grid.nk << " frequencies\n";
    if (mode != "--inspect-grid") {
      if (std::filesystem::exists(dir / "restart.ww3")) {
        throw std::runtime_error("restart.ww3 is unsupported by calm initialization");
      }
      int devices = 0;
      check(cudaGetDeviceCount(&devices), "count visible devices");
      if (devices != 1) throw std::runtime_error("expose exactly one CUDA device");
      check(cudaSetDevice(0), "select device");
      if (mode == "--inspect-clock") {
        print_schedule(grid);
        return 0;
      }
      const bool gfs = grid.spatial.flagll != 0;
      const auto wind = read_wind(dir / "ww3_shel.nml", gfs);
      const Spectrum spectrum(grid, wind,
                              gfs ? read_fields(dir / "wind.ww3", wind) : std::vector<float>{});
      if (mode == "--forecast") {
        spectrum.forecast(grid, "out_grd.ww3");
        std::cout << "Completed " << wind.hours << " h on CUDA device 0\n";
        return 0;
      }
      if (argc == 4) spectrum.write_initial_grid(grid, argv[3]);
      std::cout << "Calm spectrum initialized on CUDA device 0\n";
    }
  } catch (const std::exception& error) {
    std::cerr << "ww3_cuda: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
