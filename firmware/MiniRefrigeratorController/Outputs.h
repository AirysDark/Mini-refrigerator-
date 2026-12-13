#pragma once
#include <Arduino.h>

class Outputs {
 public:
  explicit Outputs(uint8_t turboFanPin);
  void begin();
  void setTurboFanSpeed(uint8_t pwm);

 private:
  uint8_t turboFanPin_;
};
