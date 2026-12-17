# SD AVR firmware updater — prototype

**Status: experimental prototype, not a released or installable Arduino library.**

This directory is where the SD-card updater is being developed and tested. Keep it here as prototype code until the parser, flash-writing implementation, boot-section layout, reset handoff, and recovery behavior have been verified. Do not publish or install it as a library yet.

## What exists

- `src/IntelHexParser.h/.cpp`: portable two-pass Intel HEX validation and programming orchestration.
- `src/SdAvrBootloader.h/.cpp`: experimental SD/FAT adapter and ATmega328P flash writer.
- `examples/SDUpdater/SDUpdater.ino`: guarded integration example.
- `test/native/`: host-side parser tests.

The source is organized into modules to make development and testing easier. That organization does **not** mean the code is library-ready.

## Host tests

From the repository root:

```sh
sh prototype/SdAvrBootloader/test/native/run-tests.sh
```

These tests use mock readers and writers. They do not require an Arduino or SD card, and they do not modify hardware. Passing them verifies only the tested parser behavior—not the hardware updater.

## Critical hardware restrictions

**This is not a ready-to-flash bootloader. Do not flash it to a board.**

The AVR adapter intentionally refuses to compile unless `PUPII_BOOTLOADER_LINKED_IN_BOOT_SECTION` is defined. Defining that macro alone does not place code in the boot section. A dedicated and verified build must place every routine needed during self-programming—including SD, SPI, FAT, parser, flash writer, and relevant runtime code—in the boot section. The code size may exceed the available boot section.

The application limit `0x7000` assumes a 4 KiB boot section on a 32 KiB ATmega328P. The boot-section size, BOOTSZ/BOOTRST fuses, lock bits, linker placement, and final ELF/HEX layout must all agree for the exact target board. The ordinary Arduino Uno upload workflow is not a bootloader installer.

The initial bootloader must be installed using ISP. A damaged bootloader may require ISP recovery.

## SD image format

The current prototype looks for `/FIRMWARE.HEX` on a FAT16/FAT32 SD card. Use an Intel HEX application image, not a raw `.bin` file. Data records must be ordered by ascending address, stay below the configured application limit, include a valid EOF record, and have no non-whitespace data after EOF. The parser validates the complete file before asking the writer to begin programming.

## Work still required before library or hardware release

- Define and review a boot-section linker configuration and build target.
- Prove all bootloader code fits in the selected boot section.
- Implement and verify safe reset/jump-to-application behavior, including watchdog handling.
- Confirm flash page boundaries and behavior for sparse HEX records.
- Add tests for malformed images, interrupted updates, and recovery cases.
- Test on the exact ATmega328P board with ISP recovery available.
- Verify behavior under power loss and SD-card read errors.
- Only after these checks, decide whether to package the prototype as an Arduino library.

Until those items are completed, treat this as development code only. The existing refrigerator controller firmware and its fan-control pins should remain independent of this prototype.

## Automated SD-card simulation workflow

The `.github/workflows/test-sd-card-flash.yml` workflow creates a small FAT16 disk image, copies a test `/FIRMWARE.HEX` onto it, extracts the file again, and runs it through the Intel HEX parser with a **mock flash writer**. The image and test HEX are uploaded as a short-lived Actions artifact for inspection.

This checks the FAT image/file handoff and parser-to-writer flow in CI. It does **not** run the AVR SD library, program physical flash, or prove boot-section/linker/reset behavior. It is a simulation only.
