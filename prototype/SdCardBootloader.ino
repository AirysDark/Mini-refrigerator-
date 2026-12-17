#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "BootConfig.h"
#include "SdFirmware.h"

static void blinkError(uint8_t count) {
  for (uint8_t i = 0; i < count; ++i) {
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(180);
    digitalWrite(STATUS_LED_PIN, LOW);
    delay(180);
  }
}

void setup() {
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);

  // D10 is the ATmega328P hardware SPI SS pin. It must be an output for
  // master mode, even though the SD card chip-select is on D4.
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);
  pinMode(UPDATE_BUTTON_PIN, INPUT_PULLUP);

  // Only attempt an update when the button is held during reset.
  if (digitalRead(UPDATE_BUTTON_PIN) != LOW) {
    // A real bootloader build must jump to address 0x0000 here.
    // This source prototype deliberately does not pretend that an ordinary
    // sketch can safely chain-load or rewrite itself.
    return;
  }

  delay(30);  // debounce the button before touching the card
  if (digitalRead(UPDATE_BUTTON_PIN) != LOW) return;

  if (!updateFirmwareFromSd()) {
    blinkError(3);
    return;
  }

  // In the final boot-section build, reset into the application after a
  // successful update. This prototype leaves reset handling unimplemented.
  blinkError(1);
}

void loop() {
  // A real bootloader must stay resident on failure and provide a reliable
  // application-jump path on normal startup. See prototype/README.md.
  delay(100);
}
