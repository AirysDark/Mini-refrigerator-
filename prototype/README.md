# Prototype: microSD AVR firmware updater

This directory contains the experimental microSD firmware-updater library and supporting image-conversion tools. It is separate from the working refrigerator controller and is **not ready to flash onto hardware**.

## Target assumptions

- Keyestudio MAX / Uno-compatible ATmega328P, 16 MHz, 32 KiB flash.
- microSD module on SPI: CS D4, SCK D13, MOSI D11, MISO D12, VCC and GND.
- Hold the update button on D3 to GND while resetting/powering on.
- The bootloader image format and file name must match the selected updater implementation; see the library and `avr_boot_port` documentation before preparing a card.
- D10 must be configured as an output for SPI master mode. The existing controller also uses D10 for turbo-fan control, so preserve intended output behavior when the application starts.

## Directory layout

- `SdAvrBootloader/` — canonical package containing the Arduino library (`src/`), examples, native tests, and embedded AVR bootloader port/build tools under `bootloader/avr_boot_port/`. The workflow builds the bootloader and packages the complete library ZIP.
- The former standalone `avr_boot_port/` directory has been consolidated into `SdAvrBootloader/bootloader/avr_boot_port/`; build and image-conversion workflows use this single canonical location.
- `SdAvrBootloaderTest/LEDFlashTest/` — standalone LED and SD-card diagnostic sketch for hardware bring-up.
- This README — prototype scope, assumptions, and safety notes.

The earlier root-level sketch and parser files have been removed because they duplicated an older design that was superseded by the modular `SdAvrBootloader/` library.

## AVR flash-programming requirements

AVR self-programming has strict requirements:

- `boot_page_erase()`, `boot_page_fill()`, and `boot_page_write()` take **byte addresses**, not word addresses.
- The page buffer is filled as little-endian 16-bit words; calls advance by two bytes.
- avr-libc does not automatically disable global interrupts for these operations.
- SPM instructions must execute from the boot section, and the linker/fuse/lock configuration must permit the operation.
- A section attribute alone does not make an ordinary Arduino sketch a bootloader. All code needed while application pages are erased—including parser, SD/FAT/SPI support and runtime dependencies—must remain available outside the erased pages, normally in the boot section.

A standard 4 KiB boot section may not be large enough for SD/FAT handling. The current work must not be treated as a production bootloader until a dedicated bootloader build/link configuration, size report, BOOTSZ/BOOTRST fuse plan, lock-bit behavior, and application reset/jump path are verified.

**Do not flash this prototype onto the board yet.** The `0x7000` boot boundary is only an assumption, not a verified fuse/layout setting. Never guess fuse bytes. Install or recover a bootloader using ISP (for example USBasp or another Arduino running ArduinoISP); if the bootloader is corrupted, SD recovery cannot run.

## Testing

Run the library's host-native tests from the repository root:

```sh
sh prototype/SdAvrBootloader/test/native/run-tests.sh
```

These tests cover parser/image handling and failure cases, but they do **not** validate AVR self-programming, confirm boot-section fit, or replace hardware testing on a spare ATmega328P.

The `avr_boot_port` tooling has its own tests and Makefile; see that directory's README before using it. Keep power stable during any future programming test, use a known-good image for the exact ATmega328P board, and never remove the card or power during programming.
