# avr_boot ATmega328P port investigation

This directory contains an isolated port investigation of [zevero/avr_boot](https://github.com/zevero/avr_boot). It is not integrated into the main refrigerator firmware and is **not ready to flash**.

## Build and checks

The GitHub Actions workflow .github/workflows/build-avr-boot-port.yml compiles the baseline with AVR-GCC, enforces the 4 KiB size budget, and checks that Intel HEX data stays within the configured boot address range.

Commands: make -C prototype/avr_boot_port; then python3 prototype/avr_boot_port/check_boot_image.py prototype/avr_boot_port/avr_boot_atmega328p.hex

Provisional build assumptions: ATmega328P, 16 MHz, boot start byte address 0x7000, SD CS on PORTD bit 4 (Arduino D4), diagnostics disabled. These are not confirmed physical board settings. The ELF/map and HEX range must agree with the actual fuses and MCU before installation.

The previous baseline reported 3,644 flash bytes. The new D3 startup gate, D10/D4 startup pin handling, and file-size guard change that binary size, so the current build result must be checked before claiming it fits.

## Changes in the hardening branch

- D3 is configured as an input with pull-up; if it is not held LOW at startup, the bootloader jumps to address zero.
- D10/PB2 is driven LOW by early main() code because the application documents D10 as an active-high turbo-fan driver.
- D4 is configured HIGH so the proposed active-low SD chip select is inactive before the application handoff.
- After opening FIRMWARE.BIN, the code rejects a zero-length image or a file larger than BOOT_ADR before entering the flash-write loop.

These are initial safeguards, not a complete secure updater. The D10 software setting cannot protect the fan before main() executes; external biasing is still required. The size guard does not detect arbitrary corruption. There is no full-image CRC validation before erase and no post-write read-back verification yet. The upstream retry behaviour remains when the button is held and no usable file is found.

## Image format

The upstream bootloader expects a plain contiguous raw root-level FIRMWARE.BIN. It does not accept the custom PUP1 container used by the separate native SdAvrBootloader prototype. The conversion process must ensure the BIN represents application bytes beginning at address zero and that all application data fits below 0x7000.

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
3. Validate full-image integrity before the first flash modification; the current raw-BIN flow does not yet do this.
4. Add post-write read-back verification and define failure behaviour.
5. Verify linker/map/HEX placement and current size from a passing CI run.
6. Test on a spare MCU with ISP recovery, including missing, empty, corrupt, oversize and power-interruption cases.

**Do not flash this prototype to the refrigerator controller.** No physical MCU has been programmed or validated.
