/*
  ScopedTiming

  Scope-based timing with ScopedTimer: prints "label: N cycles (X us)"
  over Serial when each scope exits.

  Compiles on ANY board: DWT cycle counting on ARM Cortex-M3+, micros()
  fallback (approximate) elsewhere.

  This example is part of the CycleCounter library.
  https://github.com/gault3x3fa9/cycle-counter
*/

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

void setup() {
  Serial.begin(115200);
  delay(1500);  // give serial monitors time to attach

  pinMode(LED_BUILTIN, OUTPUT);
  counter.begin(F_CPU);

  Serial.println();
  Serial.println("ScopedTiming example");
  Serial.print("path: ");
  Serial.println(CYCLECOUNT_DWT ? "DWT->CYCCNT"
                                : "micros() fallback (approximate)");
  Serial.println();

  {
    ScopedTimer t(counter, "delay(10)");
    delay(10);
  }

  {
    ScopedTimer t(counter, "sum 0..999");
    volatile uint32_t sum = 0;
    for (uint32_t i = 0; i < 1000; ++i) {
      sum += i;
    }
    (void)sum;
  }

  {
    ScopedTimer t(counter, "100x digitalWrite");
    for (uint32_t i = 0; i < 100; ++i) {
      digitalWrite(LED_BUILTIN, (i & 1U) ? HIGH : LOW);
    }
  }

  Serial.println();
}

void loop() {
}
