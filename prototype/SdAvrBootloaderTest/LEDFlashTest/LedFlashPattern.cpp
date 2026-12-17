#include "LedFlashPattern.h"

namespace {
constexpr uint8_t LED_PIN = LED_BUILTIN;
constexpr uint8_t RAPID_FLASH_COUNT = 20;
constexpr unsigned long RAPID_HALF_PERIOD_MS = 100;
constexpr unsigned long SLOW_HALF_PERIOD_MS = 1000;

bool ledIsOn = false;
bool slowMode = false;
uint8_t completedRapidFlashes = 0;
unsigned long lastTransitionMs = 0;
}

void ledFlashPatternBegin() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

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
  digitalWrite(LED_PIN, ledIsOn ? HIGH : LOW);

  // Count a complete rapid flash when the LED switches off.
  if (!slowMode && !ledIsOn) {
    ++completedRapidFlashes;
    if (completedRapidFlashes >= RAPID_FLASH_COUNT) {
      slowMode = true;
    }
  }
}
