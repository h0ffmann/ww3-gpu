// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cuda_runtime.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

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
      !input.read(reinterpret_cast<char*>(record.data()), record.size()) ||
      !input.read(reinterpret_cast<char*>(marker.data()), marker.size()) ||
      read_word(marker.data()) != Size) {
    throw std::runtime_error("unexpected or truncated mod_def.ww3 record");
  }
  return record;
}

struct Grid {
  std::uint32_t nx, ny, nsea, nth, nk;
};

Grid read_grid(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) throw std::runtime_error("cannot open " + path.string());

  const auto header = read_record<433>(input);
  constexpr std::string_view expected = "WAVEWATCH III MODEL DEFINITION FILE2024-11-25";
  const std::string_view id(reinterpret_cast<const char*>(header.data()), expected.size());
  if (id != expected) throw std::runtime_error("unsupported model definition identifier or version");

  const auto* dims = header.data() + expected.size();
  const Grid grid{read_word(dims), read_word(dims + 4), read_word(dims + 8),
                  read_word(dims + 12), read_word(dims + 16)};
  if (grid.nx != 120 || grid.ny != 80 || grid.nsea != 9204 || grid.nth != 24 ||
      grid.nk != 24 || read_word(dims + 20) != 0 || read_word(dims + 24) != 0) {
    throw std::runtime_error("expected the full-case dimensions with no boundary points");
  }

  read_record<8>(input);  // Two empty boundary point lists.
  const auto geometry = read_record<12>(input);
  if (read_word(geometry.data()) != 1 || read_word(geometry.data() + 4) != 0 ||
      read_word(geometry.data() + 8) != UINT32_MAX) {
    throw std::runtime_error("expected an open rectilinear Cartesian grid");
  }
  read_record<16>(input);  // Rectilinear spacing and origin.
  return grid;
}

void check(cudaError_t status, const char* operation) {
  if (status != cudaSuccess) {
    throw std::runtime_error(std::string(operation) + ": " + cudaGetErrorString(status));
  }
}

class Spectrum {
 public:
  explicit Spectrum(const Grid& grid) {
    // W3WDATMD:491 includes the column at index zero. The LN1 calm start
    // without a restart file sets every bin to +0 (W3INITMD:1180–1182).
    const std::size_t bytes = std::size_t{grid.nth} * grid.nk * (grid.nsea + 1) * sizeof(float);
    check(cudaMalloc(&bins_, bytes), "allocate device spectrum");
    try {
      check(cudaMemset(bins_, 0, bytes), "initialize calm spectrum");
      check(cudaDeviceSynchronize(), "complete calm initialization");
    } catch (...) {
      cudaFree(bins_);
      throw;
    }
  }

  Spectrum(const Spectrum&) = delete;
  Spectrum& operator=(const Spectrum&) = delete;
  ~Spectrum() { cudaFree(bins_); }

 private:
  float* bins_ = nullptr;
};

}  // namespace

int main(int argc, char** argv) {
  try {
    if (argc != 3) {
      std::cerr << "usage: ww3_cuda --inspect-grid|--initialize-only CASE_DIR\n";
      return 64;
    }
    const std::string_view mode(argv[1]);
    if (mode != "--inspect-grid" && mode != "--initialize-only") {
      std::cerr << "ww3_cuda: forecast time stepping is unavailable\n";
      return 64;
    }
    const std::filesystem::path dir(argv[2]);
    const Grid grid = read_grid(dir / "mod_def.ww3");
    std::cout << grid.nx << " x " << grid.ny << ", " << grid.nsea << " sea points, "
              << grid.nth << " directions, " << grid.nk << " frequencies\n";
    if (mode == "--initialize-only") {
      if (std::filesystem::exists(dir / "restart.ww3")) {
        throw std::runtime_error("restart.ww3 is unsupported by calm initialization");
      }
      int devices = 0;
      check(cudaGetDeviceCount(&devices), "count visible devices");
      if (devices != 1) throw std::runtime_error("expose exactly one CUDA device");
      check(cudaSetDevice(0), "select device");
      const Spectrum spectrum(grid);
      std::cout << "Calm spectrum initialized on CUDA device 0\n";
    }
  } catch (const std::exception& error) {
    std::cerr << "ww3_cuda: " << error.what() << '\n';
    return 1;
  }
}
