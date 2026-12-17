# LEDFlashTest — SD reader diagnostics

Target: Arduino Uno / ATmega328P with an SPI SD-card module and one external LED.

## Pin assignments

All pin assignments used by the sketch are centralized in `Pins.cpp`; declarations are in `Pins.h`.

| Signal | Arduino Uno pin |
|---|---|
| SD CS / SS | D4 |
| SPI master select (must be OUTPUT) | D10 |
| SD MOSI / DI | D11 |
| SD MISO / DO | D12 |
| SD SCK / CLK | D13 |
| External 3.3 V LED control | D6 |
| SD GND | GND |
| SD VCC | Supply supported by your specific SD module |

The onboard LED is **not used by the flash-pattern code**. On Uno boards, the onboard LED is physically connected to D13, which is also the SPI clock. It may flicker during SD-card transactions; that is a hardware side effect of SPI activity, not a second LED output in this sketch.

**Power warning:** SD cards use 3.3 V logic. Some breakout modules include a regulator and level shifting and can accept 5 V on VCC; bare sockets and some modules cannot. Check the module markings/specification before powering it. Do not connect a bare SD card's signal pins directly to 5 V logic without suitable level shifting.

## External LED wiring

The external LED is controlled by **D6**, powered from 3.3 V:

`3.3 V -> 330 Ω to 1 kΩ resistor -> LED anode (+); LED cathode (-) -> D6`

Use a series resistor. The code drives D6 LOW to turn the LED on and switches D6 to high-impedance INPUT to turn it off, avoiding driving the 5 V Uno output HIGH against the 3.3 V supply. The LED anode is usually the longer leg; the cathode is usually the shorter leg or the side next to the flat edge of the LED body.

D10 must be OUTPUT for the Uno's hardware SPI peripheral to remain in master mode. D10 is not the SD chip-select pin; CS is D4. D10 also controls the refrigerator's active-high turbo-fan MOSFET, so disconnect D10 from the fan driver during diagnostic bench tests. The SD diagnostics run before the external LED pattern begins.

## Change the LED pattern

Edit **`Config.cpp`**; the flash logic itself does not need to change.

- `rapidFlashCount`: number of rapid flashes before switching to slow mode.
- `rapidHalfPeriodMs`: each ON and OFF interval during rapid flashing. `100` means 100 ms on + 100 ms off.
- `slowHalfPeriodMs`: each ON and OFF interval during slow flashing. `1000` means 1 second on + 1 second off.
- `useExternalLed`: set `true` or `false` to enable/disable the D6 external LED.

The default is 20 rapid flashes at 100 ms per half-cycle, then 1000 ms per half-cycle. Only the external LED is controlled by the pattern. The error pattern indicates a card/file/container-structure problem; it does not prove the payload CRC is valid.

## Serial diagnostics

Open Serial Monitor at **115200 baud**. At startup, the sketch attempts to initialize the SD card and open `/FIRMWARE.BIN` from the card's root directory. It reports card status and checks the 12-byte PUP1 header, payload length, and exact container size. The bootloader additionally validates CRC-32 before erasing Flash. If a structurally valid PUP1 file is found, the external LED flashes rapidly 20 times and then slowly forever. If the SD card cannot initialize, the file is missing, or the PUP1 header/length/size is invalid, the LED instead repeats three short flashes followed by a long pause.

## Source files

- `LEDFlashTest.ino`: sketch entry point.
- `Pins.h/.cpp`: centralized pin assignments.
- `Config.h/.cpp`: LED pattern settings.
- `SdCardDiagnostics.h/.cpp`: SD card and firmware-file checks.
- `LedFlashPattern.h/.cpp`: non-blocking external LED pattern.

This is a **reader diagnostic sketch**, not a bootloader. It checks whether the SD card contains a structurally valid PUP1 `/FIRMWARE.BIN`; it does not verify CRC-32 or program Flash. The experimental bootloader must be built, fuse-verified, and tested on a spare MCU before use. The experimental bootloader still needs a verified boot-section build and physical hardware testing before it can safely update an Uno.
