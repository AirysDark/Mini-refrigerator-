# Isolated upstream avr_boot baseline port for this controller.
# Values are assumptions for a 16 MHz ATmega328P with SD CS on Arduino D4.
# This target is for size/build investigation only; it is not hardware-ready.

MCU_TARGET    = atmega328p
BOOT_ADR      = 0x7000
F_CPU         = 16000000
SD_CS_PORT    = PORTD
SD_CS_DDR     = DDRD
SD_CS_BIT     = 4
USE_LED       = 0
USE_UART      = 0

CSRC          = upstream/main.c upstream/pff/src/pff.c upstream/diskio.c
TARGET        = avr_boot_atmega328p
ASRC          = upstream/asmfunc.S
OPTIMIZE      = -Os -flto -mrelax -mcall-prologues -ffunction-sections -fdata-sections
DEFS          = -DBOOT_ADR=$(BOOT_ADR) -DF_CPU=$(F_CPU) -DUSE_LED=$(USE_LED) -DUSE_UART=$(USE_UART) -DSD_CS_PORT=$(SD_CS_PORT) -DSD_CS_DDR=$(SD_CS_DDR) -DSD_CS_BIT=$(SD_CS_BIT)
DEBUG         = dwarf-2
ASFLAGS       = -Wa,-adhlns=$(<:.S=.lst),-gstabs $(DEFS)
ALL_ASFLAGS   = -mmcu=$(MCU_TARGET) -Iupstream -x assembler-with-cpp $(ASFLAGS)
CFLAGS        = -g$(DEBUG) -Wall $(OPTIMIZE) $(ADDED_CFLAGS) -mmcu=$(MCU_TARGET) -std=c99 $(DEFS) -Iupstream
LDFLAGS       = -Os -flto -Wl,--relax -Wl,-Map,$(TARGET).map -Wl,--gc-sections -Wl,--section-start,.text=$(BOOT_ADR)
OBJ           = $(CSRC:.c=.o) $(ASRC:.S=.o)

CC            = avr-gcc
OBJCOPY       = avr-objcopy
OBJDUMP       = avr-objdump
SIZE          = avr-size

.PHONY: all clean size
all: clean $(TARGET).elf $(TARGET).hex size

$(TARGET).elf: $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.S
	$(CC) -c $(ALL_ASFLAGS) $< -o $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -j .text -j .data -O ihex $< $@

size: $(TARGET).elf
	$(SIZE) --mcu=$(MCU_TARGET) $<
	@flash_bytes=$$($(SIZE) --mcu=$(MCU_TARGET) $< | awk 'NR == 2 { print $$1 + $$2 }'); \
	  test -n "$$flash_bytes" || { echo "Could not parse AVR flash size" >&2; exit 1; }; \
	  echo "Flash usage (text + data): $$flash_bytes / 4096 bytes"; \
	  test "$$flash_bytes" -le 4096 || { echo "Bootloader exceeds 4 KiB boot section" >&2; exit 1; }
	@echo "Check $(TARGET).map and HEX address range; size output alone is not a placement proof."

clean:
	rm -f $(OBJ) $(TARGET).elf $(TARGET).hex $(TARGET).map
	rm -f upstream/*.lst
