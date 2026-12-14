#include "Outputs.h"

Outputs::Outputs(uint8_t cpuFanPwmPin, uint8_t turboFanControlPin)
    : cpuFanPwmPin_(cpuFanPwmPin),
      turboFanControlPin_(turboFanControlPin) {}

void Outputs::begin() {
  pinMode(cpuFanPwmPin_, OUTPUT);
  pinMode(turboFanControlPin_, OUTPUT);

  // Safe startup state: CPU fan output off; turbo driver off.
  analogWrite(cpuFanPwmPin_, 0);
  digitalWrite(turboFanControlPin_, LOW);
}

void Outputs::setCpuFanSpeed(uint8_t pwm) {
  // This is a logic-level control output only. An external, correctly rated
  // MOSFET/gate-driver circuit must carry the 12 V fan current.
  analogWrite(cpuFanPwmPin_, pwm);
}

void Outputs::setTurboFan(bool on) {
  // D10 drives the base of an NPN transistor. HIGH pulls the P-channel
  // MOSFET gate low to turn the 5 V turbo supply on (verify device pinout).
  digitalWrite(turboFanControlPin_, on ? HIGH : LOW);
}
