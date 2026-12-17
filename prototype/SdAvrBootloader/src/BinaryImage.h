#pragma once

#include "IntelHexParser.h"
#include <stdint.h>

namespace SdAvrBootloader {

enum class BinError : uint8_t {
  None, InvalidHeader, InvalidLength, ChecksumMismatch, TrailingData,
  ReaderError, WriterError
};

struct BinReport {
  BinError error;
  uint32_t imageBytes;
  uint32_t expectedCrc32;
  uint32_t actualCrc32;
};

// Container format: "PUP1", uint32 payload length (little-endian),
// uint32 IEEE CRC-32 of payload (little-endian), then exactly length bytes.
// The complete image is validated before the writer is started.
bool updateBinaryImage(ByteReader &reader, ByteWriter &writer,
                       uint32_t applicationLimit, BinReport *report = 0);
const char *binErrorName(BinError error);

} // namespace SdAvrBootloader
