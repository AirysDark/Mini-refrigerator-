#pragma once

#include <Arduino.h>

namespace SdAvrBootloader {

struct UpdateResult {
  bool success;
  uint8_t errorCode;
  uint32_t bytesProgrammed;
  uint32_t highestAddressExclusive;
};

// Opens the configured HEX file on the SD card, validates it completely,
// then programs application flash. This is safe to call only from a custom
// bootloader image correctly linked into the MCU boot section.
UpdateResult updateFromSd();

} // namespace SdAvrBootloader
