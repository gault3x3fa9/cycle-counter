# CycleCounter

Cycle-accurate timing for Arduino: DWT `CYCCNT` cycle counting on ARM
Cortex-M3+ (Teensy 3.x/4.x, STM32, Portenta) with an honest `micros()`
fallback for AVR, ESP32 and RP2040/M0+.

## Why

- **DWT CYCCNT is free.** Cortex-M3/M4/M7 cores ship a Data Watchpoint and
  Trace unit (DWT) with `CYCCNT`, a 32-bit counter that increments on every
  CPU clock. Reading it costs a single cycle; it needs no timer, no pin and
  no interrupt.
- **Wrap math is where timing code goes wrong.** `CYCCNT` is free-running
  and wraps every 2^32 cycles (17.9 s at 240 MHz, 268 s at 16 MHz), so a
  naive `end - start` breaks whenever a measurement straddles the wrap.
  `elapsed()` / `elapsed_cycles()` are wrap-aware.
- **Overhead compensation is where benchmarks go wrong.** Taking a
  measurement itself costs cycles. `overhead_cycles()` calibrates that cost
  (median of several samples) so results can subtract it.
- **One portable API with an honest fallback.** The same calls work on any
  Arduino board; where DWT is unavailable the `micros()` fallback is used
  and documented as approximate.

## Design

- Header-only: `src/CycleCounter.h` (hardware access, needs `Arduino.h`)
  and `src/cyclecount_math.h` (pure, host-testable wrap math, unit
  conversion and median). That split is intentional: the math header
  compiles on a host g++ and is unit-tested there.
- C++11, no dynamic allocation.
- `overhead_median()` computes the median without modifying the caller's
  array and without allocating (selection instead of sorting a copy); the
  result is identical to sort-and-pick-middle.
- `overhead_cycles()` clamps `iterations` to [1, 32] to bound stack use.

## API

| Symbol | Kind | Description |
| --- | --- | --- |
| `CycleCounter::begin(cpu_hz)` | method | Enable DWT `CYCCNT` (standard CMSIS sequence) on DWT-capable cores; store `cpu_hz` for the `micros()` fallback otherwise. `cpu_hz` must be non-zero. |
| `CycleCounter::cycles()` | method | Raw 32-bit count: `DWT->CYCCNT` on DWT builds; `micros_to_cycles(micros(), cpu_hz)` on the fallback path (approximate). |
| `CycleCounter::elapsed(start)` | method | Wrap-aware `uint32_t` delta since `start`. |
| `CycleCounter::overhead_cycles([iterations])` | method | Median cost of taking one measurement, from `iterations` (default 32, clamped to [1, 32]) samples. |
| `CycleCounter::cpu_hz()` | method | Frequency in Hz as passed to `begin()`. |
| `ScopedTimer(counter, label)` | class | Prints `label: N cycles (X us)` over `Serial` when the scope exits. |
| `cyclecount::elapsed_cycles(start, end)` | function | Wrap-aware delta `(uint32_t)(end - start)`. |
| `cyclecount::to_us(cycles, cpu_hz)` | function | Cycles to microseconds (`float`). |
| `cyclecount::to_ms(cycles, cpu_hz)` | function | Cycles to milliseconds (`float`). |
| `cyclecount::micros_to_cycles(us, cpu_hz)` | function | Microseconds to cycles (64-bit intermediate, `uint32_t` result). |
| `cyclecount::overhead_median(samples, n)` | function | Median: odd `n` -> middle, even `n` -> mean of the two middle. |

## Board support

| Boards | Path | Notes |
| --- | --- | --- |
| Teensy 3.x / 4.x | DWT (exact) | Cortex-M4 / M7 |
| STM32 (e.g. Nucleo-F401RE) | DWT (exact) | Cortex-M4. Some STM32 devices leave DWT locked: if `cycles()` stays 0, unlock with `DWT->LAR = 0xC5ACCE55` before `begin()` (not part of this library's sequence). |
| Arduino Portenta H7 | DWT (exact) | Cortex-M7 |
| most Cortex-M3/M4/M7 | DWT (exact) | any core whose CMSIS exposes DWT |
| AVR (Uno, Mega, Leonardo) | fallback (approximate) | `micros()`-derived; 4 us resolution on Uno |
| ESP32 | fallback (approximate) | `micros()`-derived; `F_CPU` may differ from the live clock |
| RP2040 / Cortex-M0+ | fallback (approximate) | M0+ has no `CYCCNT` |

## Examples

- `CycleBench` — measures `digitalWrite`, `sqrtf` and `atan2f` over N
  iterations with `overhead_cycles()` compensation and prints a table
  (operation, cycles/op, us/op). Compiles on any board (fallback path).
- `ScopedTiming` — `ScopedTimer` around a `delay()` and around a loop.

```cpp
#include <CycleCounter.h>

CycleCounter counter;

void setup() {
  Serial.begin(115200);
  delay(1500);            // let serial monitors attach
  counter.begin(F_CPU);

  const uint32_t start = counter.cycles();
  delay(10);
  const uint32_t elapsed = counter.elapsed(start);

  Serial.print("delay(10): ");
  Serial.print((unsigned long)elapsed);
  Serial.print(" cycles (");
  Serial.print(cyclecount::to_us(elapsed, counter.cpu_hz()), 3);
  Serial.println(" us)");
}

void loop() {
}
```

## Testing

host unit tests for wrap math/units/median (g++ in CI) + compiles on Uno/ESP32/STM32; the DWT path follows the standard CMSIS register sequence and is NOT yet run on ARM hardware.

## Local development

Run the host unit tests on this Windows machine (WSL Ubuntu, g++):

```
MSYS_NO_PATHCONV=1 wsl.exe -d Ubuntu -- bash /mnt/c/Users/dodic/Desktop/cycle-counter/extras/test/run_tests.sh
```

CI additionally lints the library (arduino-lint) and compiles both examples
for Uno (AVR, fallback), ESP32 (fallback) and STM32 Nucleo (DWT).

## License

MIT — see [LICENSE](LICENSE).
