# avr_boot ATmega328P port investigation

This directory contains an isolated port investigation of [zevero/avr_boot](https://github.com/zevero/avr_boot). It is not integrated into the main refrigerator firmware and is **not ready to flash**.

## Build and checks

The GitHub Actions workflow .github/workflows/build-avr-boot-port.yml compiles the isolated PUP1 bootloader with AVR-GCC, enforces the 4 KiB size budget, checks the boot HEX address range, runs converter tests, compiles the refrigerator application for an Uno-compatible target, and packages its HEX as a PUP1-wrapped FIRMWARE.BIN. Earlier raw-BIN workflow run #41 passed before the PUP1 changes; it is not evidence that the new PUP1 implementation builds or fits.

Commands: make -C prototype/avr_boot_port; python3 prototype/avr_boot_port/check_boot_image.py prototype/avr_boot_port/avr_boot_atmega328p.hex; python3 -m unittest discover -s prototype/avr_boot_port -p 'test_hex_to_bin.py' -v. Convert an application image with python3 prototype/avr_boot_port/hex_to_bin.py input.hex FIRMWARE.BIN; the output contains a 12-byte PUP1 header and CRC-32.

Provisional build assumptions: ATmega328P, 16 MHz, boot start byte address 0x7000, SD CS on PORTD bit 4 (Arduino D4), diagnostics disabled. The size-reduction branch disables FAT12 while retaining FAT16 and FAT32. It also avoids `pf_lseek()` by reopening `FIRMWARE.BIN` and reading past the 12-byte header before the programming pass. These are not confirmed physical board settings. The ELF/map and HEX range must agree with the actual fuses and MCU before installation.

Historical raw-BIN builds measured 3,644 and 3,698 bytes before PUP1 CRC support. The current PUP1 build passed CI at 3,830 bytes total flash image size (3,816 bytes of .text plus 14 bytes of .data), leaving 266 bytes below the 4 KiB boot-section limit. This is a compile/link and image-layout result, not a substitute for bench validation.

## Changes in the hardening branch

- D3 is configured as an input with pull-up. If D3 is not held LOW at startup, the bootloader jumps to address zero only when the EEPROM application-valid marker is present and the reset vector is non-erased; otherwise it halts safely.
- D10/PB2 is driven LOW by early main() code because the application documents D10 as an active-high turbo-fan driver.
- D4 is configured HIGH so the proposed active-low SD chip select is inactive before the application handoff.
- After opening FIRMWARE.BIN, the code requires a valid PUP1 header, bounded payload size, exact container length and matching whole-payload CRC before entering the flash-write loop.
- The final two EEPROM bytes (addresses 0x3FE–0x3FF) are reserved for the application-valid marker `0xA55A`. The marker is invalidated and read/write completion awaited before Flash programming; it is committed only after all required pages pass read-back verification. A missing/invalid marker prevents application handoff and leaves D3-low SD recovery available.

These are initial safeguards, not a complete secure updater. The D10 software setting cannot protect the fan before main() executes; external biasing is still required. The size guard does not detect arbitrary corruption. PUP1 CRC validation and post-write read-back checks are implemented in the prototype source, but their actual 4 KiB fit and hardware behaviour must be confirmed by CI and bench tests. The updater now attempts the file check once and waits for D3 release. It boots only when the EEPROM validity marker is `0xA55A` and Flash word zero is not erased. If the marker is absent or invalid, or Flash is blank, it halts with the active-high fan control held low. A first-time install with erased EEPROM must complete a successful SD update before normal application handoff is allowed.

## Image format

The isolated prototype now uses a root-level PUP1-wrapped `FIRMWARE.BIN`: bytes 0-3 are ASCII `PUP1`, bytes 4-7 are the payload length as little-endian uint32, bytes 8-11 are the standard IEEE CRC-32 as little-endian uint32, followed by the contiguous application payload. The `hex_to_bin.py` packer validates Intel HEX record checksums and EOF, requires the reset vector at address zero, rejects data outside 0x0000-0x6FFF, fills sparse address gaps with 0xFF, and computes the CRC over the payload only. The bootloader validates the complete payload CRC before the first Flash erase, then reopens the file and reads past the 12-byte header. It invalidates the EEPROM app marker before programming and compares each changed page against Flash read-back; it writes the marker only after all required pages verify. CI now confirms the AVR-GCC build fits the 4 KiB section, the HEX range is valid, converter tests pass, and the application builds and packages. These results do not replace bench validation before hardware use.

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

## ATmega328P fuse plan (verify against the exact MCU datasheet and programmer)

For the provisional 16 MHz ATmega328P design with a 4 KiB boot section at byte address `0x7000`, the intended fuse bytes are:

- High fuse `0xD8`: 4 KiB boot section and `BOOTRST` enabled.
- Low fuse `0xFF`: external 16 MHz crystal/resonator clock selection.
- Extended fuse `0xFD`: 2.7 V brown-out detection.

These values are not written by the HEX image and must be programmed separately via ISP. Read the fuses back after programming. Confirm clock hardware and supply voltage before using these settings; a wrong clock fuse can make the MCU appear unresponsive, and brown-out detection does not replace a properly regulated supply. Do not run ISP fuse/programming commands against the refrigerator controller during initial validation.

## Required before hardware testing

1. Confirm exact MCU, board, clock, wiring, fuse values, and application size; read back `lfuse=0xFF`, `hfuse=0xD8`, `efuse=0xFD` on a spare ATmega328P.
2. Confirm an ISP programmer and a tested recovery path.
3. Confirm the PUP1 full-image CRC check rejects corrupt images before the first Flash modification.
4. Confirm post-write read-back verification and safe failure behaviour on a spare MCU.
5. Verify linker/map/HEX placement and current size from a passing CI run.
6. Test on a spare MCU with ISP recovery, including missing, empty, corrupt, oversize and power-interruption cases.

**Do not flash this prototype to the refrigerator controller.** No physical MCU has been programmed or validated.
