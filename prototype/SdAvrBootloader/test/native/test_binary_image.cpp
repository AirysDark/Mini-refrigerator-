#include "../../src/BinaryImage.h"
#include <assert.h>
#include <stdint.h>
#include <iostream>
#include <string>
#include <vector>
using namespace SdAvrBootloader;

class Reader : public ByteReader {
public:
  explicit Reader(const std::string &s) : data(s), pos(0) {}
  int readByte() override { return pos < data.size() ? (uint8_t)data[pos++] : -1; }
  bool rewind() override { pos = 0; return true; }
  std::string data; size_t pos;
};
class Writer : public ByteWriter {
public:
  Writer() : begun(false), finished(false) {}
  bool begin() override { begun = true; return true; }
  bool writeByte(uint32_t a, uint8_t b) override { bytes.push_back(a); values.push_back(b); return true; }
  bool finish() override { finished = true; return true; }
  bool begun, finished; std::vector<uint32_t> bytes; std::vector<uint8_t> values;
};
static uint32_t crc(const std::string &s) {
  uint32_t c = 0xFFFFFFFFUL;
  for (size_t i = 0; i < s.size(); ++i) {
    c ^= (uint8_t)s[i];
    for (int b = 0; b < 8; ++b) c = (c & 1) ? (c >> 1) ^ 0xEDB88320UL : c >> 1;
  }
  return c ^ 0xFFFFFFFFUL;
}
static std::string image(const std::string &payload) {
  uint32_t c = crc(payload), n = (uint32_t)payload.size();
  std::string s("PUP1", 4);
  for (int i=0;i<4;++i) s += (char)(n >> (8*i));
  for (int i=0;i<4;++i) s += (char)(c >> (8*i));
  return s + payload;
}
int main() {
  const std::string payload("\x01\x02\x03\x04", 4);
  BinReport report = {BinError::None, 0, 0, 0};
  Writer good; Reader r(image(payload));
  assert(updateBinaryImage(r, good, 0x7000, &report));
  assert(good.begun && good.finished && good.values.size() == 4);
  assert(good.bytes[0] == 0 && good.bytes[3] == 3 && report.imageBytes == 4);

  Writer corrupt; std::string bad = image(payload); bad[13] ^= 1; Reader r2(bad);
  assert(!updateBinaryImage(r2, corrupt, 0x7000, &report));
  assert(!corrupt.begun && report.error == BinError::ChecksumMismatch);

  Writer shortImage; Reader r3(image(payload).substr(0, 14));
  assert(!updateBinaryImage(r3, shortImage, 0x7000, &report));
  assert(!shortImage.begun);

  Writer tooLarge; Reader r4(image(payload));
  assert(!updateBinaryImage(r4, tooLarge, 3, &report));
  assert(!tooLarge.begun && report.error == BinError::InvalidLength);

  Writer trailing; Reader r5(image(payload) + "x");
  assert(!updateBinaryImage(r5, trailing, 0x7000, &report));
  assert(!trailing.begun && report.error == BinError::TrailingData);

  Writer wrongMagic; std::string m = image(payload); m[0] = 'X'; Reader r6(m);
  assert(!updateBinaryImage(r6, wrongMagic, 0x7000, &report));
  assert(!wrongMagic.begun && report.error == BinError::InvalidHeader);
  std::cout << "Binary image native tests passed\n";
  return 0;
}
