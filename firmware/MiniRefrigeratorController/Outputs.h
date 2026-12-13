#pragma once
#include <Arduino.h>

class Outputs {
 public:
  Outputs(uint8_t peltierPin, uint8_t fanPin);
  void begin();
  void setPeltier(bool enabled);
  void setFan(bool enabled);

 private:
  uint8_t peltierPin_;
  uint8_t fanPin_;
};