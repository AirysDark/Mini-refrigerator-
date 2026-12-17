#ifndef LED_FLASH_TEST_CONFIG_H
#define LED_FLASH_TEST_CONFIG_H

#include <Arduino.h>

struct LedFlashConfig {
  uint8_t rapidFlashCount;
  unsigned long rapidHalfPeriodMs;
  unsigned long slowHalfPeriodMs;
  bool useExternalLed;
};

// Runtime-readable defaults are defined in Config.cpp.
// Change those values to tune the external LED without editing flash logic.
const LedFlashConfig& ledFlashConfig();

#endif
