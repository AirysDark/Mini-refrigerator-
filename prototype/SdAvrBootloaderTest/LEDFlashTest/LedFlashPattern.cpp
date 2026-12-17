#include "LedFlashPattern.h"

namespace {
constexpr uint8_t ONBOARD_LED_PIN = LED_BUILTIN;
constexpr uint8_t EXTERNAL_LED_PIN = 6;  // External 3.3 V LED, active-low sink.
constexpr uint8_t RAPID_FLASH_COUNT = 20;
constexpr unsigned long RAPID_HALF_PERIOD_MS = 100;
constexpr unsigned long SLOW_HALF_PERIOD_MS = 1000;

bool ledIsOn = false;
bool slowMode = false;
uint8_t completedRapidFlashes = 0;
unsigned long lastTransitionMs = 0;

void setExternalLed(bool on) {
  // Wire 3.3 V -> series resistor -> LED anode; LED cathode -> D6.
  // LOW sinks current to turn it on. INPUT leaves D6 high-impedance when off,
  // avoiding driving 5 V onto the 3.3 V LED supply.
  digitalWrite(EXTERNAL_LED_PIN, LOW);  // Ensure internal pull-up is disabled.
  pinMode(EXTERNAL_LED_PIN, on ? OUTPUT : INPUT);
}
}

void ledFlashPatternBegin() {
  pinMode(ONBOARD_LED_PIN, OUTPUT);
  digitalWrite(ONBOARD_LED_PIN, LOW);
  setExternalLed(false);

  ledIsOn = false;
  slowMode = false;
  completedRapidFlashes = 0;
  lastTransitionMs = millis();
}

void ledFlashPatternUpdate() {
  const unsigned long now = millis();
  const unsigned long halfPeriodMs =
      slowMode ? SLOW_HALF_PERIOD_MS : RAPID_HALF_PERIOD_MS;

  // Unsigned subtraction safely handles millis() rollover.
  if (now - lastTransitionMs < halfPeriodMs) {
    return;
  }

  lastTransitionMs = now;
  ledIsOn = !ledIsOn;

  digitalWrite(ONBOARD_LED_PIN, ledIsOn ? HIGH : LOW);
  setExternalLed(ledIsOn);

  // Count a complete rapid flash when the LED switches off.
  if (!slowMode && !ledIsOn) {
    ++completedRapidFlashes;
    if (completedRapidFlashes >= RAPID_FLASH_COUNT) {
      slowMode = true;
    }
  }
}
