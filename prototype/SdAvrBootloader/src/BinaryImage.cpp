#include "BinaryImage.h"

namespace SdAvrBootloader {
namespace {
static const uint8_t HEADER_BYTES = 12;
static const uint8_t MAGIC[4] = {'P', 'U', 'P', '1'};

bool readHeader(ByteReader &reader, uint32_t &length, uint32_t &crc) {
  uint8_t header[HEADER_BYTES];
  for (uint8_t i = 0; i < HEADER_BYTES; ++i) {
    const int value = reader.readByte();
    if (value < 0) return false;
    header[i] = (uint8_t)value;
  }
  for (uint8_t i = 0; i < 4; ++i) if (header[i] != MAGIC[i]) return false;
  length = (uint32_t)header[4] | ((uint32_t)header[5] << 8) |
           ((uint32_t)header[6] << 16) | ((uint32_t)header[7] << 24);
  crc = (uint32_t)header[8] | ((uint32_t)header[9] << 8) |
        ((uint32_t)header[10] << 16) | ((uint32_t)header[11] << 24);
  return true;
}
uint32_t crc32Update(uint32_t crc, uint8_t byte) {
  crc ^= byte;
  for (uint8_t bit = 0; bit < 8; ++bit)
    crc = (crc & 1UL) ? ((crc >> 1) ^ 0xEDB88320UL) : (crc >> 1);
  return crc;
}
void setReport(BinReport *report, BinError error, uint32_t length,
               uint32_t expected, uint32_t actual) {
  if (report) *report = {error, length, expected, actual};
}
}

bool updateBinaryImage(ByteReader &reader, ByteWriter &writer,
                       uint32_t applicationLimit, BinReport *report) {
  uint32_t length = 0, expected = 0;
  if (!readHeader(reader, length, expected)) {
    setReport(report, BinError::InvalidHeader, 0, 0, 0);
    return false;
  }
  if (length == 0 || length > applicationLimit) {
    setReport(report, BinError::InvalidLength, length, expected, 0);
    return false;
  }

  uint32_t crc = 0xFFFFFFFFUL;
  for (uint32_t i = 0; i < length; ++i) {
    const int value = reader.readByte();
    if (value < 0) {
      setReport(report, BinError::ReaderError, length, expected, crc ^ 0xFFFFFFFFUL);
      return false;
    }
    crc = crc32Update(crc, (uint8_t)value);
  }
  crc ^= 0xFFFFFFFFUL;
  if (crc != expected) {
    setReport(report, BinError::ChecksumMismatch, length, expected, crc);
    return false;
  }
  if (reader.readByte() >= 0) {
    setReport(report, BinError::TrailingData, length, expected, crc);
    return false;
  }
  if (!reader.rewind()) {
    setReport(report, BinError::ReaderError, length, expected, crc);
    return false;
  }
  uint32_t secondLength = 0, secondCrc = 0;
  if (!readHeader(reader, secondLength, secondCrc) ||
      secondLength != length || secondCrc != expected) {
    setReport(report, BinError::ReaderError, length, expected, crc);
    return false;
  }
  if (!writer.begin()) {
    setReport(report, BinError::WriterError, length, expected, crc);
    return false;
  }
  for (uint32_t address = 0; address < length; ++address) {
    const int value = reader.readByte();
    if (value < 0 || !writer.writeByte(address, (uint8_t)value)) {
      setReport(report, BinError::WriterError, length, expected, crc);
      return false;
    }
  }
  if (reader.readByte() >= 0 || !writer.finish()) {
    setReport(report, BinError::WriterError, length, expected, crc);
    return false;
  }
  setReport(report, BinError::None, length, expected, crc);
  return true;
}

const char *binErrorName(BinError error) {
  switch (error) {
    case BinError::None: return "none";
    case BinError::InvalidHeader: return "invalid PUP1 header";
    case BinError::InvalidLength: return "invalid image length";
    case BinError::ChecksumMismatch: return "CRC-32 mismatch";
    case BinError::TrailingData: return "trailing data";
    case BinError::ReaderError: return "reader error or truncated image";
    case BinError::WriterError: return "flash writer error";
  }
  return "unknown";
}
}
