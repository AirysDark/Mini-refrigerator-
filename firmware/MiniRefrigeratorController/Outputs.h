#pragma once
#include <Arduino.h>

class Outputs {
 public:
  explicit Outputs(uint8_t fanPin);
  void begin();
  void setFanSpeed(uint8_t pwm);

 private:
  uint8_t fanPin_;
};
