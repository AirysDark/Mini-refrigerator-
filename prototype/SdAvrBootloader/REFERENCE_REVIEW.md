# SD self-flashing bootloader reference review

This note compares established AVR approaches before committing to a hardware architecture. It is not evidence that any option has been built or tested on this refrigerator controller.

## Reference projects

### 1. zevero/avr_boot — direct SD-card bootloader

Repository: https://github.com/zevero/avr_boot

The upstream README documents Petit FatFs, FAT12/FAT16/FAT32 support, a root-level `FIRMWARE.BIN`, direct flash programming, and reported ATmega328P bootloader sizes of 3,674 bytes without debugging and roughly 3,984–3,992 bytes with optional diagnostics. It explicitly has no built-in CRC or version tracking. The Makefile uses `-Os`, function/data sections, and linker garbage collection; the bootloader is built as a dedicated AVR image, not as an ordinary Arduino sketch.

This is the closest reference for the intended workflow. Its implementation and licensing notices must be reviewed before copying or adapting code. The actual image size must be rebuilt for the exact MCU, compiler, options, and pin configuration.

### 2. thseiler/2boots — Intel HEX and serial bootloader

Reference: https://github.com/thseiler/embedded/tree/master/avr/2boots

The supplied project description says this approach retains serial STK500 uploading while supporting SD-based Intel HEX. The FAT format and supported filenames differ from avr_boot. Verify current source, license, target MCU, and build size before choosing it; this repository has not yet been independently built as part of this prototype.

### 3. Optiboot `do_spm()` — application-assisted flash writing

Reference: https://github.com/Optiboot/optiboot

Optiboot 8.0 introduced an application-callable `do_spm` entry point, when built with that feature enabled. This can leave SD/FAT/image parsing in the application and use bootloader code to perform flash operations. It is not a drop-in API for every installed Optiboot binary: the exact version/build option and call interface must be confirmed. A staging area, flash layout, reset/recovery design, and power-loss handling are required. On an ATmega328P, there is no spare internal flash region large enough to stage a full 28 KiB application while also retaining a full application and bootloader, so a proposed staging design needs a concrete memory map (or external storage).

## Fit for this repository

The current prototype uses Arduino `SD.h` plus a C++ updater, and assumes a 4 KiB boot section starting at `0x7000`. That is a useful host-testable experiment, but it has not been proven small enough to execute safely from the boot section. A macro does not change linker placement.

Recommended next direction: **benchmark/adapt the dedicated `avr_boot` architecture before expanding the current Arduino SD adapter**. It matches the desired root-level BIN workflow and was designed around the tight boot-section budget. Keep the current portable image validation and host tests as research/test assets until a tested design decision is made.

The current branch's `PUP1` container (12-byte header + payload + CRC-32) is a prototype-specific format and is not compatible with upstream `avr_boot`, which expects a plain raw `FIRMWARE.BIN`. Do not mix the two formats. Before choosing the custom container, implement and test a packer and document how the target image is produced. Before choosing plain BIN, decide how corruption is detected and how a firmware file is removed/renamed after success so every reset does not unnecessarily reprocess it.

## ATmega328P constraints to verify

- 32 KiB total flash; a 4 KiB boot section leaves 28 KiB for the application (application address range `0x0000–0x6FFF`).
- `0x7000` is a byte address and must agree with BOOTSZ fuses, BOOTRST, linker placement, and the exact MCU.
- The often-quoted `HFUSE=0xD8` is a common ATmega328P setting for a 4 KiB boot section with boot reset enabled, but **do not program fuses until the exact chip, existing fuse values, clock source, and ISP recovery are confirmed**. Fuse mistakes can make ordinary programming or clocking difficult.
- Hardware reset/power-up enters the bootloader only when the fuse and vector configuration support it. A watchdog-triggered reset needs watchdog disable/MCUSR handling early enough to avoid reset loops.
- SD SPI chip-select wiring must match the chosen implementation. Every other SPI device must have its CS driven inactive during SD access. The controller's existing D10 turbo-fan function needs a defined safe startup state because D10 is also the ATmega328P hardware SS pin.
- A 4 KiB bootloader leaves less application space than the standard 512-byte Optiboot configuration. Measure the actual compiled controller firmware rather than assuming it will fit.
- No direct-flash design here is power-loss safe by default. Keep ISP access and test recovery on a spare board before installing it in the controller.

## Status

No physical board has been programmed. This review does not change the main branch or claim that the custom updater is hardware-ready.
