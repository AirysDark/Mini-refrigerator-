/*
  SD-card and firmware-update verification sketch for Arduino Uno / ATmega328P.

  Startup checks the SD card reader and /FIRMWARE.HEX, reports details over
  USB serial at 115200 baud, then runs the LED pattern:
    - 20 rapid flashes
    - then slow flashes forever

  Uno SD wiring:
    SD CS   -> D4
    SD MOSI -> D11
    SD MISO -> D12
    SD SCK  -> D13
    SD VCC  -> module's supported supply voltage (check its specifications)
    SD GND  -> GND

  D10 must remain configured as OUTPUT for Uno SPI master mode. The SD check
  finishes before the LED pattern starts because D13 is also the SPI clock.
*/
#include "SdCardDiagnostics.h"
#include "LedFlashPattern.h"

void setup() {
  Serial.begin(115200);
  sdCardDiagnosticsBegin();
  ledFlashPatternBegin();
}

void loop() {
  ledFlashPatternUpdate();
}
