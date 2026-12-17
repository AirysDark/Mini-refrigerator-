# Prototype: microSD AVR firmware updater

This folder is a **hardware-dependent source prototype**, separate from the working refrigerator controller. It is not a ready-to-flash bootloader.

## Target assumptions

- Keyestudio MAX / Uno-compatible ATmega328P, 16 MHz, 32 KiB flash.
- microSD module on SPI: CS D4, SCK D13, MOSI D11, MISO D12, VCC and GND.
- Hold the update button on D3 to GND while resetting/powering on.
- Firmware file on a FAT16/FAT32 card: `FIRMWARE.HEX` in the card root.
- D10 must be configured as an output for SPI master mode. The existing controller also uses D10 for turbo-fan control, so preserve the intended output behavior when the application starts.

## AVR-LibC boot API notes

The flash writer now uses the MCU's `SPM_PAGESIZE` as a compile-time check against the configured page size, waits for EEPROM and SPM operations, disables interrupts while modifying flash, restores the saved interrupt state, re-enables read-while-write (RWW), and verifies the programmed page.

These functions have strict requirements:

- `boot_page_erase()`, `boot_page_fill()`, and `boot_page_write()` take **byte addresses**, not word addresses.
- The page buffer is filled as little-endian 16-bit words; calls advance by two bytes.
- avr-libc does not automatically disable global interrupts for these operations.
- The SPM instructions must execute from the boot section and the bootloader's memory/fuse/lock configuration must permit the operation.
- `BOOTLOADER_SECTION` can mark functions for a linker section, but the linker must actually place that section at the configured boot address. Adding the attribute alone does not make an ordinary Arduino sketch a bootloader.

Reference: [AVR-LibC bootloader support utilities](https://www.nongnu.org/avr-libc/user-manual/group__avr__boot.html).

## Critical architecture gap

**Do not flash this source onto the board yet.** The ATmega328P can only safely self-program from boot-section code. While application flash pages are being erased, every routine still needed to continue the update—including the Intel HEX parser, SD/FAT/SPI code and any required runtime code—must remain available outside the pages being erased, normally by being linked into the boot section. A standard 4 KiB boot section may not be large enough for SD/FAT handling. The current Arduino `.ino` entry point is still a prototype and does not implement a real application jump/reset path.

Before hardware use, the project needs a dedicated bootloader build/link configuration, a size report proving all required code fits, correct BOOTSZ/BOOTRST fuse planning, confirmed lock-bit behavior, and testing on a spare ATmega328P. Never guess fuse bytes. The 4 KiB boundary `0x7000` is only an assumption for this prototype.

Install the initial bootloader with ISP (for example USBasp or another Arduino running ArduinoISP). If the bootloader itself is corrupted, SD recovery cannot run; ISP recovery is required.

## Update design

1. Hold D3 low during reset to request an update.
2. Open `/FIRMWARE.HEX` from the SD card.
3. Validate the Intel HEX records and checksums before any page erase.
4. Write application flash pages and verify each page.
5. On success, reset into the application. On failure, stay in the bootloader and indicate the error.

Use a known-good HEX for the exact ATmega328P board, keep power stable, and never remove the card or power during programming. The current parser validates syntax/checksums and address bounds, but a production updater should also verify the complete image policy (including supported record types and strict EOF handling) before writing.

## Source files

- `SdCardBootloader.ino` — prototype startup, button detection and status LED.
- `BootConfig.h` — board pins and flash layout assumptions.
- `IntelHex.h/.cpp` — Intel HEX parsing and checksum/address validation.
- `FlashWriter.h/.cpp` — AVR flash-page writes and verification.
- `SdFirmware.h/.cpp` — card initialization and firmware file handling.

## Library and test status

The Arduino library package is now under `SdAvrBootloader/` with a public API, separate Intel HEX parser, SD/AVR adapter, example, and host-native tests. Run the parser tests from the repository root with:

```sh
sh prototype/SdAvrBootloader/test/native/run-tests.sh
```

The native tests exercise valid HEX, checksum rejection before writes, missing EOF, trailing records, address bounds, out-of-order data, line limits, and writer failures. GitHub Actions runs these host tests on changes to this prototype branch. These tests do **not** validate AVR self-programming or prove the updater fits in the boot section.

The root-level source files in this directory are the earlier design sketch; the library package is the newer modular implementation. The normal refrigerator workflow compiles only the application for `arduino:avr:uno`; it does **not** link the library into the boot section. A dedicated bootloader build/link configuration, size report, fuse/lock planning, and hardware validation remain outstanding.
