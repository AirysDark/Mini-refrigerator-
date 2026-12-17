#ifndef LED_FLASH_TEST_PINS_H
#define LED_FLASH_TEST_PINS_H

#include <Arduino.h>

// Central pin assignments for the Uno / ATmega328P SD reader test.
namespace Pins {
extern const uint8_t SD_CHIP_SELECT;
extern const uint8_t SPI_MASTER_SELECT;
extern const uint8_t SPI_MOSI;
extern const uint8_t SPI_MISO;
extern const uint8_t SPI_CLOCK;
extern const uint8_t EXTERNAL_LED;
extern const uint8_t ONBOARD_LED;
}

#endif
