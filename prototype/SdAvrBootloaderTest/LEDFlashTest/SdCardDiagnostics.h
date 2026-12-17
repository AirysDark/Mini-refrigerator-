#ifndef SD_CARD_DIAGNOSTICS_H
#define SD_CARD_DIAGNOSTICS_H

#include <Arduino.h>

struct SdCardDiagnosticResult {
  bool cardReady;
  bool firmwareFound;
  uint32_t firmwareBytes;
};

// Checks the SD reader and /FIRMWARE.HEX, then prints details to USB serial.
// Must run before the D13 LED pattern because D13 is also SPI SCK on Uno.
SdCardDiagnosticResult sdCardDiagnosticsBegin();

#endif
