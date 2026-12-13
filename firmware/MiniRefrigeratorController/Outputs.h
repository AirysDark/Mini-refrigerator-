#pragma once
#include <Arduino.h>

class Outputs {
 public:
  Outputs(uint8_t bottomFanPin, uint8_t turboFanPin);
  void begin();
  void setBottomFanSpeed(uint8_t pwm);
  void setTurboFanSpeed(uint8_t pwm);

 private:
  uint8_t bottomFanPin_;
  uint8_t turboFanPin_;
};
