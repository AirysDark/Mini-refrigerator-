#ifndef LED_FLASH_TEST_CONFIG_H
#define LED_FLASH_TEST_CONFIG_H

#include <Arduino.h>

struct LedFlashConfig {
  uint8_t rapidFlashCount;
  unsigned long rapidHalfPeriodMs;
  unsigned long slowHalfPeriodMs;
  bool useOnboardLed;
  bool useExternalLed;
};

// Runtime-readable defaults are defined in Config.cpp.
// Change those values to tune the test without editing the flash logic.
const LedFlashConfig& ledFlashConfig();

#endif
