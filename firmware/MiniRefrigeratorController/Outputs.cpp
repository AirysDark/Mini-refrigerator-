#include "Outputs.h"

Outputs::Outputs(uint8_t turboFanPin) : turboFanPin_(turboFanPin) {}

void Outputs::begin() {
  pinMode(turboFanPin_, OUTPUT);
  analogWrite(turboFanPin_, 0);
}

void Outputs::setTurboFanSpeed(uint8_t pwm) {
  analogWrite(turboFanPin_, pwm);
}
