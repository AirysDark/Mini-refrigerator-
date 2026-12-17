#pragma once
#include <Arduino.h>
#include <math.h>

// Keyes MAX / Arduino Uno pin assignments.
// A0: glass-encapsulated NTC divider midpoint; confirm sensor parameters before use.
// D2: CPU fan tachometer input (external interrupt INT0).
// D9: CPU fan low-side MOSFET/gate-driver PWM control.
// D10: turbo P-MOSFET/NPN driver control (active HIGH = turbo ON).
constexpr uint8_t TEMP_SENSOR_PIN = A0;
constexpr uint8_t CPU_FAN_PWM_PIN = 9;
constexpr uint8_t CPU_FAN_TACH_PIN = 2;
constexpr uint8_t TURBO_FAN_CONTROL_PIN = 10;

// Thermistor divider: +5V -> 10 kOhm fixed resistor -> A0 -> NTC -> GND.
// Recovered glass-encapsulated water-cooler sensor is not yet identified;
// 10 kOhm at 25 C and beta 3950 below are provisional assumptions.
constexpr float THERMISTOR_NOMINAL_OHMS = 10000.0f;
constexpr float SERIES_RESISTOR_OHMS = 10000.0f;
constexpr float THERMISTOR_NOMINAL_C = 25.0f;
constexpr float THERMISTOR_BETA = 3950.0f;

// CPU fan is a 12 V, 3-wire fan. Red receives constant +12 V.
// PWM switches its black/ground lead through a suitable external MOSFET driver.
// Start/stop hysteresis avoids chatter. Use a minimum running duty to help the
// fan start reliably; tune only after checking the actual fan.
constexpr float CPU_FAN_ON_C = 5.0f;
constexpr float CPU_FAN_OFF_C = 4.0f;
constexpr float CPU_FAN_FULL_SPEED_C = 9.0f;
constexpr uint8_t CPU_FAN_MIN_RUNNING_PWM = 140;
constexpr uint8_t CPU_FAN_PWM_MAX = 255;
constexpr uint8_t CPU_FAN_TACH_PULSES_PER_REV = 2;

// Turbo is a separate 5 V fan switched ON/OFF by a P-channel high-side circuit
// with an NPN gate pull-down, if the exact P-MOSFET ratings confirm suitability.
// D10 HIGH turns the NPN on and the P-channel MOSFET on.
constexpr float TURBO_ON_C = 9.0f;
constexpr float TURBO_OFF_C = 7.0f;
constexpr unsigned long TURBO_BOOST_DURATION_MS = 20000UL;
constexpr float TURBO_RISE_MIN_C = 4.0f;
constexpr float TURBO_RISE_DELTA_C = 0.4f;

// Sample/print interval and sensor validity bounds.
constexpr unsigned long CONTROL_INTERVAL_MS = 1000UL;
constexpr float SENSOR_MIN_VALID_C = -30.0f;
constexpr float SENSOR_MAX_VALID_C = 100.0f;
