#pragma once
#include <Arduino.h>

// Verify these pins against your exact Keyes MAX board and wiring.
// D9 supports PWM on an Arduino Uno-compatible AVR board.
constexpr uint8_t TEMP_SENSOR_PIN = A0;
constexpr uint8_t FAN_PIN = 9;

// Thermistor divider assumptions.
constexpr float THERMISTOR_NOMINAL_OHMS = 10000.0f;
constexpr float SERIES_RESISTOR_OHMS = 10000.0f;
constexpr float THERMISTOR_NOMINAL_C = 25.0f;
constexpr float THERMISTOR_BETA = 3950.0f;

// Bottom intake fan control: off at/below 4 C, ramp up to full speed by 7 C.
constexpr float FAN_OFF_C = 4.0f;
constexpr float FAN_FULL_SPEED_C = 7.0f;
constexpr uint8_t FAN_PWM_MIN_ACTIVE = 90;  // Raise if the fan cannot start reliably.
constexpr uint8_t FAN_PWM_MAX = 255;
