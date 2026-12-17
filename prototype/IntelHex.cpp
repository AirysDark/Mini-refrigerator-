#include "IntelHex.h"
#include "BootConfig.h"
#include "FlashWriter.h"

static int8_t hexNibble(char c) {
  if (c >= '0' && c <= '9') return (int8_t)(c - '0');
  if (c >= 'A' && c <= 'F') return (int8_t)(c - 'A' + 10);
  if (c >= 'a' && c <= 'f') return (int8_t)(c - 'a' + 10);
  return -1;
}

static bool readHexByte(const char *line, uint16_t index, uint8_t &value) {
  const int8_t hi = hexNibble(line[index]);
  const int8_t lo = hexNibble(line[index + 1]);
  if (hi < 0 || lo < 0) return false;
  value = (uint8_t)((hi << 4) | lo);
  return true;
}

bool flashIntelHexFile(File &file) {
  char line[HEX_LINE_MAX];
  uint32_t upperAddress = 0;
  bool eofSeen = false;
  bool dataSeen = false;
  flashWriterBegin();

  while (file.available()) {
    uint16_t length = 0;
    while (file.available()) {
      const int c = file.read();
      if (c == '\n') break;
      if (c == '\r') continue;
      if (length >= sizeof(line) - 1) return false;
      line[length++] = (char)c;
    }
    if (length == 0) continue;
    line[length] = '\0';

    if (line[0] != ':' || length < 11 || ((length - 1) & 1U)) return false;

    uint8_t byteCount, addrHi, addrLo, recordType;
    if (!readHexByte(line, 1, byteCount) ||
        !readHexByte(line, 3, addrHi) ||
        !readHexByte(line, 5, addrLo) ||
        !readHexByte(line, 7, recordType)) return false;

    const uint16_t recordAddress = ((uint16_t)addrHi << 8) | addrLo;
    const uint16_t expectedLength = (uint16_t)(11 + (uint16_t)byteCount * 2);
    if (length != expectedLength) return false;

    uint8_t checksum = (uint8_t)(byteCount + addrHi + addrLo + recordType);
    uint8_t data[255];
    for (uint16_t i = 0; i < byteCount; ++i) {
      if (!readHexByte(line, (uint16_t)(9 + i * 2), data[i])) return false;
      checksum = (uint8_t)(checksum + data[i]);
    }
    uint8_t checksumByte;
    if (!readHexByte(line, (uint16_t)(9 + byteCount * 2), checksumByte)) return false;
    checksum = (uint8_t)(checksum + checksumByte);
    if (checksum != 0) return false;

    if (recordType == 0x00) {
      const uint32_t absoluteAddress = upperAddress + recordAddress;
      if ((absoluteAddress + byteCount) > BOOT_SECTION_START ||
          (absoluteAddress + byteCount) > MCU_FLASH_BYTES) return false;
      for (uint16_t i = 0; i < byteCount; ++i) {
        if (!flashWriterWriteByte(absoluteAddress + i, data[i])) return false;
      }
      if (byteCount) dataSeen = true;
    } else if (recordType == 0x01) {
      if (byteCount != 0) return false;
      eofSeen = true;
      break;
    } else if (recordType == 0x02) {
      if (byteCount != 2) return false;
      upperAddress = ((uint32_t)data[0] << 8 | data[1]) << 4;
    } else if (recordType == 0x04) {
      if (byteCount != 2) return false;
      upperAddress = ((uint32_t)data[0] << 8 | data[1]) << 16;
    } else if (recordType == 0x03 || recordType == 0x05) {
      // Start-segment/start-linear-address records are metadata, not flash data.
      if (byteCount != 4) return false;
    } else {
      return false;
    }
  }

  return eofSeen && dataSeen && flashWriterFinish();
}
