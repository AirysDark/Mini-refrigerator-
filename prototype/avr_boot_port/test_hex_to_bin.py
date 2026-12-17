#!/usr/bin/env python3
import struct
import tempfile
import unittest
import zlib
from pathlib import Path

from hex_to_bin import PUP1_HEADER, PUP1_MAGIC, build_pup1, parse_ihex


def record(address: int, kind: int, data: bytes = b"") -> str:
    payload = bytes([len(data), (address >> 8) & 0xFF, address & 0xFF, kind]) + data
    checksum = (-sum(payload)) & 0xFF
    return ":" + (payload + bytes([checksum])).hex().upper()


class HexToBinTests(unittest.TestCase):
    def parse_text(self, text: str) -> bytes:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "input.hex"
            path.write_text(text, encoding="ascii")
            return parse_ihex(path)

    def test_pup1_header_and_crc_are_little_endian(self):
        text = "\\n".join([
            record(0, 0, bytes([0x0C, 0x94, 0x34, 0x12])),
            record(0, 1),
        ])
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "input.hex"
            target = Path(directory) / "FIRMWARE.BIN"
            source.write_text(text, encoding="ascii")
            build_pup1(source, target)
            image = target.read_bytes()
        magic, size, crc = PUP1_HEADER.unpack(image[:PUP1_HEADER.size])
        payload = image[PUP1_HEADER.size:]
        self.assertEqual(magic, PUP1_MAGIC)
        self.assertEqual(size, len(payload))
        self.assertEqual(payload, bytes([0x0C, 0x94, 0x34, 0x12]))
        self.assertEqual(crc, zlib.crc32(payload) & 0xFFFFFFFF)

    def test_pup1_rejects_missing_reset_vector(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "input.hex"
            target = Path(directory) / "FIRMWARE.BIN"
            source.write_text(record(4, 0, bytes([0x01, 0x02])) + "\\n" + record(0, 1), encoding="ascii")
            with self.assertRaisesRegex(ValueError, "reset vector"):
                build_pup1(source, target)

    def test_gaps_are_filled_with_erased_flash_value(self):
        text = "\n".join([
            record(0, 0, bytes([0x0C, 0x94])),
            record(8, 0, bytes([0xAA, 0x55])),
            record(0, 1),
        ])
        self.assertEqual(self.parse_text(text), bytes([0x0C, 0x94, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xAA, 0x55]))

    def test_start_linear_metadata_is_accepted(self):
        text = "\n".join([
            record(0, 0, bytes([0x01, 0x02])),
            record(0, 5, bytes([0, 0, 0, 0])),
            record(0, 1),
        ])
        self.assertEqual(self.parse_text(text), bytes([1, 2]))

    def test_data_crossing_application_limit_is_rejected(self):
        text = "\n".join([
            record(0, 0, bytes([0x01, 0x02])),
            record(0, 4, bytes([0, 1])),
            record(0, 0, bytes([0xAA])),
            record(0, 1),
        ])
        with self.assertRaisesRegex(ValueError, "exceeds application limit"):
            self.parse_text(text)

    def test_bad_checksum_is_rejected(self):
        line = record(0, 0, bytes([0x01, 0x02]))
        text = line[:-2] + "00\n" + record(0, 1)
        with self.assertRaisesRegex(ValueError, "checksum mismatch"):
            self.parse_text(text)

    def test_missing_reset_vector_is_rejected(self):
        text = "\n".join([record(4, 0, bytes([0x01, 0x02])), record(0, 1)])
        with self.assertRaisesRegex(ValueError, "reset vector"):
            self.parse_text(text)

    def test_missing_eof_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "missing EOF"):
            self.parse_text(record(0, 0, bytes([0x01, 0x02])))


if __name__ == "__main__":
    unittest.main()
