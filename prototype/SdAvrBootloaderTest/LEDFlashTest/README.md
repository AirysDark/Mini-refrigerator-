# LEDFlashTest — SD reader wiring and diagnostics

Target: Arduino Uno / ATmega328P with an SPI SD-card module.

## SD-card reader wiring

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

## External LED wiring

The extra LED is assigned to **D6**. Because you want to power it from 3.3 V, wire it as an active-low output:

`3.3 V -> 330 Ω to 1 kΩ resistor -> LED anode (+); LED cathode (-) -> D6`

Use a series resistor; do not connect the LED directly between 3.3 V and D6. The code drives D6 LOW to turn the LED on and switches D6 to high-impedance INPUT to turn it off. This avoids driving the 5 V Uno output HIGH against the 3.3 V LED supply. Confirm LED polarity: the anode is usually the longer leg, and the cathode is usually the shorter leg / flat side.

## Test behaviour

1. Open Serial Monitor at **115200 baud**.
2. On startup, the sketch attempts to initialize the SD card and open `/FIRMWARE.HEX` in the card's root directory.
3. Serial output reports whether the card initializes, whether the file exists, and its size.
4. After the check, both the onboard LED and external D6 LED flash rapidly 20 times, then slowly forever.

The onboard LED is on D13, which is also SPI SCK. The sketch completes all SD access before starting the LED pattern so the onboard LED does not toggle during SD transactions.

## Files

- `LEDFlashTest.ino`: setup and main loop.
- `SdCardDiagnostics.h/.cpp`: SD pin setup and card/file checks.
- `LedFlashPattern.h/.cpp`: non-blocking onboard and external LED pattern.

This is a **reader diagnostic sketch**, not a bootloader. It only checks that the SD card and `/FIRMWARE.HEX` can be read; it does not program flash. The experimental bootloader still needs a verified boot-section build and physical hardware testing before it can safely update an Uno.
