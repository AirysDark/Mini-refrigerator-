#include "Outputs.h"

Outputs::Outputs(uint8_t bottomFanPin, uint8_t turboFanPin)
    : bottomFanPin_(bottomFanPin), turboFanPin_(turboFanPin) {}

void Outputs::begin() {
  pinMode(bottomFanPin_, OUTPUT);
  pinMode(turboFanPin_, OUTPUT);
  analogWrite(bottomFanPin_, 0);
  analogWrite(turboFanPin_, 0);
}

void Outputs::setBottomFanSpeed(uint8_t pwm) {
  analogWrite(bottomFanPin_, pwm);
}

void Outputs::setTurboFanSpeed(uint8_t pwm) {
  analogWrite(turboFanPin_, pwm);
}
