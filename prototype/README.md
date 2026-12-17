# Prototype: microSD AVR firmware updater

This folder is a **hardware-dependent prototype**, separate from the working refrigerator controller.

## Intended target

- Keyestudio MAX / Uno-compatible ATmega328P, 16 MHz, 32 KiB flash.
- microSD module on SPI: CS D4, SCK D13, MOSI D11, MISO D12, VCC and GND.
- Hold the update button on D3 to GND while resetting/powering on.
- Firmware file on a FAT16/FAT32 card: `FIRMWARE.HEX` in the card root.
- D10 must remain configured as an output while SPI master mode is used. The existing controller also uses D10 for turbo-fan control; this prototype runs before the application and does not preserve fan output state.

## Important bootloader requirement

This is **not an ordinary Arduino sketch that can safely flash itself**. The `avr/boot.h` page erase/write operations must execute from the ATmega328P boot section. The bootloader must be linked into that section, the BOOTSZ/BOOTRST fuses must be configured appropriately, and lock bits must permit the intended operation. Install the initial bootloader with an ISP programmer (for example USBasp or another Arduino running ArduinoISP).

The source currently assumes a 4 KiB boot section beginning at `0x7000` and reserves that region from firmware writes. The SD/FAT code may exceed that size; **do not program this prototype onto the board until the bootloader size, linker placement, fuses, and generated HEX have been checked**. A dedicated bootloader build configuration and on-hardware verification are still required. If the bootloader itself is corrupted, SD recovery cannot run; ISP recovery is required.

## Update behavior

1. Hold D3 low during reset to request an update.
2. The bootloader opens `/FIRMWARE.HEX`.
3. It validates Intel HEX record checksums and address bounds before writing each record.
4. It writes application flash pages and verifies each page.
5. On success it resets into the application. On failure it stays in the bootloader and blinks the LED.

Use a known-good, correctly built Uno firmware HEX file. Keep power stable during programming. Do not remove the card or power during an update.

## Files

- `SdCardBootloader.ino` — startup, button detection and status reporting.
- `BootConfig.h` — board pins and flash layout assumptions.
- `IntelHex.h/.cpp` — Intel HEX parsing and checksum/address validation.
- `FlashWriter.h/.cpp` — page buffering, AVR boot-section writes and verification.
- `SdFirmware.h/.cpp` — card initialization and firmware file handling.

## Build status

This is a source prototype, not yet a validated bootloader binary. The normal project workflow compiles the refrigerator application for `arduino:avr:uno`; that workflow does **not** link this code into the boot section. A dedicated build recipe must be added after confirming the exact board and boot-section layout.
