# Changelog

All notable changes to this project are documented in this file.

## [1.0.0]

Initial release.

- Cycle-accurate counting via DWT `CYCCNT` on ARM Cortex-M3+ (Teensy 3.x/4.x,
  STM32, Portenta, most M3/M4/M7), enabled with the standard CMSIS sequence.
- `micros()`-based fallback (approximate) for AVR, ESP32, RP2040/M0+.
- Pure, host-testable 32-bit wrap math in `cyclecount_math.h`:
  `elapsed_cycles`, `to_us`, `to_ms`, `micros_to_cycles`, `overhead_median`.
- `overhead_cycles()` measurement-overhead calibration (median of samples).
- `ScopedTimer` for scope-level timing printed over `Serial`.
- Examples: `CycleBench`, `ScopedTiming`.
- CI: host unit tests (g++), arduino-lint, example compilation for
  Uno/ESP32/STM32.
