/*
  CycleBench

  Micro-benchmark for the CycleCounter library: measures digitalWrite,
  sqrtf and atan2f over N iterations each, compensates with
  overhead_cycles() and prints a table (operation, cycles/op, us/op).

  Compiles on ANY board: on ARM Cortex-M3+ the DWT cycle counter is used,
  on other cores (AVR, ESP32, RP2040) the micros() fallback (approximate).

  This example is part of the CycleCounter library.
  https://github.com/gault3x3fa9/cycle-counter
*/

#include <math.h>
#include <CycleCounter.h>

// Some cores (e.g. ESP32 generic) do not define LED_BUILTIN.
#ifndef LED_BUILTIN
#define LED_BUILTIN 2  // typical dev-board LED pin; adjust for your board
#endif

// F_CPU is defined by all mainstream Arduino cores; fall back to 48 MHz.
#ifndef F_CPU
#define F_CPU 48000000UL
#endif

CycleCounter counter;

const uint32_t kIterations = 1000;
volatile float g_sink = 0.0f;

void reportRow(const char *name, uint32_t total, uint32_t overhead) {
  const uint32_t net = (total > overhead) ? (total - overhead) : 0U;
  const uint32_t perOp = net / kIterations;
  Serial.print(name);
  Serial.print((unsigned long)perOp);
  Serial.print(" cycles/op  ");
  Serial.print(cyclecount::to_us(perOp, counter.cpu_hz()), 3);
  Serial.println(" us/op");
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // give serial monitors time to attach

  pinMode(LED_BUILTIN, OUTPUT);
  counter.begin(F_CPU);

  Serial.println();
  Serial.println("CycleCounter bench");
  Serial.print("cpu_hz: ");
  Serial.println((unsigned long)counter.cpu_hz());
  Serial.print("path: ");
  Serial.println(CYCLECOUNT_DWT ? "DWT->CYCCNT"
                                : "micros() fallback (approximate)");
  Serial.print("iterations: ");
  Serial.println((unsigned long)kIterations);
  Serial.println();

  const uint32_t overhead = counter.overhead_cycles();
  Serial.print("measurement overhead: ");
  Serial.print((unsigned long)overhead);
  Serial.println(" cycles (median of 32)");
  Serial.println();
  Serial.println("operation       cycles/op  us/op");

  // Loop baseline: the volatile store keeps the loop from being optimized
  // away, so this measures loop + store per iteration.
  {
    volatile uint32_t dummy = 0;
    const uint32_t start = counter.cycles();
    for (uint32_t i = 0; i < kIterations; ++i) {
      dummy = i;
    }
    (void)dummy;  // read once so the volatile sink is "used"
    reportRow("loop baseline   ", counter.elapsed(start), overhead);
  }

  // digitalWrite
  {
    const uint32_t start = counter.cycles();
    for (uint32_t i = 0; i < kIterations; ++i) {
      digitalWrite(LED_BUILTIN, (i & 1U) ? HIGH : LOW);
    }
    reportRow("digitalWrite    ", counter.elapsed(start), overhead);
  }

  // sqrtf
  {
    const uint32_t start = counter.cycles();
    for (uint32_t i = 0; i < kIterations; ++i) {
      g_sink += sqrtf(static_cast<float>(i & 0xFFU));
    }
    reportRow("sqrtf           ", counter.elapsed(start), overhead);
  }

  // atan2f
  {
    const uint32_t start = counter.cycles();
    for (uint32_t i = 0; i < kIterations; ++i) {
      g_sink += atan2f(static_cast<float>(i & 0x7FU), 3.0f);
    }
    reportRow("atan2f          ", counter.elapsed(start), overhead);
  }

  Serial.println();
  Serial.println("done.");
}

void loop() {
}
