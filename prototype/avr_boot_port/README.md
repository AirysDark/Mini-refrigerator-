# avr_boot ATmega328P port investigation

This directory contains an isolated port investigation of [zevero/avr_boot](https://github.com/zevero/avr_boot). It is not integrated into the main refrigerator firmware and is **not ready to flash**.

## Build and checks

The GitHub Actions workflow .github/workflows/build-avr-boot-port.yml compiles the baseline with AVR-GCC, enforces the 4 KiB size budget, checks the boot HEX address range, runs converter tests, compiles the refrigerator application for an Uno-compatible target, and packages its HEX as a PUP1-wrapped FIRMWARE.BIN. The expanded workflow passed in GitHub Actions run #41. It ran six converter tests, compiled the current refrigerator sketch, and generated a 6,118-byte FIRMWARE.BIN.

Commands: make -C prototype/avr_boot_port; python3 prototype/avr_boot_port/check_boot_image.py prototype/avr_boot_port/avr_boot_atmega328p.hex; python3 -m unittest discover -s prototype/avr_boot_port -p 'test_hex_to_bin.py' -v. Convert an application image with python3 prototype/avr_boot_port/hex_to_bin.py input.hex FIRMWARE.BIN; the output contains a 12-byte PUP1 header and CRC-32.

Provisional build assumptions: ATmega328P, 16 MHz, boot start byte address 0x7000, SD CS on PORTD bit 4 (Arduino D4), diagnostics disabled. These are not confirmed physical board settings. The ELF/map and HEX range must agree with the actual fuses and MCU before installation.

The baseline before hardening reported 3,644 flash bytes. The first passing build after adding the D3 gate, D10/D4 startup handling and file-size guard reported 3,698 bytes, with the HEX range check passing. The expanded CI run passed after those changes: the six converter tests passed, the refrigerator sketch compiled, and the resulting FIRMWARE.BIN was 6,118 bytes.

## Changes in the hardening branch

- D3 is configured as an input with pull-up; if it is not held LOW at startup, the bootloader jumps to address zero.
- D10/PB2 is driven LOW by early main() code because the application documents D10 as an active-high turbo-fan driver.
- D4 is configured HIGH so the proposed active-low SD chip select is inactive before the application handoff.
- After opening FIRMWARE.BIN, the code rejects a zero-length image or a file larger than BOOT_ADR before entering the flash-write loop.

These are initial safeguards, not a complete secure updater. The D10 software setting cannot protect the fan before main() executes; external biasing is still required. The size guard does not detect arbitrary corruption. PUP1 CRC validation and post-write read-back checks are implemented in the prototype source, but their actual 4 KiB fit and hardware behaviour must be confirmed by CI and bench tests. The upstream retry behaviour remains when the button is held and no usable file is found.

## Image format

The isolated prototype now uses a root-level PUP1-wrapped `FIRMWARE.BIN`: bytes 0-3 are ASCII `PUP1`, bytes 4-7 are the payload length as little-endian uint32, bytes 8-11 are the standard IEEE CRC-32 as little-endian uint32, followed by the contiguous application payload. The `hex_to_bin.py` packer validates Intel HEX record checksums and EOF, requires the reset vector at address zero, rejects data outside 0x0000-0x6FFF, fills sparse address gaps with 0xFF, and computes the CRC over the payload only. The bootloader validates the complete payload CRC before the first Flash erase, seeks back to byte 12, then programs and compares each changed page against Flash read-back. These safeguards still require a successful AVR-GCC build and bench validation before hardware use.

## Pin map known from the application README

- A0: NTC thermistor divider midpoint.
- D2: CPU-fan tachometer input.
- D9: CPU-fan MOSFET driver control.
- D10: active-high turbo-fan driver control.

D3, D4 and D11-D13 are proposed updater pins, not physically verified. D13 is used as the SD clock in the proposed bit-banged wiring and should not also be treated as a status LED.

## Licensing

- upstream/ contains reference source from zevero/avr_boot; original notices and license files are retained.
- Petit FatFs source retains ChaN's copyright and license notices.
- Keep upstream source and local changes distinguishable and preserve notices when modifying or redistributing.

## Required before hardware testing

1. Confirm exact MCU, board, clock, wiring, fuse values, and application size.
2. Confirm an ISP programmer and a tested recovery path.
3. Confirm the PUP1 full-image CRC check rejects corrupt images before the first Flash modification.
4. Confirm post-write read-back verification and safe failure behaviour on a spare MCU.
5. Verify linker/map/HEX placement and current size from a passing CI run.
6. Test on a spare MCU with ISP recovery, including missing, empty, corrupt, oversize and power-interruption cases.

**Do not flash this prototype to the refrigerator controller.** No physical MCU has been programmed or validated.
