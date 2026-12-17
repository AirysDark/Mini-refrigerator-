#include "pins.h"

// Keep all controller GPIO assignments in this translation unit so the pin map
// has one authoritative definition. Values match WIRING.md and README.md.
const uint8_t TEMP_SENSOR_PIN = A0;
const uint8_t CPU_FAN_TACH_PIN = 2;
const uint8_t CPU_FAN_PWM_PIN = 9;
const uint8_t TURBO_FAN_CONTROL_PIN = 10;
