/*
  SD bootloader verification sketch for Arduino Uno / ATmega328P.

  The onboard LED (D13) flashes rapidly for 20 complete cycles, then
  flashes slowly forever. A successful change in blink pattern after an
  SD-card update is an easy visual confirmation that the new application
  started.

  This sketch does not update itself. The bootloader must load this HEX
  image from /FIRMWARE.HEX on the SD card.
*/
#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif

const uint8_t TEST_LED_PIN = LED_BUILTIN;
const uint8_t RAPID_CYCLES = 20;
const uint16_t RAPID_HALF_PERIOD_MS = 100;
const uint16_t SLOW_HALF_PERIOD_MS = 1000;

void setup() {
  pinMode(TEST_LED_PIN, OUTPUT);
}

void loop() {
  static uint8_t rapidCycles = 0;
  static bool slowMode = false;

  if (!slowMode) {
    digitalWrite(TEST_LED_PIN, HIGH);
    delay(RAPID_HALF_PERIOD_MS);
    digitalWrite(TEST_LED_PIN, LOW);
    delay(RAPID_HALF_PERIOD_MS);

    ++rapidCycles;
    if (rapidCycles >= RAPID_CYCLES) {
      slowMode = true;
    }
  } else {
    digitalWrite(TEST_LED_PIN, HIGH);
    delay(SLOW_HALF_PERIOD_MS);
    digitalWrite(TEST_LED_PIN, LOW);
    delay(SLOW_HALF_PERIOD_MS);
  }
}
