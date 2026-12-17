# SD updater decisions and hardware inventory

**Status: first hardening changes committed; updater is not ready to flash.** This note separates choices made for the prototype from facts that still require physical confirmation.

## Decisions for the next implementation stage

- Keep all follow-up work isolated from the refrigerator firmware on this branch and in a follow-up pull request.
- Use a dedicated SD bootloader experiment based on the vendored `zevero/avr_boot` baseline, rather than mixing bootloader code into the application sketch.
- Target a 4 KiB boot section at byte address `0x7000` only as a provisional ATmega328P/32 KiB-flash configuration.
- Proposed update entry is a D3-to-GND button held during reset/startup.
- Proposed SD wiring is CS D4 and bit-banged data/clock on D11 (MOSI), D12 (MISO), D13 (SCK). These are proposed pins, not yet confirmed on the physical board.
- The bootloader should accept a plain root-level `FIRMWARE.BIN`; this differs from the separate custom `PUP1` container used by the native prototype.
- The main application and its existing USB flasher must remain unchanged while the SD bootloader is developed and tested on a spare target.
- Do not change fuses or install the bootloader until the exact chip/clock, fuse bytes, programmer/recovery path, image layout and physical pin mapping are confirmed.

## Existing application pin map from repository documentation

The repository's root README documents these current application assignments:

| Pin | Current application function |
|---|---|
| A0 | NTC thermistor divider midpoint |
| D2 | CPU-fan tachometer input |
| D9 | CPU-fan MOSFET driver control |
| D10 | Turbo-fan high-side-switch driver control; HIGH = ON |

The README does not list D3, D4 or D11-D13 as current application assignments. That does not prove they are physically unused by wiring, shields, peripherals or board-specific circuitry. D13 is also the proposed SD clock pin, so it should not simultaneously be treated as a dedicated status LED.

D10 must remain reserved for the turbo-fan control. The bootloader must deliberately set a safe output state early enough to avoid an unintended fan pulse, and hardware biasing must be reviewed because MCU pins are high-impedance during reset.

## Safety gaps still present in the upstream baseline

The hardening branch now adds:
- a D3 active-low startup gate: if D3 is not held low, execution jumps to the application;
- an early software attempt to drive D10/PB2 LOW (turbo fan OFF) and D4 HIGH (SD deselected);
- a file-size check after opening `FIRMWARE.BIN`, rejecting empty files and files larger than `BOOT_ADR` before `doFlash()`.

These changes are not yet build-verified. The upstream baseline still does not validate the complete image with a CRC before the first erase/write, does not perform post-write read-back verification, and retains its retry behaviour while the button is held. The D10 output cannot be guaranteed safe during reset before `main()` runs; suitable external biasing remains a hardware requirement. The file-size check does not establish image correctness or authenticity. The bootloader has limited spare space, so every safeguard must be measured in CI and may require a different architecture.

## Current CI correction

The AVR Makefile size-check recipe now escapes shell variable references as `$flash_bytes` so GNU Make passes `$flash_bytes` to the shell. The previous CI run failed with `test: Illegal number: lash_bytes` despite the compiler reporting 3,644 bytes of text. The corrected recipe still needs a fresh CI result. CI must also validate the generated HEX address range; a successful size report alone does not prove correct boot-section placement.

## Remaining confirmations

1. Exact chip marking, board model and clock source/frequency.
2. Existing LFUSE/HFUSE/EFUSE readback, captured before any fuse write.
3. ISP programmer availability and a tested recovery procedure.
4. Physical availability and wiring of D3, D4 and D11-D13.
5. Confirmation that losing USB serial bootloader uploads is acceptable only after the SD updater is validated; retain the existing USB flasher in the meantime.
6. Compile the actual refrigerator application and prove it fits below `0x7000` with the selected layout.
7. The new converter tests and expanded CI workflow passed; the generated FIRMWARE.BIN was 6,118 bytes, below the 28,672-byte ceiling.
8. Test first on a spare MCU with known-good ISP recovery, including missing/corrupt/oversize image cases and interrupted power.

## No hardware-ready claim

No physical board has been programmed or validated by these repository changes. Do not flash the upstream baseline to the refrigerator controller.
