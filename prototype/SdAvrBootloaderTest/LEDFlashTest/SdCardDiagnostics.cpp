#include "SdCardDiagnostics.h"

#include <SPI.h>
#include <SD.h>

namespace {
constexpr uint8_t SD_CS_PIN = 4;
constexpr uint8_t SPI_MASTER_PIN = 10;
constexpr char FIRMWARE_PATH[] = "/FIRMWARE.HEX";
}

SdCardDiagnosticResult sdCardDiagnosticsBegin() {
  SdCardDiagnosticResult result = {false, false, 0};

  // Keep the ATmega328P in SPI master mode. Hardware SPI pins on Uno:
  // MOSI=D11, MISO=D12, SCK=D13; SD chip select is D4.
  pinMode(SPI_MASTER_PIN, OUTPUT);
  digitalWrite(SPI_MASTER_PIN, HIGH);
  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);

  Serial.println();
  Serial.println(F("[SD TEST] Starting SD-card reader diagnostics"));
  Serial.println(F("[SD TEST] CS=D4, MOSI=D11, MISO=D12, SCK=D13"));

  if (!SD.begin(SD_CS_PIN)) {
    Serial.println(F("[SD TEST] ERROR: SD.begin failed."));
    Serial.println(F("[SD TEST] Check wiring, card format, and module power."));
    return result;
  }

  result.cardReady = true;
  Serial.println(F("[SD TEST] Card initialized successfully."));

  File firmware = SD.open(FIRMWARE_PATH, FILE_READ);
  if (!firmware) {
    Serial.println(F("[SD TEST] ERROR: /FIRMWARE.HEX not found."));
    Serial.println(F("[SD TEST] Put the application HEX in the SD root folder."));
    return result;
  }

  result.firmwareFound = true;
  result.firmwareBytes = firmware.size();
  Serial.print(F("[SD TEST] /FIRMWARE.HEX found; bytes="));
  Serial.println(result.firmwareBytes);

  if (result.firmwareBytes == 0) {
    Serial.println(F("[SD TEST] WARNING: firmware file is empty."));
  }

  firmware.close();
  Serial.println(F("[SD TEST] Diagnostics complete."));
  Serial.println(F("[SD TEST] LED pattern starts now."));
  return result;
}
