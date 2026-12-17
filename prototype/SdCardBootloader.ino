#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "BootConfig.h"
#include "SdFirmware.h"

// Fail closed: this directory is not an ordinary Arduino sketch.
// Define this only in a dedicated build that has verified the complete
// updater is linked into the ATmega328P boot section at the correct address.
#ifndef PUPII_BOOTLOADER_LINKED_IN_BOOT_SECTION
#error "Prototype only: do not upload as an ordinary sketch. Configure and verify boot-section linking first."
#endif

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

  if (digitalRead(UPDATE_BUTTON_PIN) != LOW) {
    // Application hand-off must be implemented in the dedicated bootloader.
    return;
  }

  delay(30);
  if (digitalRead(UPDATE_BUTTON_PIN) != LOW) return;

  if (!updateFirmwareFromSd()) {
    blinkError(3);
    return;
  }

  // A verified bootloader build must reset or jump to the application here.
  blinkError(1);
}

void loop() {
  // Bootloader failure handling and application hand-off remain unfinished.
  delay(100);
}
