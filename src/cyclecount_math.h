#ifndef CYCLECOUNT_MATH_H
#define CYCLECOUNT_MATH_H

/**
 * @file cyclecount_math.h
 * @brief Pure, host-testable helpers for 32-bit wrap-around cycle math.
 *
 * This header deliberately includes no Arduino headers and touches no
 * hardware, so it compiles with a host g++ and is covered by unit tests
 * (extras/test/test_cyclecounter.cpp). C++11, no dynamic allocation.
 */

#include <stddef.h>
#include <stdint.h>

namespace cyclecount {

/**
 * Wrap-aware elapsed cycles between two raw 32-bit counter readings.
 *
 * Correct across a single 2^32 wraparound of the counter: the subtraction
 * is modular arithmetic, so e.g. (0xFFFFFFF0, 0x10) yields 32.
 */
inline uint32_t elapsed_cycles(uint32_t start, uint32_t end) {
  return static_cast<uint32_t>(end - start);
}

/**
 * Convert cycles to microseconds. cpu_hz must be non-zero.
 */
inline float to_us(uint32_t cycles, uint32_t cpu_hz) {
  return (static_cast<float>(cycles) * 1000000.0f) /
         static_cast<float>(cpu_hz);
}

/**
 * Convert cycles to milliseconds. cpu_hz must be non-zero.
 */
inline float to_ms(uint32_t cycles, uint32_t cpu_hz) {
  return (static_cast<float>(cycles) * 1000.0f) /
         static_cast<float>(cpu_hz);
}

/**
 * Convert microseconds to cycles. cpu_hz must be non-zero.
 *
 * The product is computed in 64 bits so it does not overflow before the
 * division (e.g. 1000 us at 240 MHz).
 */
inline uint32_t micros_to_cycles(uint32_t us, uint32_t cpu_hz) {
  return static_cast<uint32_t>(
      (static_cast<uint64_t>(us) * static_cast<uint64_t>(cpu_hz)) /
      1000000ULL);
}

namespace detail {

/**
 * k-th smallest (0-based) element of samples[0..n), for 0 <= k < n.
 *
 * Counts, per candidate, how many elements are smaller and how many are
 * equal: the element whose rank interval contains k is the answer. This
 * yields the same result as sorting a copy, without modifying the caller's
 * array and without allocating anything (O(n^2), n is small here).
 */
inline uint32_t kth_smallest(const uint32_t *samples, size_t n, size_t k) {
  for (size_t i = 0; i < n; ++i) {
    const uint32_t candidate = samples[i];
    size_t smaller = 0;
    size_t equal = 0;
    for (size_t j = 0; j < n; ++j) {
      if (samples[j] < candidate) {
        ++smaller;
      } else if (samples[j] == candidate) {
        ++equal;
      }
    }
    if (smaller <= k && k < (smaller + equal)) {
      return candidate;
    }
  }
  return 0U; /* not reached for n > 0 and k < n */
}

}  // namespace detail

/**
 * Median of samples[0..n).
 *
 * Equivalent to sorting a copy and taking the middle element: for odd n the
 * middle element; for even n the average of the two middle elements. For
 * n == 0 returns 0.0f. The input array is left unmodified and nothing is
 * allocated.
 */
inline float overhead_median(const uint32_t *samples, size_t n) {
  if (n == 0U) {
    return 0.0f;
  }
  if ((n & 1U) != 0U) { /* odd */
    return static_cast<float>(detail::kth_smallest(samples, n, n / 2));
  }
  /* even */
  const float lower =
      static_cast<float>(detail::kth_smallest(samples, n, (n / 2) - 1));
  const float upper =
      static_cast<float>(detail::kth_smallest(samples, n, n / 2));
  return (lower + upper) / 2.0f;
}

}  // namespace cyclecount

#endif /* CYCLECOUNT_MATH_H */
