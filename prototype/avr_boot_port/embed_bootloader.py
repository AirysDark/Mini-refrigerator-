#!/usr/bin/env python3
"""Generate fail-closed PROGMEM boot image header from Intel HEX."""
import importlib.util, sys, zlib
from pathlib import Path
START, END = 0x7000, 0x8000

def main():
 try:
  here=Path(__file__).resolve().parent
  candidates=[here/"avr_boot_atmega328p.hex",here/"avr_boot_port"/"avr_boot_atmega328p.hex",here.parent/"SdAvrBootloader"/"bootloader"/"avr_boot_port"/"avr_boot_atmega328p.hex",here.parent/"bootloader"/"avr_boot_port"/"avr_boot_atmega328p.hex",here.parent.parent/"bootloader"/"avr_boot_port"/"avr_boot_atmega328p.hex"]
  checks=[here/"check_boot_image.py",here/"avr_boot_port"/"check_boot_image.py",here.parent/"SdAvrBootloader"/"bootloader"/"avr_boot_port"/"check_boot_image.py",here.parent/"bootloader"/"avr_boot_port"/"check_boot_image.py",here.parent.parent/"bootloader"/"avr_boot_port"/"check_boot_image.py"]
  hp=next((p for p in candidates if p.is_file()),candidates[0]); cp=next((p for p in checks if p.is_file()),None)
  root=next((p for p in here.parents if (p/"prototype"/"SdAvrBootloader"/"src").is_dir()),None)
  if root is None or cp is None or not hp.is_file(): raise ValueError("cannot locate boot HEX, shared range checker, or library src")
  spec=importlib.util.spec_from_file_location("check_boot_image",cp)
  if not spec or not spec.loader: raise ValueError("cannot load shared range checker")
  checker=importlib.util.module_from_spec(spec); spec.loader.exec_module(checker)
  addresses=checker.parse_hex(hp)
  if not addresses: raise ValueError("empty HEX image")
  if min(addresses)<START or max(addresses)>=END: raise ValueError("HEX contains address outside 0x7000..0x7FFF")
  span=max(addresses)-START+1
  if not 0<span<=4096: raise ValueError(f"image span {span} exceeds 4096 bytes")
  mem={}; upper=0; eof=False
  for n,raw in enumerate(hp.read_text(encoding="ascii").splitlines(),1):
   line=raw.strip()
   if not line: continue
   if eof or not line.startswith(":"): raise ValueError(f"line {n}: record after EOF or missing colon")
   rec=bytes.fromhex(line[1:])
   if len(rec)<5 or len(rec)!=rec[0]+5 or sum(rec)&255: raise ValueError(f"line {n}: invalid length/checksum")
   count,off,kind=rec[0],int.from_bytes(rec[1:3],"big"),rec[3]; data=rec[4:4+count]
   if kind==0:
    for a,v in enumerate(data,upper+off):
     if a in mem: raise ValueError(f"line {n}: overlapping data at 0x{a:04X}")
     mem[a]=v
   elif kind==1:
    if count or off: raise ValueError(f"line {n}: malformed EOF")
    eof=True
   elif kind==2:
    if count!=2 or off: raise ValueError(f"line {n}: malformed segment address")
    upper=int.from_bytes(data,"big")<<4
   elif kind==4:
    if count!=2 or off: raise ValueError(f"line {n}: malformed linear address")
    upper=int.from_bytes(data,"big")<<16
   elif kind in (3,5):
    if count!=4 or off: raise ValueError(f"line {n}: malformed start address")
   else: raise ValueError(f"line {n}: unsupported record type")
  if not eof or not mem: raise ValueError("missing EOF or empty HEX")
  if any(a<START or a>=END for a in mem): raise ValueError("data outside boot section")
  image=bytearray([255])*span
  for a,v in mem.items(): image[a-START]=v
  crc=zlib.crc32(image)&0xffffffff
  out=["#pragma once","#include <stdint.h>","#if defined(__AVR__)","#include <avr/pgmspace.h>","#else","#ifndef PROGMEM","#define PROGMEM","#endif","#ifndef pgm_read_byte","#define pgm_read_byte(address) (*(const uint8_t *)(address))","#endif","#endif","",
  "// GENERATED; experimental image. Validate on a spare MCU.",
  "#define SD_BOOTLOADER_IMAGE_VALID 1U","static const uint32_t SD_BOOTLOADER_START = 0x7000UL;",f"static const uint16_t SD_BOOTLOADER_SIZE = {len(image)}U;",f"static const uint32_t SD_BOOTLOADER_CRC32 = 0x{crc:08X}UL;",
  "static const uint8_t SD_BOOTLOADER_LFUSE = 0xFFU;","static const uint8_t SD_BOOTLOADER_HFUSE = 0xD8U;","static const uint8_t SD_BOOTLOADER_EFUSE = 0xFDU;","",
  "const uint8_t SD_BOOTLOADER_IMAGE[SD_BOOTLOADER_SIZE] PROGMEM = {"]
  for i in range(0,len(image),12): out.append("  "+", ".join(f"0x{x:02X}" for x in image[i:i+12])+",")
  out += ["};",""]
  dest=root/"prototype/SdAvrBootloader/src/EmbeddedBootloader.h"; dest.write_text("\n".join(out),encoding="ascii")
  print(f"Generated {dest}: {len(image)} bytes CRC32=0x{crc:08X}"); return 0
 except (OSError,UnicodeError,ValueError,ImportError) as e:
  print(f"embed_bootloader failed closed: {e}",file=sys.stderr); return 1
if __name__=="__main__": raise SystemExit(main())
