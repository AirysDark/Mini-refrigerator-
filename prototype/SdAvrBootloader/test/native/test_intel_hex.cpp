#include "../../src/IntelHexParser.h"
#include <assert.h>
#include <stdint.h>
#include <iostream>
#include <string>
#include <vector>
#include <utility>

using namespace SdAvrBootloader;

class StringReader : public ByteReader {
public:
  explicit StringReader(const std::string &s) : source(s), pos(0) {}
  int readByte() override { return pos < source.size() ? (uint8_t)source[pos++] : -1; }
  bool rewind() override { pos = 0; return true; }
  std::string source;
  size_t pos;
};

class CaptureWriter : public ByteWriter {
public:
  CaptureWriter() : begun(false), finished(false), writes(0), failAt(0xFFFFFFFFUL) {}
  bool begin() override { begun = true; return true; }
  bool writeByte(uint32_t address, uint8_t value) override {
    if (writes == failAt) return false;
    memory.push_back(std::make_pair(address, value));
    ++writes;
    return true;
  }
  bool finish() override { finished = true; return true; }
  bool begun, finished;
  uint32_t writes, failAt;
  std::vector<std::pair<uint32_t, uint8_t> > memory;
};

static const char *VALID =
  ":0400000001020304F2\n"
  ":00000001FF\n";

static bool run(const std::string &text, uint32_t limit, HexReport &report,
                CaptureWriter &writer, uint16_t maxLine = 521) {
  StringReader reader(text);
  HexOptions options = {limit, maxLine};
  return updateIntelHex(reader, writer, options, &report);
}

int main() {
  HexReport report;
  CaptureWriter writer;

  assert(run(VALID, 0x7000, report, writer));
  assert(writer.begun && writer.finished);
  assert(writer.memory.size() == 4);
  assert(writer.memory[0].first == 0 && writer.memory[0].second == 1);
  assert(report.dataBytes == 4 && report.highestAddressExclusive == 4);

  CaptureWriter badChecksum;
  assert(!run(":01000000AA00\n:00000001FF\n", 0x7000, report, badChecksum));
  assert(!badChecksum.begun && badChecksum.memory.empty());
  assert(report.error == HexError::ChecksumMismatch);

  CaptureWriter noEof;
  assert(!run(":01000000AA55\n", 0x7000, report, noEof));
  assert(!noEof.begun);
  assert(report.error == HexError::MissingEof);

  CaptureWriter trailing;
  assert(!run(std::string(VALID) + ":01000000AA55\n", 0x7000, report, trailing));
  assert(!trailing.begun);
  assert(report.error == HexError::TrailingData);

  CaptureWriter outOfRange;
  assert(!run(":01007000AAE5\n:00000001FF\n", 0x7000, report, outOfRange));
  assert(!outOfRange.begun);
  assert(report.error == HexError::AddressOutOfRange);

  CaptureWriter outOfOrder;
  const std::string reversed =
    ":01000100AA54\n"
    ":01000000BB44\n"
    ":00000001FF\n";
  assert(!run(reversed, 0x7000, report, outOfOrder));
  assert(!outOfOrder.begun);
  assert(report.error == HexError::OutOfOrderData);

  CaptureWriter longLine;
  assert(!run(VALID, 0x7000, report, longLine, 11));
  assert(!longLine.begun);
  assert(report.error == HexError::LineTooLong);

  CaptureWriter writeFailure;
  writeFailure.failAt = 1;
  assert(!run(VALID, 0x7000, report, writeFailure));
  assert(report.error == HexError::WriterError);

  std::cout << "Intel HEX native tests passed\n";
  return 0;
}
