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
// D4  - SD-card chip select in the SD self-update bootloader (not the normal sketch).
// D10 - ISP target RESET and hardware SS in the separate ISP installer.
// D11 - SPI MOSI; D12 - SPI MISO; D13 - SPI SCK (Uno hardware SPI).
// These SD/ISP pins belong to separate bootloader contexts, not normal controller
// operation. D10 is reused for turbo control by the normal sketch; disconnect
// fan-driver signals before running the ISP installer.
//
// GPIO values below are defined once in pins.cpp. Do not wire a fan or heater
// directly to any GPIO.

extern const uint8_t TEMP_SENSOR_PIN;
extern const uint8_t CPU_FAN_TACH_PIN;
extern const uint8_t CPU_FAN_PWM_PIN;
extern const uint8_t TURBO_FAN_CONTROL_PIN;
extern const uint8_t SD_CARD_CS_PIN;
extern const uint8_t ISP_TARGET_RESET_PIN;
extern const uint8_t ISP_SPI_SS_PIN;
extern const uint8_t ISP_SPI_MOSI_PIN;
extern const uint8_t ISP_SPI_MISO_PIN;
extern const uint8_t ISP_SPI_SCK_PIN;
