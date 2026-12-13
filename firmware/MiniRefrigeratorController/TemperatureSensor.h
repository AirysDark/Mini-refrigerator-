#pragma once
#include <Arduino.h>

class TemperatureSensor {
 public:
  explicit TemperatureSensor(uint8_t analogPin);
  float readCelsius();
  bool isValid(float temperatureC) const;

 private:
  uint8_t pin_;
};