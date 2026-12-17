#pragma once
#include <stdint.h>
#if defined(__AVR__)
#include <avr/pgmspace.h>
#else
#ifndef PROGMEM
#define PROGMEM
#endif
#ifndef pgm_read_byte
#define pgm_read_byte(address) (*(const uint8_t *)(address))
#endif
#endif

// Safe placeholder for source checkouts and library ZIPs made outside the
// image-generation workflow. The ISP installer refuses to run with this flag.
#define SD_BOOTLOADER_IMAGE_VALID 0U
static const uint32_t SD_BOOTLOADER_START = 0x7000UL;
static const uint16_t SD_BOOTLOADER_SIZE = 1U;
static const uint32_t SD_BOOTLOADER_CRC32 = 0UL;
static const uint8_t SD_BOOTLOADER_LFUSE = 0xFFU;
static const uint8_t SD_BOOTLOADER_HFUSE = 0xD8U;
static const uint8_t SD_BOOTLOADER_EFUSE = 0xFDU;
static const uint8_t SD_BOOTLOADER_IMAGE[SD_BOOTLOADER_SIZE] PROGMEM = { 0xFFU };
