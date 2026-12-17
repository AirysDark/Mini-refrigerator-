#include "FlashWriter.h"
#include <avr/boot.h>
#include <avr/pgmspace.h>
#include <avr/interrupt.h>
#include "BootConfig.h"

static uint8_t pageBuffer[FLASH_PAGE_BYTES];
static uint32_t activePage = 0xFFFFFFFFUL;
static bool writerFailed = false;

static bool commitPage() {
  if (activePage == 0xFFFFFFFFUL) return true;
  if (activePage >= BOOT_SECTION_START) return false;

  uint8_t savedSREG = SREG;
  cli();
  boot_page_erase((uint16_t)activePage);
  boot_spm_busy_wait();

  for (uint16_t offset = 0; offset < FLASH_PAGE_BYTES; offset += 2) {
    const uint16_t word = (uint16_t)pageBuffer[offset] |
                          ((uint16_t)pageBuffer[offset + 1] << 8);
    boot_page_fill((uint16_t)(activePage + offset), word);
  }

  boot_page_write((uint16_t)activePage);
  boot_spm_busy_wait();
  boot_rww_enable();
  SREG = savedSREG;

  for (uint16_t offset = 0; offset < FLASH_PAGE_BYTES; ++offset) {
    if (pgm_read_byte_near((uint16_t)(activePage + offset)) != pageBuffer[offset]) {
      writerFailed = true;
      return false;
    }
  }

  activePage = 0xFFFFFFFFUL;
  return true;
}

void flashWriterBegin() {
  activePage = 0xFFFFFFFFUL;
  writerFailed = false;
  for (uint16_t i = 0; i < FLASH_PAGE_BYTES; ++i) pageBuffer[i] = 0xFF;
}

bool flashWriterWriteByte(uint32_t address, uint8_t value) {
  if (writerFailed || address >= BOOT_SECTION_START || address >= MCU_FLASH_BYTES) {
    writerFailed = true;
    return false;
  }

  const uint32_t page = address & ~((uint32_t)FLASH_PAGE_BYTES - 1UL);
  if (activePage != page) {
    if (!commitPage()) {
      writerFailed = true;
      return false;
    }
    activePage = page;
    for (uint16_t i = 0; i < FLASH_PAGE_BYTES; ++i) pageBuffer[i] = 0xFF;
  }

  pageBuffer[address - activePage] = value;
  return true;
}

bool flashWriterFinish() {
  if (writerFailed) return false;
  return commitPage() && !writerFailed;
}
