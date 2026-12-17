#!/usr/bin/env python3
"""Convert Intel HEX into a PUP1-wrapped AVR firmware image.

PUP1 layout: magic (4 bytes), payload size (uint32 LE), IEEE CRC-32 (uint32 LE), payload.
Intel HEX gaps are filled with 0xFF and application addresses must remain below 0x7000.
"""
from __future__ import annotations

import argparse
import struct
import zlib
from pathlib import Path

APP_LIMIT = 0x7000  # Exclusive; provisional 4 KiB boot section on a 32 KiB ATmega328P.
PUP1_MAGIC = b"PUP1"
PUP1_HEADER = struct.Struct("<4sII")


def parse_ihex(path: Path) -> bytes:
    memory: dict[int, int] = {}
    upper = 0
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
            raise ValueError(f"line {line_number}: invalid hex data") from exc
        if len(record) < 5 or len(record) != record[0] + 5:
            raise ValueError(f"line {line_number}: invalid record length")
        if sum(record) & 0xFF:
            raise ValueError(f"line {line_number}: checksum mismatch")

        count = record[0]
        offset = (record[1] << 8) | record[2]
        kind = record[3]
        data = record[4:4 + count]

        if kind == 0x00:
            start = upper + offset
            end = start + count
            if end > APP_LIMIT:
                raise ValueError(
                    f"line {line_number}: data address 0x{start:04X}..0x{end - 1:04X} "
                    f"exceeds application limit 0x{APP_LIMIT - 1:04X}"
                )
            for index, value in enumerate(data, start):
                if index in memory:
                    raise ValueError(f"line {line_number}: overlapping data at 0x{index:04X}")
                memory[index] = value
        elif kind == 0x01:
            if count != 0 or offset != 0:
                raise ValueError(f"line {line_number}: malformed EOF record")
            eof_seen = True
        elif kind == 0x02:
            if count != 2 or offset != 0:
                raise ValueError(f"line {line_number}: malformed extended segment address")
            upper = ((data[0] << 8) | data[1]) << 4
        elif kind == 0x04:
            if count != 2 or offset != 0:
                raise ValueError(f"line {line_number}: malformed extended linear address")
            upper = ((data[0] << 8) | data[1]) << 16
        elif kind == 0x03:
            if count != 4 or offset != 0:
                raise ValueError(f"line {line_number}: malformed start segment address")
        elif kind == 0x05:
            if count != 4 or offset != 0:
                raise ValueError(f"line {line_number}: malformed start linear address")
        else:
            raise ValueError(f"line {line_number}: unsupported record type 0x{kind:02X}")

    if not eof_seen:
        raise ValueError("missing EOF record")
    if 0 not in memory or 1 not in memory:
        raise ValueError("application reset vector at address 0 is missing")
    if not memory:
        raise ValueError("HEX contains no application data")

    last = max(memory)
    image = bytearray([0xFF]) * (last + 1)
    for address, value in memory.items():
        image[address] = value
    if not 0 < len(image) <= APP_LIMIT:
        raise ValueError(f"output size {len(image)} is outside 1..{APP_LIMIT} bytes")
    return bytes(image)



def build_pup1(input_hex: Path, output_bin: Path) -> bytes:
    """Build a PUP1 image and return the complete container bytes."""
    payload = parse_ihex(input_hex)
    if not 0 < len(payload) <= APP_LIMIT:
        raise ValueError(f"payload size must be in 1..{APP_LIMIT} bytes")
    crc = zlib.crc32(payload) & 0xFFFFFFFF
    image = PUP1_HEADER.pack(PUP1_MAGIC, len(payload), crc) + payload
    output_bin.write_bytes(image)
    return image


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input_hex", type=Path)
    parser.add_argument("output_bin", type=Path)
    args = parser.parse_args()
    try:
        payload = parse_ihex(args.input_hex)
        if not payload or len(payload) > APP_LIMIT:
            raise ValueError(f"payload size must be in 1..{APP_LIMIT} bytes")
        crc = zlib.crc32(payload) & 0xFFFFFFFF
        args.output_bin.write_bytes(PUP1_HEADER.pack(PUP1_MAGIC, len(payload), crc) + payload)
        print(f"Wrote {args.output_bin}: PUP1 payload={len(payload)} bytes CRC32=0x{crc:08X}")
        return 0
    except (OSError, UnicodeError, ValueError) as exc:
        parser.error(str(exc))
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
