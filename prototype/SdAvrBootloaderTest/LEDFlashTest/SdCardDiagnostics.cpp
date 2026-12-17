#include "SdCardDiagnostics.h"
#include "Config.h"

#include "Pins.h"
#include <SPI.h>
#include <SD.h>

namespace {
constexpr char FIRMWARE_PATH[] = "/FIRMWARE.BIN";
}

SdCardDiagnosticResult sdCardDiagnosticsBegin() {
  SdCardDiagnosticResult result = {false, false, 0};

  // Keep the ATmega328P in SPI master mode. SPI data/clock pins are fixed by
  // the Uno hardware SPI peripheral; their assignments are documented in Pins.cpp.
  pinMode(Pins::SPI_MASTER_SELECT, OUTPUT);
  digitalWrite(Pins::SPI_MASTER_SELECT, HIGH);
  pinMode(Pins::SD_CHIP_SELECT, OUTPUT);
  digitalWrite(Pins::SD_CHIP_SELECT, HIGH);

  Serial.println();
  Serial.println(F("[SD TEST] Starting SD-card reader diagnostics"));
  Serial.print(F("[SD TEST] CS=D"));
  Serial.print(Pins::SD_CHIP_SELECT);
  Serial.print(F(", MOSI=D"));
  Serial.print(Pins::SPI_MOSI);
  Serial.print(F(", MISO=D"));
  Serial.print(Pins::SPI_MISO);
  Serial.print(F(", SCK=D"));
  Serial.println(Pins::SPI_CLOCK);

  if (!SD.begin(Pins::SD_CHIP_SELECT)) {
    Serial.println(F("[SD TEST] ERROR: SD.begin failed."));
    Serial.println(F("[SD TEST] Check wiring, card format, and module power."));
    return result;
  }

  result.cardReady = true;
  Serial.println(F("[SD TEST] Card initialized successfully."));

  File firmware = SD.open(FIRMWARE_PATH, FILE_READ);
  if (!firmware) {
    Serial.println(F("[SD TEST] ERROR: /FIRMWARE.BIN not found."));
    Serial.println(F("[SD TEST] Put a PUP1-wrapped FIRMWARE.BIN in the SD root."));
    return result;
  }

  result.firmwareBytes = firmware.size();
  uint8_t header[SD_PUP1_HEADER_SIZE];
  if (result.firmwareBytes < SD_PUP1_HEADER_SIZE ||
      firmware.read(header, SD_PUP1_HEADER_SIZE) != SD_PUP1_HEADER_SIZE) {
    Serial.println(F("[SD TEST] ERROR: PUP1 header missing or truncated."));
    firmware.close();
    return result;
  }
  const uint32_t payloadLength =
      (uint32_t)header[4] | ((uint32_t)header[5] << 8) |
      ((uint32_t)header[6] << 16) | ((uint32_t)header[7] << 24);
  const uint32_t expectedFileSize = (uint32_t)SD_PUP1_HEADER_SIZE + payloadLength;
  const bool validMagic = header[0] == 'P' && header[1] == 'U' &&
                          header[2] == 'P' && header[3] == '1';
  const bool validLength = payloadLength > 0 &&
                           payloadLength <= SD_PUP1_MAX_PAYLOAD_SIZE;
  const bool validFileSize = expectedFileSize == result.firmwareBytes;
  if (!validMagic || !validLength || !validFileSize) {
    Serial.println(F("[SD TEST] ERROR: invalid PUP1 magic, payload length, or file size."));
    Serial.print(F("[SD TEST] payload bytes="));
    Serial.print(payloadLength);
    Serial.print(F(", file bytes="));
    Serial.println(result.firmwareBytes);
    firmware.close();
    return result;
  }

  result.firmwareFound = true;
  Serial.print(F("[SD TEST] Valid PUP1 /FIRMWARE.BIN; payload bytes="));
  Serial.println(payloadLength);
  Serial.println(F("[SD TEST] CRC-32 is checked by the bootloader, not this diagnostic."));
  firmware.close();
  Serial.println(F("[SD TEST] Diagnostics complete."));
  Serial.println(F("[SD TEST] LED pattern starts now."));
  return result;
}
