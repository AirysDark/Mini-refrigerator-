#include <SdAvrBootloader.h>

// SAFETY: this example is not a normal Uno sketch. It must be built with a
// custom linker script placing all code needed during self-programming in the
// boot section, and with matching BOOTSZ/BOOTRST fuses. The macro alone does
// not configure the linker. Do not upload this example with the standard Uno
// bootloader or the normal Arduino IDE upload button.

#ifndef PUPII_BOOTLOADER_LINKED_IN_BOOT_SECTION
#error "Boot-section linker configuration is required before building this example."
#endif

static const uint8_t UPDATE_BUTTON_PIN = 3;
static const uint8_t STATUS_LED_PIN = LED_BUILTIN;

void setup() {
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);
  pinMode(UPDATE_BUTTON_PIN, INPUT_PULLUP);

  if (digitalRead(UPDATE_BUTTON_PIN) != LOW) {
    // Application hand-off is intentionally not guessed here. A production
    // bootloader needs a verified reset/jump path and watchdog policy.
    while (true) delay(1000);
  }

  delay(30);
  if (digitalRead(UPDATE_BUTTON_PIN) != LOW) while (true) delay(1000);

  const SdAvrBootloader::UpdateResult result = SdAvrBootloader::updateFromSd();
  digitalWrite(STATUS_LED_PIN, result.success ? HIGH : LOW);
  while (true) delay(1000);
}

void loop() {}
