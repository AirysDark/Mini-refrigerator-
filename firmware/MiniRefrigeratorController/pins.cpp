#include "pins.h"

// Keep all controller GPIO assignments in this translation unit so the pin map
// has one authoritative definition. Values match WIRING.md and README.md.
const uint8_t TEMP_SENSOR_PIN = A0;
const uint8_t CPU_FAN_TACH_PIN = 2;
const uint8_t CPU_FAN_PWM_PIN = 9;
const uint8_t TURBO_FAN_CONTROL_PIN = 10;

// Separate SD updater / ISP installer pin assignments. These are documented
// centrally but are not active in the normal refrigerator controller sketch.
const uint8_t SD_CARD_CS_PIN = 4;
const uint8_t ISP_TARGET_RESET_PIN = 10;
const uint8_t ISP_SPI_SS_PIN = 10;
const uint8_t ISP_SPI_MOSI_PIN = 11;
const uint8_t ISP_SPI_MISO_PIN = 12;
const uint8_t ISP_SPI_SCK_PIN = 13;
