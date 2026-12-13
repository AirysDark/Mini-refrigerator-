#pragma once
#include <Arduino.h>
#include <math.h>

// Verify these pins against your exact Keyes MAX board and wiring.
// D9 and D10 support PWM on an Arduino Uno-compatible AVR board.
constexpr uint8_t TEMP_SENSOR_PIN = A0;
constexpr uint8_t BOTTOM_FAN_PIN = 9;
constexpr uint8_t TURBO_FAN_PIN = 10;

// Thermistor divider assumptions.
constexpr float THERMISTOR_NOMINAL_OHMS = 10000.0f;
constexpr float SERIES_RESISTOR_OHMS = 10000.0f;
constexpr float THERMISTOR_NOMINAL_C = 25.0f;
constexpr float THERMISTOR_BETA = 3950.0f;

// Normal 12 V bottom intake fan control.
constexpr float FAN_OFF_C = 4.0f;
constexpr float FAN_FULL_SPEED_C = 7.0f;
constexpr uint8_t FAN_PWM_MIN_ACTIVE = 90;
constexpr uint8_t FAN_PWM_MAX = 255;

// 5 V high-airflow turbo blower/exhaust is a temporary boost, not a continuous
// cycle fan. It runs full-on briefly at startup, on a rapid temperature rise,
// or when very warm; mount airflow toward the exhaust and leave a clear air path.
constexpr unsigned long TURBO_BOOST_DURATION_MS = 20000UL;
constexpr float TURBO_RISE_MIN_C = 4.0f;
constexpr float TURBO_RISE_DELTA_C = 0.4f;
constexpr float TURBO_HOT_TEMP_C = 9.0f;
constexpr uint8_t TURBO_PWM_MAX = 255;
