# SdAvrBootloader Arduino library (experimental)

This package separates the portable Intel HEX parser from the ATmega328P flash-writing and SD-card adapters.

## Host tests

From the repository root:

```sh
sh prototype/SdAvrBootloader/test/native/run-tests.sh
```

These tests use a mock reader and mock flash writer. They do not require an Arduino or SD card and do not modify hardware.

## Arduino library layout

- `src/IntelHexParser.h/.cpp`: portable two-pass Intel HEX validation/programming orchestration.
- `src/SdAvrBootloader.h/.cpp`: SD/FAT adapter and ATmega328P flash writer.
- `examples/SDUpdater/SDUpdater.ino`: guarded integration example.
- `test/native/`: host unit tests.

## Critical hardware restrictions

**This is not yet a ready-to-flash bootloader.** The AVR adapter intentionally refuses to compile unless `PUPII_BOOTLOADER_LINKED_IN_BOOT_SECTION` is defined. That macro is only a guard; it does not place code in the boot section. A custom linker configuration must place all routines needed during self-programming—including SD, SPI, FAT, parser, flash writer, and relevant runtime code—in the boot section. The 4 KiB assumption may be too small.

The application limit `0x7000` assumes a 4 KiB boot section on a 32 KiB ATmega328P. Confirm BOOTSZ/BOOTRST fuses, lock bits, linker placement, and final ELF/HEX layout for the exact board before any hardware programming. Do not use the standard Uno upload workflow to install this example.

The initial bootloader must be installed using ISP. A damaged bootloader cannot update itself from SD; ISP recovery is required.

## SD image format

Place a valid Intel HEX image at `/FIRMWARE.HEX` on a FAT16/FAT32 card. Data records must be ordered by ascending address, remain below the configured application limit, include a valid EOF record, and contain no non-whitespace data after EOF. The entire file is validated before the flash writer is started.

## Current limitations

- No custom boot-section linker script or bootloader build target yet.
- No verified reset/jump-to-application path.
- SD/FAT/runtime code size has not been proven to fit in the boot section.
- No physical board test or power-loss recovery test has been performed.
- Native parser tests do not prove hardware flash programming is safe.
