// Launch timing only. The structured mask is not a PDLIB mesh.
#include <cuda_runtime.h>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>

extern "C" cudaError_t ww3_cuda_set_iobpa_pdlib(
    int, const int*, const int*, std::int64_t, std::int8_t*, cudaStream_t);

void check(cudaError_t status) {
    if (status != cudaSuccess) throw std::runtime_error(cudaGetErrorString(status));
}

int main(int argc, char** argv) {
    if (argc != 2 && argc != 3) return 2;
    constexpr int nodes = 241 * 41;
    std::ifstream input(argv[1]);
    std::vector<int> mask(nodes), ids(nodes);
    for (auto& flag : mask) {
        if (!(input >> flag)) return 2;
    }
    input >> std::ws;
    if (!input.eof()) return 2;
    std::iota(ids.begin(), ids.end(), 1);
    int *map, *index;
    std::int8_t* flags;
    constexpr auto bytes = nodes * sizeof(int);
    check(cudaMalloc(&map, bytes));
    check(cudaMalloc(&index, bytes));
    check(cudaMalloc(&flags, nodes * sizeof(*flags)));
    check(cudaMemcpy(map, mask.data(), bytes, cudaMemcpyHostToDevice));
    check(cudaMemcpy(index, ids.data(), bytes, cudaMemcpyHostToDevice));
    const auto launch = [&]() {
        check(ww3_cuda_set_iobpa_pdlib(nodes, index, map, 1, flags, nullptr));
    };
    for (int i = 0; i < 3; ++i) launch();
    using Clock = std::chrono::steady_clock;
    constexpr int calls = 20;
    const auto start = Clock::now();
    for (int i = 0; i < calls; ++i) launch();
    const std::chrono::duration<double, std::micro> elapsed = Clock::now() - start;
    std::cout << elapsed.count() / calls << '\n';
    if (argc == 3) {
        std::vector<std::int8_t> result(nodes);
        check(cudaMemcpy(result.data(), flags, nodes, cudaMemcpyDeviceToHost));
        std::ofstream output(argv[2], std::ios::binary);
        output.write(reinterpret_cast<const char*>(result.data()), nodes);
        output.close();
        if (!output) return 3;
    }
    check(cudaFree(flags));
    check(cudaFree(index));
    check(cudaFree(map));
}
