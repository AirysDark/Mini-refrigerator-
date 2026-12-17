#include "Config.h"

namespace {
// Edit these defaults to change the LED test pattern.
const LedFlashConfig CONFIG = {
  20,    // rapidFlashCount: number of quick flashes before slow mode
  100,   // rapidHalfPeriodMs: 100 ms on/off = 5 flashes per second
  1000,  // slowHalfPeriodMs: 1000 ms on/off = one flash every 2 seconds
  true,  // useOnboardLed: Arduino Uno onboard LED on D13
  true   // useExternalLed: external 3.3 V LED connected to D6
};
}

const LedFlashConfig& ledFlashConfig() {
  return CONFIG;
}
