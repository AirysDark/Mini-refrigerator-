#pragma once
#include <Arduino.h>

// Central pin map for the Mini Refrigerator Controller (Keyes MAX / Arduino Uno).
// Hardware power connections are not GPIO pins and are documented in WIRING.md.
//
// A0  - NTC thermistor divider midpoint
// D2  - CPU fan tachometer input (INT0)
// D9  - CPU fan external MOSFET/gate-driver PWM control
// D10 - 5 V turbo fan high-side switch NPN control (HIGH = ON)
//
// D11/MOSI, D12/MISO and D13/SCK are the Uno hardware SPI pins used by the
// separate ISP bootloader installer. They are not used by this controller
// sketch; disconnect fan-driver signals from D9/D10 before running that installer.

extern const uint8_t TEMP_SENSOR_PIN;
extern const uint8_t CPU_FAN_TACH_PIN;
extern const uint8_t CPU_FAN_PWM_PIN;
extern const uint8_t TURBO_FAN_CONTROL_PIN;
