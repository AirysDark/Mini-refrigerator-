#include "FlashWriter.h"
#include <avr/boot.h>
#include <avr/pgmspace.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include "BootConfig.h"

#if !defined(__AVR_ATmega328P__)
#error "This prototype currently targets the ATmega328P only."
#endif

static_assert(SPM_PAGESIZE == FLASH_PAGE_BYTES,
              "BootConfig flash page size must match the MCU's SPM_PAGESIZE.");

static uint8_t pageBuffer[SPM_PAGESIZE];
static uint32_t activePage = 0xFFFFFFFFUL;
static bool writerFailed = false;

static bool commitPage() {
  if (activePage == 0xFFFFFFFFUL) return true;
  if ((activePage % SPM_PAGESIZE) != 0 ||
      activePage >= BOOT_SECTION_START ||
      activePage + SPM_PAGESIZE > BOOT_SECTION_START) {
    return false;
  }

  // avr-libc boot macros do not disable global interrupts automatically.
  // Save/restore SREG so the caller's interrupt state is preserved.
  const uint8_t savedSREG = SREG;
  cli();
  eeprom_busy_wait();
  boot_spm_busy_wait();
  boot_page_erase((uint16_t)activePage);
  boot_spm_busy_wait();

  for (uint16_t offset = 0; offset < SPM_PAGESIZE; offset += 2) {
    // AVR flash page buffer takes one little-endian word at each byte address.
    const uint16_t word = (uint16_t)pageBuffer[offset] |
                          ((uint16_t)pageBuffer[offset + 1] << 8);
    boot_page_fill((uint16_t)(activePage + offset), word);
  }

  boot_spm_busy_wait();
  boot_page_write((uint16_t)activePage);
  boot_spm_busy_wait();
  boot_rww_enable();
  SREG = savedSREG;

  for (uint16_t offset = 0; offset < SPM_PAGESIZE; ++offset) {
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
  for (uint16_t i = 0; i < SPM_PAGESIZE; ++i) pageBuffer[i] = 0xFF;
}

bool flashWriterWriteByte(uint32_t address, uint8_t value) {
  if (writerFailed || address >= BOOT_SECTION_START ||
      address >= MCU_FLASH_BYTES) {
    writerFailed = true;
    return false;
  }

  const uint32_t page = address & ~((uint32_t)SPM_PAGESIZE - 1UL);
  if (activePage != page) {
    if (!commitPage()) {
      writerFailed = true;
      return false;
    }
    activePage = page;
    for (uint16_t i = 0; i < SPM_PAGESIZE; ++i) pageBuffer[i] = 0xFF;
  }

  pageBuffer[address - activePage] = value;
  return true;
}

bool flashWriterFinish() {
  if (writerFailed) return false;
  return commitPage() && !writerFailed;
}
