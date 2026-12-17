# Adapting zevero/avr_boot for the refrigerator controller

## Decision

Use `zevero/avr_boot` as the primary architecture to benchmark for a dedicated ATmega328P SD bootloader. Do not merge it into the controller firmware or replace the existing USB/serial flasher yet. Keep this port isolated under the SD-updater prototype until it builds, passes image checks, and is validated on a spare target with ISP recovery available.

Upstream reference: https://github.com/zevero/avr_boot

## Target port configuration

| Setting | Proposed value | Reason / caveat |
|---|---|---|
| MCU | `atmega328p` | Must match the actual chip marking. |
| Clock | `16000000` | Assumes the target really runs at 16 MHz. |
| Boot start | `0x7000` bytes | 4 KiB boot section; application region is `0x0000–0x6FFF`. |
| SD CS | `PORTD`, `DDRD`, bit 4 | Arduino D4 on an ATmega328P. |
| SD data/clock | PB3/MOSI, PB4/MISO, PB5/SCK | Upstream `spi_pins.h` already maps these for ATmega328P. |
| Filesystem | Petit FatFs, FAT16/FAT32 | Upstream configuration; use a FAT16 or FAT32 card. |
| Firmware file | Root `/FIRMWARE.BIN` | Plain contiguous raw binary, **not** the current prototype's PUP1 container. |
| Debug | Disabled for first size build | Upstream reported 3,674 bytes on ATmega328P without optional diagnostics; must rebuild with current toolchain. |

These are proposed build values, not verified hardware settings. The upstream Makefile defaults to ATmega1284P and must not be used unchanged.

## Critical findings from source inspection

1. **No file length guard.** Upstream `doFlash()` loops over the entire application region and fills each page buffer with `0xFF` before reading. A short file therefore results in remaining application pages being erased/programmed as blank. Add a strict file-size check before the first erase/write: reject empty files and any image larger than `BOOT_ADR`; also decide whether a minimum image size or valid reset-vector check is required.
2. **No CRC or authenticity check.** The upstream project explicitly omits CRC/version metadata. A CRC can detect accidental corruption, but not malicious replacement. Pre-validating a CRC before any flash erase requires either a second read pass (reopen/re-read or seek support) or a suitable staged image. Petit FatFs is read-only in this configuration. Do not write flash while still discovering whether the input image is corrupt.
3. **Repeat-on-reset behavior.** The file is not deleted or renamed after a successful update. The bootloader attempts it again on every reset while it is present; unchanged pages are skipped. The safe operating procedure must remove/rename the file on the computer after success, or a deliberate, tested one-shot marker/removal design must be added.
4. **No post-write verification.** Upstream compares source pages to existing flash before writing, but does not verify each programmed page against the source after programming. Add read-back verification or document this limitation before hardware use.
5. **Application handoff is minimal.** Upstream jumps to address zero if flash word zero is not erased. Verify watchdog state, interrupt state, reset cause, and peripheral/pin state for this controller. The application currently uses D10 for turbo-fan control; define a safe startup level and ensure SD CS D4 is inactive before jumping.
6. **Boot-section placement is a build property.** Upstream uses a dedicated AVR GCC/assembler Makefile and linker `.text` start address. An Arduino sketch or a macro does not place code into the boot section. Confirm the final ELF/map and flash image fit entirely below the 4 KiB boot-section limit.
7. **The existing PUP1 format is incompatible.** Current prototype `FIRMWARE.BIN` means a 12-byte `PUP1` header plus payload and CRC-32. Upstream expects a plain raw binary. Do not feed one format to the other. Choose the image format only after the validation design is implemented.
8. **D3 update button is not used upstream.** The reference bootloader checks for the file automatically at startup. Adding a D3-to-GND hold-to-update gate is a separate behavior change and must be tested for reliable reset sampling and bootloader size.

## Fuse and memory constraints

For an ATmega328P with 32 KiB flash, a 4 KiB boot section starts at byte address `0x7000` and leaves 28 KiB for the application. `HFUSE=0xD8` is a commonly used value for a 4 KiB boot section with BOOTRST enabled, but do not program it without reading the chip's current fuses, confirming the exact MCU and clock source, and ensuring ISP recovery. Fuse values are not universal across board variants.

The controller application must be compiled and measured against the reduced `0x0000–0x6FFF` application range. Do not assume it fits just because the existing firmware fits with the standard small Optiboot bootloader.

## License handling

The upstream repository contains a BSD-2-Clause license for its own code, and Petit FatFs source carries separate ChaN copyright/license notices. If source files are vendored or modified, preserve the relevant notices in the source and include both license texts/attributions as required. This plan itself does not copy upstream implementation source into the repository.

## Implementation progress

An isolated source baseline has now been added at [`./bootloader/avr_boot_port/`](./bootloader/avr_boot_port/), with a Makefile configured for ATmega328P, 16 MHz, boot address `0x7000`, and SD CS D4. Upstream source files and license notices are retained in its `upstream/` directory. The first successful GitHub Actions baseline build with AVR-GCC 14.3.0 reported 3,644 flash bytes, leaving approximately 452 bytes in a 4 KiB boot section before hardening. A HEX address-range checker has also been added; its latest CI run still needs confirmation. This is a baseline build target, not a hardened updater.

## Next implementation sequence

1. Confirm the CI build result and inspect the actual ELF/map/HEX ranges and exact bootloader size.
2. Add fail-closed file-size validation before any flash modification.
3. Define a full-image integrity strategy that completes before the first erase and fits within 4 KiB.
4. Add read-back verification and a defined success/retry behavior.
5. Add reset/jump safety, watchdog handling, and the optional D3 hold-to-update behavior without conflicting with D10 turbo-fan control.
6. Verify the generated application BIN starts at address zero, handles sparse sections/gaps correctly, and cannot cross `0x7000`.
7. Run host/image tests and CI builds; then test on a spare ATmega328P with ISP recovery and controlled power-interruption tests.
8. Only after these pass, consider integrating it with the refrigerator controller while preserving the existing USB/serial update path.

## Current status

This is an isolated upstream baseline and source-based port investigation, not a completed or hardened bootloader. The baseline compiles and links, but the upstream safety gaps remain and the latest HEX-check CI run is pending. No physical board has been programmed. Do not flash this baseline or the current custom prototype.
