#ifndef CYCLECOUNTER_H
#define CYCLECOUNTER_H

/**
 * @file CycleCounter.h
 * @brief Cycle-accurate timing on ARM Cortex-M3+ (DWT CYCCNT) with an
 *        honest micros() fallback for AVR, ESP32 and RP2040/M0+.
 *
 * Header-only, C++11, no dynamic allocation. Wrap math, unit conversion
 * and the median live in cyclecount_math.h, which is pure and
 * host-testable; this header needs Arduino.h (by design) and is compiled
 * in CI against Uno (AVR), ESP32 and STM32.
 */

#include <Arduino.h>

#include "cyclecount_math.h"

/*
 * Capability detection.
 *
 * DWT->CYCCNT exists on ARMv7-M and later (Cortex-M3/M4/M7: Teensy 3.x/4.x,
 * STM32, Portenta and most M3/M4/M7 boards). Cortex-M0/M0+ (ARMv6-M, e.g.
 * RP2040) has no CYCCNT, so those cores stay on the fallback path.
 *
 * The DWT register block is referenced ONLY in CYCLECOUNT_DWT builds.
 */
#if defined(ARDUINO_ARCH_RP2040) || \
    (defined(__ARM_ARCH) && (__ARM_ARCH < 7))
/* RP2040 / Cortex-M0+ (ARMv6-M): no DWT CYCCNT. */
#define CYCLECOUNT_DWT 0
#elif defined(__arm__) || defined(ARDUINO_ARCH_STM32) || \
    defined(TEENSYDUINO) || defined(ARDUINO_ARCH_MBED_PORTENTA)
#define CYCLECOUNT_DWT 1
#else
#define CYCLECOUNT_DWT 0
#endif

/**
 * Free-running 32-bit cycle counter with one API on every board.
 *
 * Typical use:
 * @code
 *   CycleCounter counter;
 *   void setup() {
 *     Serial.begin(115200);
 *     counter.begin(F_CPU);
 *   }
 *   void loop() {
 *     const uint32_t start = counter.cycles();
 *     do_work();
 *     const uint32_t elapsed = counter.elapsed(start);
 *     Serial.println(cyclecount::to_us(elapsed, counter.cpu_hz()));
 *   }
 * @endcode
 */
class CycleCounter {
 public:
  /**
   * Initialize for a CPU running at cpu_hz (must be non-zero, e.g. F_CPU).
   *
   * On DWT-capable cores this enables the cycle counter with the standard
   * CMSIS sequence:
   *   CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
   *   DWT->CYCCNT = 0;
   *   DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
   * Otherwise cpu_hz is stored for the micros() fallback.
   */
  void begin(uint32_t cpu_hz) {
#if CYCLECOUNT_DWT
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
#endif
    cpu_hz_ = cpu_hz;
  }

  /**
   * Raw 32-bit free-running cycle count.
   *
   * DWT builds read DWT->CYCCNT (exact). Fallback builds derive it from
   * micros(), which is approximate: its resolution (4 us on an Uno) and
   * any clock changes limit the accuracy.
   *
   * The value wraps every 2^32 cycles (17.9 s at 240 MHz, 268 s at
   * 16 MHz); use elapsed() for wrap-safe deltas.
   */
  uint32_t cycles() const {
#if CYCLECOUNT_DWT
    return DWT->CYCCNT;
#else
    return cyclecount::micros_to_cycles(micros(), cpu_hz_);
#endif
  }

  /**
   * Wrap-aware elapsed cycles between start and the current cycles().
   */
  uint32_t elapsed(uint32_t start) const {
    return cyclecount::elapsed_cycles(start, cycles());
  }

  /** CPU frequency in Hz, as passed to begin(). */
  uint32_t cpu_hz() const { return cpu_hz_; }

  /**
   * Calibrate the per-measurement overhead.
   *
   * Takes `iterations` samples (default 32, clamped to [1, 32] to bound
   * stack use), each timing an empty measurement (a back-to-back pair of
   * cycles() reads), and returns the median sample: the typical cost in
   * cycles of taking one measurement. Subtract it from measured totals to
   * compensate.
   */
  uint32_t overhead_cycles(uint8_t iterations = 32) const {
    if (iterations < 1U) {
      iterations = 1U;
    }
    if (iterations > kMaxOverheadSamples) {
      iterations = kMaxOverheadSamples;
    }
    uint32_t samples[kMaxOverheadSamples];
    for (uint8_t i = 0; i < iterations; ++i) {
      const uint32_t start = cycles();
      const uint32_t end = cycles(); /* nothing in between */
      samples[i] = cyclecount::elapsed_cycles(start, end);
    }
    return static_cast<uint32_t>(
        cyclecount::overhead_median(samples, iterations));
  }

 private:
  enum { kMaxOverheadSamples = 32 };
  uint32_t cpu_hz_;
};

/**
 * Scope-based timing: prints "label: N cycles (X us)" over Serial when the
 * scope exits. Serial must have been begun before the scope ends.
 */
class ScopedTimer {
 public:
  ScopedTimer(CycleCounter &counter, const char *label)
      : counter_(counter), label_(label), start_(counter.cycles()) {}

  ~ScopedTimer() {
    const uint32_t elapsed = counter_.elapsed(start_);
    Serial.print(label_);
    Serial.print(": ");
    Serial.print(static_cast<unsigned long>(elapsed));
    Serial.print(" cycles (");
    Serial.print(cyclecount::to_us(elapsed, counter_.cpu_hz()), 3);
    Serial.println(" us)");
  }

 private:
  CycleCounter &counter_;
  const char *label_;
  uint32_t start_;
};

#endif /* CYCLECOUNTER_H */
