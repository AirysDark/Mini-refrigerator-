#include "IntelHexParser.h"

namespace SdAvrBootloader {
namespace {

struct PassState {
  uint32_t upperAddress;
  uint32_t lastDataEnd;
  uint32_t dataBytes;
  uint32_t highestAddressExclusive;
  uint16_t records;
  bool dataSeen;
  bool eofSeen;
  HexError error;
  PassState() : upperAddress(0), lastDataEnd(0), dataBytes(0),
    highestAddressExclusive(0), records(0), dataSeen(false),
    eofSeen(false), error(HexError::None) {}
};

int8_t nibble(int c) {
  if (c >= '0' && c <= '9') return (int8_t)(c - '0');
  if (c >= 'A' && c <= 'F') return (int8_t)(c - 'A' + 10);
  if (c >= 'a' && c <= 'f') return (int8_t)(c - 'a' + 10);
  return -1;
}

bool parseByte(const char *line, uint16_t pos, uint8_t &out) {
  const int8_t hi = nibble((uint8_t)line[pos]);
  const int8_t lo = nibble((uint8_t)line[pos + 1]);
  if (hi < 0 || lo < 0) return false;
  out = (uint8_t)((hi << 4) | lo);
  return true;
}

bool nextLine(ByteReader &reader, char *line, uint16_t capacity,
              uint16_t &length, bool &atEnd, HexError &error) {
  length = 0;
  atEnd = false;
  bool sawAny = false;
  while (true) {
    const int c = reader.readByte();
    if (c < 0) {
      atEnd = true;
      if (!sawAny) return false;
      break;
    }
    sawAny = true;
    if (c == '\n') break;
    if (c == '\r') continue;
    if (length + 1 >= capacity) {
      error = HexError::LineTooLong;
      return false;
    }
    line[length++] = (char)c;
  }
  line[length] = '\0';
  return true;
}

bool parsePass(ByteReader &reader, const HexOptions &options,
               ByteWriter *writer, PassState &state) {
  // Largest Intel HEX record: ':' + 2 count + 4 address + 2 type +
  // 510 data hex chars + 2 checksum = 521 characters.
  char line[522];
  while (!state.eofSeen) {
    uint16_t length = 0;
    bool atEnd = false;
    if (!nextLine(reader, line, sizeof(line), length, atEnd, state.error)) {
      if (state.error != HexError::None) return false;
      break;
    }
    if (length == 0) continue; // Blank lines are tolerated before EOF.
    if (state.eofSeen) {
      state.error = HexError::TrailingData;
      return false;
    }
    if (length < 11 || line[0] != ':' || ((length - 1U) & 1U)) {
      state.error = HexError::InvalidRecord;
      return false;
    }

    uint8_t count, ah, al, type;
    if (!parseByte(line, 1, count) || !parseByte(line, 3, ah) ||
        !parseByte(line, 5, al) || !parseByte(line, 7, type)) {
      state.error = HexError::InvalidHexDigit;
      return false;
    }
    const uint16_t expected = (uint16_t)(11U + (uint16_t)count * 2U);
    if (length != expected) {
      state.error = HexError::LengthMismatch;
      return false;
    }

    uint8_t bytes[255];
    uint8_t sum = (uint8_t)(count + ah + al + type);
    for (uint16_t i = 0; i < count; ++i) {
      if (!parseByte(line, (uint16_t)(9U + i * 2U), bytes[i])) {
        state.error = HexError::InvalidHexDigit;
        return false;
      }
      sum = (uint8_t)(sum + bytes[i]);
    }
    uint8_t checksum;
    if (!parseByte(line, (uint16_t)(9U + (uint16_t)count * 2U), checksum)) {
      state.error = HexError::InvalidHexDigit;
      return false;
    }
    if ((uint8_t)(sum + checksum) != 0) {
      state.error = HexError::ChecksumMismatch;
      return false;
    }
    ++state.records;

    const uint16_t address = ((uint16_t)ah << 8) | al;
    if (type == 0x00) {
      const uint32_t absolute = state.upperAddress + address;
      const uint32_t end = absolute + count;
      if (end < absolute || absolute >= options.applicationLimit ||
          end > options.applicationLimit) {
        state.error = HexError::AddressOutOfRange;
        return false;
      }
      if (count && state.dataSeen && absolute < state.lastDataEnd) {
        state.error = HexError::OutOfOrderData;
        return false;
      }
      if (count) {
        state.dataSeen = true;
        state.lastDataEnd = end;
        state.dataBytes += count;
        if (end > state.highestAddressExclusive) state.highestAddressExclusive = end;
      }
      if (writer) {
        for (uint16_t i = 0; i < count; ++i) {
          if (!writer->writeByte(absolute + i, bytes[i])) {
            state.error = HexError::WriterError;
            return false;
          }
        }
      }
    } else if (type == 0x01) {
      if (count != 0 || address != 0) {
        state.error = HexError::InvalidRecordLength;
        return false;
      }
      state.eofSeen = true;
      // After EOF, only whitespace is accepted.
      while (true) {
        const int c = reader.readByte();
        if (c < 0) break;
        if (c != '\r' && c != '\n' && c != ' ' && c != '\t') {
          state.error = HexError::TrailingData;
          return false;
        }
      }
      break;
    } else if (type == 0x02) {
      if (count != 2 || address != 0) {
        state.error = HexError::InvalidRecordLength;
        return false;
      }
      state.upperAddress = (((uint32_t)bytes[0] << 8) | bytes[1]) << 4;
    } else if (type == 0x04) {
      if (count != 2 || address != 0) {
        state.error = HexError::InvalidRecordLength;
        return false;
      }
      state.upperAddress = (((uint32_t)bytes[0] << 8) | bytes[1]) << 16;
    } else if (type == 0x03 || type == 0x05) {
      if (count != 4 || address != 0) {
        state.error = HexError::InvalidRecordLength;
        return false;
      }
    } else {
      state.error = HexError::UnsupportedRecord;
      return false;
    }
    if (atEnd) break;
  }

  if (!state.eofSeen) {
    state.error = HexError::MissingEof;
    return false;
  }
  if (!state.dataSeen) {
    state.error = HexError::MissingData;
    return false;
  }
  return true;
}

} // namespace

bool updateIntelHex(ByteReader &reader, ByteWriter &writer,
                    const HexOptions &options, HexReport *report) {
  PassState validation;
  if (options.applicationLimit == 0 || options.maxLineLength < 11) {
    validation.error = HexError::InvalidRecord;
    if (report) *report = {validation.error, 0, 0, 0};
    return false;
  }
  if (!parsePass(reader, options, 0, validation)) {
    if (report) *report = {validation.error, validation.dataBytes,
                           validation.highestAddressExclusive, validation.records};
    return false;
  }
  if (!reader.rewind()) {
    if (report) *report = {HexError::ReaderError, validation.dataBytes,
                           validation.highestAddressExclusive, validation.records};
    return false;
  }

  if (!writer.begin()) {
    if (report) *report = {HexError::WriterError, validation.dataBytes,
                           validation.highestAddressExclusive, validation.records};
    return false;
  }
  PassState programming;
  if (!parsePass(reader, options, &writer, programming)) {
    if (report) *report = {programming.error, programming.dataBytes,
                           programming.highestAddressExclusive, programming.records};
    return false;
  }
  if (!writer.finish()) {
    if (report) *report = {HexError::WriterError, programming.dataBytes,
                           programming.highestAddressExclusive, programming.records};
    return false;
  }
  if (report) *report = {HexError::None, programming.dataBytes,
                         programming.highestAddressExclusive, programming.records};
  return true;
}

const char *hexErrorName(HexError error) {
  switch (error) {
    case HexError::None: return "none";
    case HexError::LineTooLong: return "line too long";
    case HexError::InvalidRecord: return "invalid record";
    case HexError::InvalidHexDigit: return "invalid hex digit";
    case HexError::LengthMismatch: return "record length mismatch";
    case HexError::ChecksumMismatch: return "checksum mismatch";
    case HexError::UnsupportedRecord: return "unsupported record type";
    case HexError::InvalidRecordLength: return "invalid record length";
    case HexError::AddressOutOfRange: return "address out of range";
    case HexError::OutOfOrderData: return "out-of-order data";
    case HexError::MissingEof: return "missing EOF record";
    case HexError::MissingData: return "no data records";
    case HexError::TrailingData: return "data after EOF";
    case HexError::ReaderError: return "reader error";
    case HexError::WriterError: return "writer error";
  }
  return "unknown";
}

} // namespace SdAvrBootloader
