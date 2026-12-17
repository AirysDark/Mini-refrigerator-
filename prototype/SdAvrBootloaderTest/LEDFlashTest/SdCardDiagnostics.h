#ifndef SD_CARD_DIAGNOSTICS_H
#define SD_CARD_DIAGNOSTICS_H

#include <Arduino.h>

struct SdCardDiagnosticResult {
  bool cardReady;
  bool firmwareFound;
  uint32_t firmwareBytes;
};

// Checks the SD reader and the PUP1 /FIRMWARE.BIN container structure, then prints details to USB serial.
// Run before the external LED pattern; D13 is the Uno's SPI clock during SD access.
SdCardDiagnosticResult sdCardDiagnosticsBegin();

#endif
