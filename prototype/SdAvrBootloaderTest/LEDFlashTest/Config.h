#ifndef LED_FLASH_TEST_CONFIG_H
#define LED_FLASH_TEST_CONFIG_H

#include <Arduino.h>
#include <stdint.h>

// PUP1 SD-updater container limits used by the reader diagnostic.
constexpr uint8_t SD_PUP1_HEADER_SIZE = 12;
constexpr uint32_t SD_PUP1_MAX_PAYLOAD_SIZE = 0x7000UL;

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
