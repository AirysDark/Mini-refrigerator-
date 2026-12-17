# LEDFlashTest — SD reader wiring and diagnostics

Target: Arduino Uno / ATmega328P with an SPI SD-card module.

## Wiring

| SD-card module pin | Arduino Uno pin |
|---|---|
| CS / SS | D4 |
| MOSI / DI | D11 |
| MISO / DO | D12 |
| SCK / CLK | D13 |
| GND | GND |
| VCC | Supply required by your specific SD module |

**Power warning:** SD cards use 3.3 V logic. Some breakout modules include a regulator and level shifting and can accept 5 V on VCC; bare sockets and some modules cannot. Check the module markings/specification before powering it. Do not connect a bare SD card's signal pins directly to 5 V logic without suitable level shifting.

D10 is configured as OUTPUT to keep the ATmega328P SPI peripheral in master mode. It is not the SD card's CS pin in this test; CS is D4.

## Test behaviour

1. Open Serial Monitor at **115200 baud**.
2. On startup, the sketch attempts to initialize the SD card and open `/FIRMWARE.HEX` in the card's root directory.
3. Serial output reports whether the card initializes, whether the file exists, and its size.
4. After the check, the onboard LED flashes rapidly 20 times, then slowly forever.

The onboard LED is on D13, which is also SPI SCK. The sketch completes all SD access before starting the LED pattern so the LED does not toggle during SD transactions.

## Files

- `LEDFlashTest.ino`: setup and main loop.
- `SdCardDiagnostics.h/.cpp`: SD pin setup and card/file checks.
- `LedFlashPattern.h/.cpp`: non-blocking rapid-to-slow LED pattern.

This is a **reader diagnostic sketch**, not a bootloader. It only checks that the SD card and `/FIRMWARE.HEX` can be read; it does not program flash. The experimental bootloader still needs a verified boot-section build and physical hardware testing before it can safely update an Uno.
