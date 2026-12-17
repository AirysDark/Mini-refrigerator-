/*
  SD-card and firmware-update verification sketch for Arduino Uno / ATmega328P.

  Startup checks the SD card reader and /FIRMWARE.BIN PUP1 container, reports details over
  USB serial at 115200 baud, then flashes only the external LED:
    - valid PUP1 structure: rapid flashes then slow flashes forever
    - missing/invalid firmware: repeating three-flash error pattern

  Uno SD wiring:
    SD CS   -> D4
    SD MOSI -> D11
    SD MISO -> D12
    SD SCK  -> D13
    SD VCC  -> module's supported supply voltage (check its specifications)
    SD GND  -> GND

  External LED:
    3.3 V -> series resistor -> LED anode (+)
    LED cathode (-) -> D6

  D10 must remain configured as OUTPUT for Uno SPI master mode. The SD check
  finishes before the external LED pattern starts because D13 is also SPI SCK.
*/
#include "SdCardDiagnostics.h"
#include "LedFlashPattern.h"

void setup() {
  Serial.begin(115200);
  const SdCardDiagnosticResult diagnostic = sdCardDiagnosticsBegin();
  ledFlashPatternBegin(diagnostic.firmwareFound);
}

void loop() {
  ledFlashPatternUpdate();
}
