#include "Outputs.h"

Outputs::Outputs(uint8_t peltierPin, uint8_t fanPin)
    : peltierPin_(peltierPin), fanPin_(fanPin) {}

void Outputs::begin() {
  pinMode(peltierPin_, OUTPUT);
  pinMode(fanPin_, OUTPUT);
  digitalWrite(peltierPin_, LOW);
  digitalWrite(fanPin_, LOW);
}

void Outputs::setPeltier(bool enabled) {
  digitalWrite(peltierPin_, enabled ? HIGH : LOW);
}

void Outputs::setFan(bool enabled) {
  digitalWrite(fanPin_, enabled ? HIGH : LOW);
}