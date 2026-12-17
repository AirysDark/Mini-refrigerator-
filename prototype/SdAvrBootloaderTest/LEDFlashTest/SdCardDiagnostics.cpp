#include "SdCardDiagnostics.h"

#include "Pins.h"
#include <SPI.h>
#include <SD.h>

namespace {
constexpr char FIRMWARE_PATH[] = "/FIRMWARE.HEX";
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
