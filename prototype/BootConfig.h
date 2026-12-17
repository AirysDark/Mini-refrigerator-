#pragma once
#include <Arduino.h>

// ATmega328P / Uno assumptions. Confirm the exact MCU before building.
constexpr uint8_t SD_CS_PIN = 4;
constexpr uint8_t UPDATE_BUTTON_PIN = 3;  // button to GND, INPUT_PULLUP
constexpr uint8_t STATUS_LED_PIN = LED_BUILTIN;
constexpr char FIRMWARE_PATH[] = "/FIRMWARE.HEX";

// ATmega328P has 32 KiB flash. This prototype reserves the top 4 KiB
// (0x7000..0x7FFF) for a custom bootloader.
constexpr uint32_t MCU_FLASH_BYTES = 32768UL;
constexpr uint32_t BOOT_SECTION_START = 0x7000UL;
constexpr uint16_t FLASH_PAGE_BYTES = 128;
constexpr uint16_t HEX_LINE_MAX = 96;
