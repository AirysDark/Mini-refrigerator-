#!/usr/bin/env python3
"""Fail closed if the generated AVR boot HEX escapes the configured boot section."""

import sys
from pathlib import Path

BOOT_START = 0x7000
BOOT_END_EXCLUSIVE = 0x8000


def parse_hex(path: Path) -> list[int]:
    upper = 0
    addresses: list[int] = []
    eof_seen = False

    for line_number, raw in enumerate(path.read_text(encoding="ascii").splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        if eof_seen:
            raise ValueError(f"line {line_number}: record found after EOF")
        if not line.startswith(":"):
            raise ValueError(f"line {line_number}: missing ':'")
        try:
            record = bytes.fromhex(line[1:])
        except ValueError as exc:
            raise ValueError(f"line {line_number}: invalid hex record") from exc
        if len(record) < 5 or len(record) != record[0] + 5:
            raise ValueError(f"line {line_number}: invalid record length")
        if sum(record) & 0xFF:
            raise ValueError(f"line {line_number}: checksum mismatch")

        count = record[0]
        address = (record[1] << 8) | record[2]
        kind = record[3]
        data = record[4:4 + count]

        if kind == 0x00:
            base = upper + address
            addresses.extend(range(base, base + count))
        elif kind == 0x01:
            if count != 0:
                raise ValueError(f"line {line_number}: malformed EOF")
            eof_seen = True
        elif kind == 0x04:
            if count != 2:
                raise ValueError(f"line {line_number}: malformed extended linear address")
            upper = ((data[0] << 8) | data[1]) << 16
        elif kind == 0x02:
            if count != 2:
                raise ValueError(f"line {line_number}: malformed extended segment address")
            upper = ((data[0] << 8) | data[1]) << 4
        elif kind == 0x03:
            if count != 4:
                raise ValueError(f"line {line_number}: malformed start segment address")
            # Execution-start metadata does not contribute to the flashed address range.
            pass
        elif kind == 0x05:
            if count != 4:
                raise ValueError(f"line {line_number}: malformed start linear address")
            # Execution-start metadata does not contribute to the flashed address range.
            pass
        else:
            raise ValueError(f"line {line_number}: unsupported record type 0x{kind:02x}")

    if not eof_seen:
        raise ValueError("missing EOF record")
    if not addresses:
        raise ValueError("HEX contains no application data")
    return addresses


def main() -> int:
    if len(sys.argv) != 2:
        print(f"usage: {sys.argv[0]} path/to/boot.hex", file=sys.stderr)
        return 2
    try:
        addresses = parse_hex(Path(sys.argv[1]))
        low, high = min(addresses), max(addresses)
        if low < BOOT_START or high >= BOOT_END_EXCLUSIVE:
            raise ValueError(
                f"HEX address range 0x{low:04X}..0x{high:04X} escapes "
                f"boot section 0x{BOOT_START:04X}..0x{BOOT_END_EXCLUSIVE - 1:04X}"
            )
        span = high - low + 1
        if span > BOOT_END_EXCLUSIVE - BOOT_START:
            raise ValueError(f"image span {span} exceeds 4096-byte boot section")
        print(
            f"HEX address check passed: 0x{low:04X}..0x{high:04X} "
            f"({len(set(addresses))} data bytes; span {span} bytes)"
        )
        print("This checks only HEX placement, not fuse settings or hardware safety.")
        return 0
    except (OSError, ValueError) as exc:
        print(f"boot HEX check failed: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
