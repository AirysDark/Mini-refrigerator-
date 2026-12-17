#pragma once

#include <Arduino.h>

namespace SdAvrBootloader {
struct UpdateResult {
  bool success;
  uint8_t errorCode;
  uint32_t bytesProgrammed;
  uint32_t highestAddressExclusive;
};

// Reads /FIRMWARE.BIN (PUP1 container) from SD and validates CRC-32 before
// programming. Safe only from a verified custom boot-section image.
UpdateResult updateFromSd();
}
