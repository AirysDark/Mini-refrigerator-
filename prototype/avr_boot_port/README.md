# avr_boot ATmega328P port investigation

This directory contains an **isolated baseline build** of [zevero/avr_boot](https://github.com/zevero/avr_boot), configured for the proposed refrigerator-controller target. It is not integrated into the main firmware and is not ready to flash.

## Build

The GitHub Actions workflow `.github/workflows/build-avr-boot-port.yml` builds the baseline with AVR-GCC and checks that the generated Intel HEX data stays inside the configured boot address range. The first successful baseline run with AVR-GCC 14.3.0 reported 3,644 flash bytes, leaving about 452 bytes of the 4 KiB section before any safety hardening. This is only the baseline build; adding checks may exceed the section budget. To build locally on a system with `gcc-avr`, `avr-libc`, `binutils-avr`, and `make` installed:

```sh
make -C prototype/avr_boot_port
```

The proposed build settings are ATmega328P, 16 MHz, boot start byte address `0x7000`, SD CS on PORTD bit 4 (Arduino D4), and diagnostics disabled. The range checker can also be run directly with `python3 prototype/avr_boot_port/check_boot_image.py prototype/avr_boot_port/avr_boot_atmega328p.hex`; it validates Intel HEX checksums and ensures data records stay inside `0x7000–0x7FFF`. The build output/map and HEX range check must be inspected to confirm that the complete bootloader fits in the selected 4 KiB section. A successful compiler exit alone does not establish correct fuse settings or hardware behavior.

## Contents and licensing

- `upstream/` contains reference source fetched from `zevero/avr_boot`; its license file and original source notices are retained.
- Petit FatFs files retain ChaN's source notices and licensing terms.
- `Makefile` is a local adaptation of the upstream build configuration.

Keep upstream source and the custom port clearly distinguished. Preserve all upstream notices if modifying or redistributing these files.

## Known upstream behavior: do not flash this baseline

This is intentionally the **unmodified upstream behavior** for a reproducible size/build baseline. Source inspection found limitations that must be resolved before hardware use:

- No pre-flash image-size validation. A short input can cause the remainder of the application region to be filled/programmed as erased bytes.
- No CRC or other full-image integrity validation before the first erase/write.
- No post-write read-back verification.
- The bootloader retries `FIRMWARE.BIN` at each reset while the file remains on the card.
- It does not implement the project's requested D3 hold-to-update gate.
- Reset/jump and peripheral states have not been validated for this controller, including the D10 turbo-fan output.

The input is a plain contiguous raw `FIRMWARE.BIN`, not the custom `PUP1` image format used by the separate `SdAvrBootloader` experiment.

## Required before any hardware test

1. Confirm exact MCU, clock, wiring, fuse values, and application size.
2. Add fail-closed file-length validation before any flash modification.
3. Define a complete-image integrity strategy that validates the entire file before any flash modification, while fitting the boot-section budget.
4. Add post-write verification and safe failure behavior.
5. Verify linker/map/HEX address ranges and the 4 KiB limit.
6. Keep ISP recovery available and test first on a spare MCU with controlled power-interruption tests.

**Do not flash the baseline to the refrigerator controller.** No physical MCU has been programmed as part of this investigation.
