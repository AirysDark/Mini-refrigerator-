#include "Outputs.h"

Outputs::Outputs(uint8_t fanPin) : fanPin_(fanPin) {}

void Outputs::begin() {
  pinMode(fanPin_, OUTPUT);
  analogWrite(fanPin_, 0);
}

void Outputs::setFanSpeed(uint8_t pwm) {
  analogWrite(fanPin_, pwm);
}
