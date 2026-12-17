/*
  SD bootloader verification sketch for Arduino Uno / ATmega328P.

  LED pattern:
    - 20 rapid flashes
    - then slow flashes forever

  The bootloader must load this application from /FIRMWARE.HEX on the SD card.
  This sketch does not update itself.
*/
#include "LedFlashPattern.h"

void setup() {
  ledFlashPatternBegin();
}

void loop() {
  ledFlashPatternUpdate();
}
