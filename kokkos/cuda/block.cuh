// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdint>
#include <type_traits>

// CUDA operations used by the translated WW3 source routines. Every range
// belongs to one block. The original explicit barriers order dependent loops.
namespace ww_cuda {
struct Block {
  using execution_space = Block;
  __device__ int team_rank() const { return threadIdx.x; }
  __device__ int team_size() const { return blockDim.x; }
  __device__ void team_barrier() const { __syncthreads(); }
};
struct TeamThreadRange {
  int begin, end;
  __device__ TeamThreadRange(Block, int n) : begin(0), end(n) {}
  __device__ TeamThreadRange(Block, int a, int b) : begin(a), end(b) {}
};
template <class Fn>
__device__ inline void parallel_for(TeamThreadRange range, Fn body) {
  for (int i = range.begin + threadIdx.x; i < range.end; i += blockDim.x) body(i);
}
__host__ __device__ inline Block PerTeam(Block b) { return b; }
template <class Fn>
__device__ inline void single(Block, Fn body) {
  if (threadIdx.x == 0) body();
}
template <class To, class From>
__host__ __device__ inline To bit_cast(From value) {
  static_assert(sizeof(To) == sizeof(From));
  To result;
  memcpy(&result, &value, sizeof(result));
  return result;
}
template <class T>
__host__ __device__ inline T max(T a, T b) { return a < b ? b : a; }
struct LayoutLeft {};
struct LayoutRight {};
struct HostSpace {};
struct DefaultExecutionSpace { using memory_space = Block; };
template <class, class> struct SpaceAccessibility { static constexpr bool accessible = false; };
template <class T, class... Layout>
struct View {
  using Value = std::remove_pointer_t<std::remove_pointer_t<std::remove_pointer_t<T>>>;
  Value* base = nullptr;
  int rows = 0, cols = 0;
  __host__ __device__ Value* data() const { return base; }
  __host__ __device__ int extent(int dim) const { return dim ? cols : rows; }
  __host__ __device__ int stride(int dim) const { return dim ? rows : 1; }
  __host__ __device__ Value& operator()(int i, int j = 0, int k = 0) const {
    return base[i + rows * (j + cols * k)];
  }
};
}  // namespace ww_cuda
