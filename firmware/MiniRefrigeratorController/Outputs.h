#pragma once
#include <Arduino.h>

class Outputs {
 public:
  Outputs(uint8_t cpuFanPwmPin, uint8_t turboFanControlPin);
  void begin();
  void setCpuFanSpeed(uint8_t pwm);
  void setTurboFan(bool on);

 private:
  uint8_t cpuFanPwmPin_;
  uint8_t turboFanControlPin_;
};
