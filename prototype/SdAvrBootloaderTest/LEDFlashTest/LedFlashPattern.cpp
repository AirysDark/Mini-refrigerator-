#include "LedFlashPattern.h"

#include "Config.h"
#include "Pins.h"

namespace {
bool ledIsOn = false;
bool slowMode = false;
uint8_t completedRapidFlashes = 0;
unsigned long lastTransitionMs = 0;

void setExternalLed(bool on) {
  if (!ledFlashConfig().useExternalLed) {
    return;
  }

  // Wire 3.3 V -> series resistor -> LED anode; LED cathode -> D6.
  // LOW sinks current to turn it on. INPUT leaves D6 high-impedance when off,
  // avoiding driving 5 V onto the 3.3 V LED supply.
  digitalWrite(Pins::EXTERNAL_LED, LOW);  // Disable internal pull-up.
  pinMode(Pins::EXTERNAL_LED, on ? OUTPUT : INPUT);
}

void setLeds(bool on) {
  if (ledFlashConfig().useOnboardLed) {
    digitalWrite(Pins::ONBOARD_LED, on ? HIGH : LOW);
  }
  setExternalLed(on);
}
}

void ledFlashPatternBegin() {
  if (ledFlashConfig().useOnboardLed) {
    pinMode(Pins::ONBOARD_LED, OUTPUT);
    digitalWrite(Pins::ONBOARD_LED, LOW);
  }
  setExternalLed(false);

  ledIsOn = false;
  slowMode = false;
  completedRapidFlashes = 0;
  lastTransitionMs = millis();
}

void ledFlashPatternUpdate() {
  const LedFlashConfig& config = ledFlashConfig();
  const unsigned long now = millis();
  const unsigned long halfPeriodMs =
      slowMode ? config.slowHalfPeriodMs : config.rapidHalfPeriodMs;

  // Unsigned subtraction safely handles millis() rollover.
  if (now - lastTransitionMs < halfPeriodMs) {
    return;
  }

  lastTransitionMs = now;
  ledIsOn = !ledIsOn;
  setLeds(ledIsOn);

  // Count a complete rapid flash when the LED switches off.
  if (!slowMode && !ledIsOn) {
    ++completedRapidFlashes;
    if (completedRapidFlashes >= config.rapidFlashCount) {
      slowMode = true;
    }
  }
}
