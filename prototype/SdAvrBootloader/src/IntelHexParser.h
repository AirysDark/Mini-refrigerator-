#pragma once

#include <stdint.h>

namespace SdAvrBootloader {

class ByteReader {
public:
  virtual ~ByteReader() {}
  // Returns 0..255 for a byte, or -1 at end/error.
  virtual int readByte() = 0;
  virtual bool rewind() = 0;
};

class ByteWriter {
public:
  virtual ~ByteWriter() {}
  virtual bool begin() = 0;
  virtual bool writeByte(uint32_t address, uint8_t value) = 0;
  virtual bool finish() = 0;
};

enum class HexError : uint8_t {
  None,
  LineTooLong,
  InvalidRecord,
  InvalidHexDigit,
  LengthMismatch,
  ChecksumMismatch,
  UnsupportedRecord,
  InvalidRecordLength,
  AddressOutOfRange,
  OutOfOrderData,
  MissingEof,
  MissingData,
  TrailingData,
  ReaderError,
  WriterError
};

struct HexReport {
  HexError error;
  uint32_t dataBytes;
  uint32_t highestAddressExclusive;
  uint16_t records;
};

struct HexOptions {
  uint32_t applicationLimit; // First address not writable by this updater.
  uint16_t maxLineLength;    // Includes ':' and all record characters, not terminator.
};

// Validate the entire image before calling the writer, then rewind and program it.
// The writer must itself enforce boot-section execution and flash bounds.
bool updateIntelHex(ByteReader &reader, ByteWriter &writer,
                    const HexOptions &options, HexReport *report = 0);

const char *hexErrorName(HexError error);

} // namespace SdAvrBootloader
