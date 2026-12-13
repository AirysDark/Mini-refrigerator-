#pragma once

// Verify these pins against your exact Keyes MAX board and wiring.
constexpr uint8_t TEMP_SENSOR_PIN = A0;
constexpr uint8_t PELTIER_PIN = 7;
constexpr uint8_t FAN_PIN = 8;

// Thermistor divider assumptions.
constexpr float THERMISTOR_NOMINAL_OHMS = 10000.0f;
constexpr float SERIES_RESISTOR_OHMS = 10000.0f;
constexpr float THERMISTOR_NOMINAL_C = 25.0f;
constexpr float THERMISTOR_BETA = 3950.0f;

// Cooling hysteresis prevents rapid on/off switching.
constexpr float COOLING_ON_C = 7.0f;
constexpr float COOLING_OFF_C = 4.0f;
constexpr unsigned long FAN_POST_RUN_MS = 60000UL;