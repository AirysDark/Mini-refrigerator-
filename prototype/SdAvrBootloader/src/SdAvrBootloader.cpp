#include "SdAvrBootloader.h"
#include "BinaryImage.h"
#include <SPI.h>
#include <SD.h>
#include <avr/boot.h>
#include <avr/pgmspace.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>

#if !defined(__AVR_ATmega328P__)
#error "SdAvrBootloader currently supports only ATmega328P."
#endif

// The updater implementation must only be linked into a boot-section image
// with an explicitly verified linker layout. Ordinary library consumers may
// compile this translation unit, but get no updateFromSd() implementation.
#if defined(PUPII_BOOTLOADER_LINKED_IN_BOOT_SECTION)
namespace SdAvrBootloader {
namespace {
static const uint8_t SD_CS_PIN = 4;
static const char FIRMWARE_PATH[] = "/FIRMWARE.BIN";
static const uint32_t FLASH_BYTES = 32768UL;
static const uint32_t APPLICATION_LIMIT = 0x7000UL; // Must match BOOTSZ fuses/linker.
static const uint16_t FLASH_PAGE_BYTES = 128;
static_assert(SPM_PAGESIZE == FLASH_PAGE_BYTES, "Unexpected ATmega328P flash page size.");

class SdReader : public ByteReader {
public:
  explicit SdReader(File &file) : file_(file) {}
  int readByte() override { return file_.available() ? file_.read() : -1; }
  bool rewind() override { return file_.seek(0); }
private:
  File &file_;
};

class AvrFlashWriter : public ByteWriter {
public:
  AvrFlashWriter() : activePage_(0xFFFFFFFFUL), failed_(false) {}
  bool begin() override {
    activePage_ = 0xFFFFFFFFUL;
    failed_ = false;
    fillBuffer(0xFF);
    return true;
  }
  bool writeByte(uint32_t address, uint8_t value) override {
    if (failed_ || address >= APPLICATION_LIMIT || address >= FLASH_BYTES) {
      failed_ = true;
      return false;
    }
    const uint32_t page = address & ~((uint32_t)SPM_PAGESIZE - 1UL);
    if (activePage_ != page) {
      if (!commitPage()) { failed_ = true; return false; }
      activePage_ = page;
      fillBuffer(0xFF);
    }
    pageBuffer_[address - activePage_] = value;
    return true;
  }
  bool finish() override { return !failed_ && commitPage(); }
private:
  uint8_t pageBuffer_[SPM_PAGESIZE];
  uint32_t activePage_;
  bool failed_;
  void fillBuffer(uint8_t value) {
    for (uint16_t i = 0; i < SPM_PAGESIZE; ++i) pageBuffer_[i] = value;
  }
  bool commitPage() {
    if (activePage_ == 0xFFFFFFFFUL) return true;
    if ((activePage_ % SPM_PAGESIZE) != 0 ||
        activePage_ >= APPLICATION_LIMIT ||
        activePage_ + SPM_PAGESIZE > APPLICATION_LIMIT) return false;
    const uint8_t savedSreg = SREG;
    cli();
    eeprom_busy_wait();
    boot_spm_busy_wait();
    boot_page_erase((uint16_t)activePage_);
    boot_spm_busy_wait();
    for (uint16_t offset = 0; offset < SPM_PAGESIZE; offset += 2) {
      const uint16_t word = (uint16_t)pageBuffer_[offset] |
                            ((uint16_t)pageBuffer_[offset + 1] << 8);
      boot_page_fill((uint16_t)(activePage_ + offset), word);
    }
    boot_spm_busy_wait();
    boot_page_write((uint16_t)activePage_);
    boot_spm_busy_wait();
    boot_rww_enable();
    SREG = savedSreg;
    for (uint16_t offset = 0; offset < SPM_PAGESIZE; ++offset) {
      if (pgm_read_byte_near((uint16_t)(activePage_ + offset)) != pageBuffer_[offset]) {
        failed_ = true;
        return false;
      }
    }
    activePage_ = 0xFFFFFFFFUL;
    return true;
  }
};
}

UpdateResult updateFromSd() {
  UpdateResult result = {false, 0, 0, 0};
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);
  if (!SD.begin(SD_CS_PIN)) { result.errorCode = (uint8_t)BinError::ReaderError; return result; }
  File file = SD.open(FIRMWARE_PATH, FILE_READ);
  if (!file) { result.errorCode = (uint8_t)BinError::ReaderError; return result; }

  SdReader reader(file);
  AvrFlashWriter writer;
  BinReport report = {BinError::None, 0, 0, 0};
  result.success = updateBinaryImage(reader, writer, APPLICATION_LIMIT, &report);
  result.errorCode = (uint8_t)report.error;
  result.bytesProgrammed = result.success ? report.imageBytes : 0;
  result.highestAddressExclusive = result.success ? report.imageBytes : 0;
  file.close();
  return result;
}
}
#endif  // PUPII_BOOTLOADER_LINKED_IN_BOOT_SECTION
