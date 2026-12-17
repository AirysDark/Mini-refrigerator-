#include "LedFlashPattern.h"

#include "Config.h"
#include "Pins.h"

namespace {
bool ledIsOn = false;
bool slowMode = false;
bool errorMode = false;
bool errorPause = false;
uint8_t completedRapidFlashes = 0;
uint8_t completedErrorFlashes = 0;
unsigned long lastTransitionMs = 0;

void setExternalLed(bool on) {
  if (!ledFlashConfig().useExternalLed) {
    // Leave the external pin safely high-impedance when disabled.
    digitalWrite(Pins::EXTERNAL_LED, LOW);
    pinMode(Pins::EXTERNAL_LED, INPUT);
    return;
  }

  // Wire 3.3 V -> series resistor -> LED anode; LED cathode -> D6.
  // LOW sinks current to turn it on. INPUT leaves D6 high-impedance when off,
  // avoiding driving 5 V onto the 3.3 V LED supply.
  digitalWrite(Pins::EXTERNAL_LED, LOW);  // Disable internal pull-up.
  pinMode(Pins::EXTERNAL_LED, on ? OUTPUT : INPUT);
}
}

void ledFlashPatternBegin(bool firmwareValid) {
  setExternalLed(false);
  ledIsOn = false;
  slowMode = false;
  errorMode = !firmwareValid;
  errorPause = false;
  completedRapidFlashes = 0;
  completedErrorFlashes = 0;
  lastTransitionMs = millis();
}

void ledFlashPatternUpdate() {
  const LedFlashConfig& config = ledFlashConfig();
  const unsigned long now = millis();

  // Missing card/file or invalid PUP1 structure: three short flashes, then
  // a long pause, repeated forever. This remains non-blocking.
  if (errorMode) {
    if (errorPause) {
      if (now - lastTransitionMs < 1500UL) return;
      lastTransitionMs = now;
      errorPause = false;
      completedErrorFlashes = 0;
      ledIsOn = true;
      setExternalLed(true);
      return;
    }
    if (now - lastTransitionMs < 200UL) return;
    lastTransitionMs = now;
    ledIsOn = !ledIsOn;
    setExternalLed(ledIsOn);
    if (!ledIsOn) {
      ++completedErrorFlashes;
      if (completedErrorFlashes >= 3) {
        errorPause = true;
        lastTransitionMs = now;
      }
    }
    return;
  }
  const unsigned long halfPeriodMs =
      slowMode ? config.slowHalfPeriodMs : config.rapidHalfPeriodMs;

  // Unsigned subtraction safely handles millis() rollover.
  if (now - lastTransitionMs < halfPeriodMs) {
    return;
  }

  lastTransitionMs = now;
  ledIsOn = !ledIsOn;
  setExternalLed(ledIsOn);

  // Count a complete rapid flash when the LED switches off.
  if (!slowMode && !ledIsOn) {
    ++completedRapidFlashes;
    if (completedRapidFlashes >= config.rapidFlashCount) {
      slowMode = true;
    }
  }
}
