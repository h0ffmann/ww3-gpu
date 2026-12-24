// SPDX-License-Identifier: MIT
#include <bit>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <sycl/sycl.hpp>

#include "srce_softfloat_ops.hpp"

namespace {

struct Input {
  std::uint32_t a, b;
  std::uint64_t x, y;
};

struct Result {
  std::uint64_t product, sum, difference, quotient, root;
  std::uint32_t attenuation, reflection;
  bool less, equal;
};

constexpr unsigned sample_count = 65536;

std::uint64_t next_bits(std::uint64_t& state) {
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return state;
}

std::uint64_t finite_binary64(std::uint64_t bits) {
  constexpr std::uint64_t exponent = 0x7ff0000000000000ULL;
  return (bits & exponent) == exponent ? bits ^ (1ULL << 52) : bits;
}

std::uint32_t finite_binary32(std::uint32_t bits) {
  constexpr std::uint32_t exponent = 0x7f800000U;
  return (bits & exponent) == exponent ? bits ^ (1U << 23) : bits;
}

}  // namespace

int main() {
  sycl::queue queue(sycl::gpu_selector_v);
  const auto device = queue.get_device();
  if (device.get_backend() != sycl::backend::ext_oneapi_level_zero ||
      device.get_info<sycl::info::device::vendor_id>() != 0x8086 ||
      device.has(sycl::aspect::fp64)) {
    std::cerr << "Select an Intel Level Zero GPU that does not advertise FP64.\n";
    return 2;
  }

  auto* inputs = sycl::malloc_shared<Input>(sample_count, queue);
  auto* output = sycl::malloc_shared<Result>(sample_count, queue);
  if (!inputs || !output) {
    if (inputs) sycl::free(inputs, queue);
    if (output) sycl::free(output, queue);
    std::cerr << "Could not allocate SYCL shared memory.\n";
    return 2;
  }

  std::uint64_t state = 0x123123123ULL;
  for (unsigned i = 0; i < sample_count; ++i) {
    inputs[i] = {finite_binary32(static_cast<std::uint32_t>(next_bits(state))),
                 finite_binary32(static_cast<std::uint32_t>(next_bits(state))),
                 finite_binary64(next_bits(state)), finite_binary64(next_bits(state))};
  }
  inputs[0] = {0x80000000U, 0x3f800000U, 0x8000000000000000ULL, 0x3ff0000000000000ULL};
  inputs[1] = {1U, 0x3f800000U, 1ULL, 0x3ff0000000000000ULL};

  queue.parallel_for(sycl::range<1>(sample_count), [=](sycl::id<1> i) {
    const auto [a, b, x, y] = inputs[i];
    output[i] = {f64_mul({x}, {y}).v, f64_add({x}, {y}).v, f64_sub({x}, {y}).v,
                 f64_div({x}, {y}).v, f64_sqrt({x & 0x7fffffffffffffffULL}).v,
                 std::bit_cast<std::uint32_t>(ww::srce::softfloat_ops::attenuated_spectrum(
                     std::bit_cast<float>(a), std::bit_cast<float>(b))),
                 std::bit_cast<std::uint32_t>(ww::srce::softfloat_ops::reflection_length(
                     x & 0x7fffffffffffffffULL)),
                 f64_lt({x}, {y}), f64_eq({x}, {y})};
  }).wait_and_throw();

  unsigned multiply = 0, add = 0, subtract = 0, divide = 0, sqrt = 0, attenuation = 0;
  unsigned less = 0, equal = 0, reflection = 0;
  for (unsigned i = 0; i < sample_count; ++i) {
    const auto [a, b, x_bits, y_bits] = inputs[i];
    const double x = std::bit_cast<double>(x_bits);
    const double y = std::bit_cast<double>(y_bits);
    const double a_wide = static_cast<double>(std::bit_cast<float>(a));
    const double b_wide = static_cast<double>(std::bit_cast<float>(b));
    const double product = a_wide * b_wide;
    multiply += output[i].product != std::bit_cast<std::uint64_t>(x * y);
    add += output[i].sum != std::bit_cast<std::uint64_t>(x + y);
    subtract += output[i].difference != std::bit_cast<std::uint64_t>(x - y);
    divide += output[i].quotient != std::bit_cast<std::uint64_t>(x / y);
    sqrt += output[i].root != std::bit_cast<std::uint64_t>(std::sqrt(std::fabs(x)));
    attenuation += output[i].attenuation != std::bit_cast<std::uint32_t>(static_cast<float>(product));
    const float length = static_cast<float>(5. * std::sqrt(std::fabs(x)) *
                                            ww::srce::softfloat_ops::dera_radius);
    reflection += output[i].reflection != std::bit_cast<std::uint32_t>(length);
    less += output[i].less != (x < y);
    equal += output[i].equal != (x == y);
  }

  sycl::free(inputs, queue);
  sycl::free(output, queue);
  std::cout << device.get_info<sycl::info::device::name>() << " fp64=0 inputs=" << sample_count
            << " mul_diff=" << multiply << " add_diff=" << add << " sub_diff=" << subtract
            << " div_diff=" << divide << " sqrt_diff=" << sqrt
            << " widen_mul_narrow_diff=" << attenuation
            << " reflection_diff=" << reflection << " less_diff=" << less << " equal_diff=" << equal << '\n';
  return (multiply || add || subtract || divide || sqrt || attenuation || reflection || less || equal) ? 1 : 0;
}
