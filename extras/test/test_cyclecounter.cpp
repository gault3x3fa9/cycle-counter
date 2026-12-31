/*
 * Host unit tests for cyclecount_math.h (pure functions only).
 *
 * CycleCounter.h is intentionally NOT included here: it requires Arduino.h,
 * which is not available on the host. That split is by design.
 *
 * Build & run (see extras/test/run_tests.sh):
 *   g++ -Wall -Wextra -Wpedantic -std=gnu++11 -I src \
 *       extras/test/test_cyclecounter.cpp -o cc_test && ./cc_test
 */

#include "cyclecount_math.h"

#include <cmath>
#include <cstdio>

static int failures = 0;

#define CC_CHECK(cond)                                             \
  do {                                                             \
    if (!(cond)) {                                                 \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      ++failures;                                                  \
    }                                                              \
  } while (0)

static void test_elapsed_cycles(void) {
  using cyclecount::elapsed_cycles;

  CC_CHECK(elapsed_cycles(100U, 200U) == 100U); /* no wrap */
  CC_CHECK(elapsed_cycles(0xFFFFFFF0U, 0x10U) == 32U); /* across wrap */
  CC_CHECK(elapsed_cycles(0x12345678U, 0x12345678U) == 0U); /* same */
  CC_CHECK(elapsed_cycles(0U, 0xFFFFFFFFU) == 4294967295U);
}

static void test_to_us(void) {
  using cyclecount::to_us;

  CC_CHECK(std::fabs(to_us(240000000U, 240000000U) - 1000000.0f) <= 0.001f);
  CC_CHECK(std::fabs(to_us(16000U, 16000000U) - 1000.0f) <= 0.001f);
  CC_CHECK(to_us(0U, 16000000U) == 0.0f);
}

static void test_to_ms(void) {
  using cyclecount::to_ms;

  CC_CHECK(std::fabs(to_ms(240000000U, 240000000U) - 1000.0f) <= 0.001f);
}

static void test_overhead_median(void) {
  using cyclecount::overhead_median;

  uint32_t odd[3] = {3U, 1U, 2U};
  CC_CHECK(overhead_median(odd, 3U) == 2.0f);

  uint32_t even[4] = {4U, 1U, 3U, 2U};
  CC_CHECK(overhead_median(even, 4U) == 2.5f);

  uint32_t single[1] = {7U};
  CC_CHECK(overhead_median(single, 1U) == 7.0f);
}

static void test_micros_to_cycles(void) {
  using cyclecount::micros_to_cycles;
  using cyclecount::to_us;

  /* 1000 us at 16 MHz = 16,000 cycles (16 cycles per microsecond). */
  CC_CHECK(micros_to_cycles(1000U, 16000000U) == 16000U);
  /* 100 us at 240 MHz = 24,000 cycles (240 cycles per microsecond). */
  CC_CHECK(micros_to_cycles(100U, 240000000U) == 24000U);
  /* Round-trip: us -> cycles -> us must be the identity. */
  CC_CHECK(std::fabs(to_us(micros_to_cycles(1000U, 16000000U),
                           16000000U) -
                     1000.0f) <= 0.001f);
}

int main(void) {
  test_elapsed_cycles();
  test_to_us();
  test_to_ms();
  test_overhead_median();
  test_micros_to_cycles();

  if (failures != 0) {
    std::printf("%d check(s) FAILED\n", failures);
    return 1;
  }
  std::printf("all checks passed\n");
  return 0;
}
