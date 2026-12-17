#include "../../src/IntelHexParser.h"
#include <stdint.h>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace SdAvrBootloader;

class FileReader : public ByteReader {
public:
  explicit FileReader(const char *path) : path_(path) { open(); }
  bool good() const { return file_.is_open(); }
  int readByte() override {
    const int c = file_.get();
    return c == EOF ? -1 : c;
  }
  bool rewind() override {
    file_.clear();
    file_.seekg(0, std::ios::beg);
    return file_.good();
  }
private:
  std::string path_;
  std::ifstream file_;
  void open() { file_.open(path_.c_str(), std::ios::binary); }
};

class MockFlashWriter : public ByteWriter {
public:
  MockFlashWriter() : begun(false), finished(false) {}
  bool begin() override { begun = true; return true; }
  bool writeByte(uint32_t address, uint8_t value) override {
    bytes.push_back(std::make_pair(address, value));
    return true;
  }
  bool finish() override { finished = true; return true; }
  bool begun;
  bool finished;
  std::vector<std::pair<uint32_t, uint8_t> > bytes;
};

int main(int argc, char **argv) {
  if (argc != 2) {
    std::cerr << "Usage: test_sd_image <FIRMWARE.HEX>\n";
    return 2;
  }

  FileReader reader(argv[1]);
  if (!reader.good()) {
    std::cerr << "Cannot open extracted SD-card FIRMWARE.HEX\n";
    return 2;
  }

  MockFlashWriter writer;
  HexReport report = {HexError::None, 0, 0, 0};
  const HexOptions options = {0x7000UL, 521};
  if (!updateIntelHex(reader, writer, options, &report)) {
    std::cerr << "SD image rejected: " << hexErrorName(report.error) << "\n";
    return 1;
  }
  if (!writer.begun || !writer.finished || writer.bytes.size() != 4 ||
      writer.bytes[0].first != 0 || writer.bytes[0].second != 1 ||
      writer.bytes[3].first != 3 || writer.bytes[3].second != 4) {
    std::cerr << "Mock flash verification failed\n";
    return 1;
  }

  std::cout << "SD-card update simulation passed: HEX parsed and 4 bytes "
               "written to mock flash. No physical MCU was programmed.\n";
  return 0;
}
