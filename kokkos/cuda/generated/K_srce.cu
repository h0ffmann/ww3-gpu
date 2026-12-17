// SPDX-License-Identifier: LGPL-3.0-or-later
// Included by srce_shim.cpp. One CUDA block owns one sea point.
// Keep the existing device arithmetic and Kokkos team scratch layout.
template <class Member, class Body>
__global__ __launch_bounds__(256, 2) void native_srce(Body body, size_t shared_bytes,
                                                       size_t global_bytes, char* work) {
  extern __shared__ double shared[];
  const int pt = static_cast<int>(blockIdx.x);
  Member team(shared, 0, shared_bytes, work + global_bytes * pt, global_bytes,
              pt, static_cast<int>(gridDim.x));
  body(team);
}

template <class Member, class Body>
void launch_native_srce(cudaStream_t stream, int count, size_t shared_bytes,
                        size_t global_bytes, const Body& body) {
  if (count <= 0) return;
  if (global_bytes == 0 || global_bytes > SIZE_MAX / static_cast<size_t>(count))
    throw std::runtime_error("invalid native SRCE scratch size");
  char* work = nullptr;
  auto status = cudaMallocAsync(&work, global_bytes * static_cast<size_t>(count), stream);
  if (status != cudaSuccess) throw std::runtime_error(cudaGetErrorString(status));
  // Kokkos team ranks use threadIdx.y. No vector lanes or shared team reductions here.
  native_srce<Member><<<count, dim3(1, 64), shared_bytes, stream>>>(
      body, shared_bytes, global_bytes, work);
  status = cudaGetLastError();
  const auto released = cudaFreeAsync(work, stream);
  if (status != cudaSuccess) throw std::runtime_error(cudaGetErrorString(status));
  if (released != cudaSuccess) throw std::runtime_error(cudaGetErrorString(released));
}
