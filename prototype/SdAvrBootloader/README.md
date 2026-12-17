# SD AVR firmware updater — prototype

**Status: experimental Arduino library source; not approved for installation as a hardware bootloader.** The source is packaged in Arduino library layout, but its boot-section image and hardware recovery path still require independent verification.

The prototype now has a raw-binary image path to reduce Intel HEX parsing overhead. It is still development code: the boot-section linker layout, fuses, startup handoff, code-size fit, and physical recovery behavior are not verified.

## Arduino library packaging

The canonical Arduino library source is this directory: `src/`, `examples/`, `library.properties`, and `test/`. Install it by copying `prototype/SdAvrBootloader/` into your Arduino `libraries/SdAvrBootloader/` directory, or use the ZIP artifact produced by the build workflow. The library API is `SdAvrBootloader::updateFromSd()`; it must only be linked into a purpose-built boot-section image with the required linker layout and fuses. A standard Arduino sketch build is not safe.

## Current image format

The SD adapter now opens `/FIRMWARE.BIN`. This is **not** a plain `avr-objcopy -O binary` file. It uses a 12-byte header followed by the contiguous application bytes:

| Offset | Size | Meaning |
|---|---:|---|
| 0 | 4 | ASCII magic `PUP1` |
| 4 | 4 | Payload length, unsigned little-endian |
| 8 | 4 | IEEE CRC-32 of payload, unsigned little-endian |
| 12 | length | Raw application payload, starting at flash address 0 |

The updater checks the magic, non-zero length, configured application limit, complete payload CRC-32, and absence of trailing bytes **before** calling the flash writer. It then rewinds and streams the payload to addresses starting at zero. This validates accidental corruption, not authenticity, and it does not make the update power-loss-safe.

A plain raw BIN from `avr-objcopy` has no address metadata or CRC header and is therefore not directly accepted. The image packer/conversion step must produce the documented `PUP1` container. The build workflow packages the Arduino library as a ZIP and creates PUP1-wrapped application BIN artifacts from the controller HEX. CI packaging does not program hardware.

## Target assumptions

- Uno-compatible ATmega328P, 16 MHz, 32 KiB flash.
- SD SPI: CS D4, SCK D13, MOSI D11, MISO D12.
- D10 must be OUTPUT for SPI master mode.
- Update button D3 to GND at reset/power-up.
- Application limit `0x7000` assumes a 4 KiB boot section and must match BOOTSZ/BOOTRST fuses and linker layout.
- The existing refrigerator controller uses D10 for turbo-fan control; startup handoff must account for this.

## Proven implementation references

Before expanding the custom updater, review [`REFERENCE_REVIEW.md`](./REFERENCE_REVIEW.md), which compares `zevero/avr_boot`, `2boots`, and Optiboot's application-callable `do_spm()` approach. The ATmega328P-specific port investigation is in [`AVR_BOOT_PORTING_PLAN.md`](./AVR_BOOT_PORTING_PLAN.md), and an isolated upstream source/build baseline now lives in [`./bootloader/avr_boot_port/`](./bootloader/avr_boot_port/). It identifies upstream gaps that must be fixed before use: no pre-flash image-size/CRC validation, no post-write read-back verification, and automatic retry on every reset while `FIRMWARE.BIN` remains on the card. The current Arduino `SD.h` adapter is not proven to fit the 4 KiB boot section. The current `PUP1` image format is custom and is not compatible with upstream `avr_boot`'s plain `FIRMWARE.BIN` format.

## Tests

Run portable host tests from repository root:

```sh
sh prototype/SdAvrBootloader/test/native/run-tests.sh
```

Host tests use mock readers/writers and never program hardware. Passing tests do not validate AVR boot-section placement, flash programming, watchdog behavior, SD library size, or recovery.

## Critical restrictions

**Do not flash this prototype to a board.** Defining `PUPII_BOOTLOADER_LINKED_IN_BOOT_SECTION` does not place code in the boot section. All routines needed during self-programming—including SD/SPI/FAT support, parser, flash writer, and relevant runtime code—must be correctly placed, and the complete image must fit in the selected boot section. The initial bootloader must be installed using ISP; keep ISP recovery available.

## Remaining work

- Add and test a PUP1 image packer in the build workflow.
- Verify all firmware bytes originate from an application image built for the correct flash base and size.
- Add image corruption, truncation, invalid-header, oversize, and trailing-data tests.
- Verify sparse sections and erased gaps in the produced BIN representation.
- Implement a verified reset/jump-to-application path and watchdog handling.
- Build with the actual boot-section linker configuration and prove size/fuse agreement.
- Test on the exact target board with ISP recovery and power-loss tests.

The HEX parser remains in the tree for independent testing and comparison. No physical MCU test is implied by CI.


## Embedded AVR bootloader port

The dedicated ATmega328P bootloader port, its upstream sources and retained licence notices, AVR-GCC Makefile, PUP1 HEX-to-BIN converter, boot-image range checker, and converter tests are now consolidated under `bootloader/avr_boot_port/`. Build from the repository root with:

```sh
make -C prototype/SdAvrBootloader/bootloader/avr_boot_port
python3 prototype/SdAvrBootloader/bootloader/avr_boot_port/check_boot_image.py prototype/SdAvrBootloader/bootloader/avr_boot_port/avr_boot_atmega328p.hex
python3 -m unittest discover -s prototype/SdAvrBootloader/bootloader/avr_boot_port -p 'test_hex_to_bin.py' -v
```

This is a packaging and source-layout consolidation, not hardware certification. Do not flash the prototype until the workflow passes and boot-section layout, fuses, power-interruption behavior, and recovery on a spare MCU have been validated.

## Embedded bootloader and ISP provisioning

The AVR-GCC workflow builds the bootloader HEX, validates its placement, and runs `prototype/avr_boot_port/embed_bootloader.py` to generate `src/EmbeddedBootloader.h`. The generated PROGMEM image spans byte address `0x7000` through the highest populated HEX address, fills gaps with `0xFF`, and records IEEE CRC-32. The library package includes `extras/hex_to_bin.py` for PUP1 application images and `extras/embed_bootloader.py` for regenerating the header. CI rebuilds `Library/SdAvrBootloader.zip` from this directory.

The `examples/InstallSdBootloader` sketch is a standalone ISP-over-SPI provisioning aid for a **spare** ATmega328P. It checks the signature before destructive action, requires typing `FLASH` at 115200 baud, erases the chip, writes and verifies fuses, programs 128-byte pages beginning at byte address `0x7000`, and reads back every image byte. Disconnect D9 and D10 from fan MOSFETs during wiring.

Embedding the bootloader into the Arduino library package simplifies ISP provisioning on a spare chip, but **does not replace physical hardware validation** of boot-section size, linker placement, fuses, clock source, SPI timing, power integrity, and ISP recovery. Do not flash the refrigerator controller until these are verified on a spare chip with recovery equipment available. CI compilation does not certify hardware safety.
