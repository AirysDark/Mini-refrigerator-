/*-------------------------------------------------------------------------/
/  Stand-alone MMC boot loader  R0.01
/--------------------------------------------------------------------------/
/
/  Copyright (C) 2010, ChaN, all right reserved.
/
/ * This software is a free software and there is NO WARRANTY.
/ * No restriction on use. You can use, modify and redistribute it for
/   personal, non-profit or commercial products UNDER YOUR RESPONSIBILITY.
/ * Redistributions of source code must retain the above copyright notice.
/
/--------------------------------------------------------------------------/
/ Dec 6, 2010  R0.01  First release
/--------------------------------------------------------------------------/
/ This is a stand-alone MMC/SD boot loader for megaAVRs. It requires a 4KB
/ boot section for code, four GPIO pins for MMC/SD as shown in sch.jpg and
/ nothing else. To port the boot loader into your project, follow the
/ instruction sdescribed below.
/
/ 1. Setup the hardware. Attach a memory card socket to the any GPIO port
/    where you like. Select boot size at least 4KB for the boot loader with
/    BOOTSZ fuses and enable boot loader with BOOTRST fuse.
/
/ 2. Setup the software. Change the four port definitions in the asmfunc.S.
/    Change MCU_TARGET, BOOT_ADR and MCU_FREQ in the Makefile. The BOOT_ADR
/    is a BYTE address of boot section in the flash. Build the boot loader
/    and write it to the device with a programmer.
/
/ 3. Build the application program and output it in binary form instead of
/    hex format. Rename the file "app.bin" and put it into the memory card.
/
/ 4. Insert the card and turn the target power on. When the boot loader found
/    the application file, the file is written into the flash memory prior to
/    start the application program. On-board LED lights (if exist) during
/    the flash programming operation.
/
/-------------------------------------------------------------------------*/

const char filename[13] ="FIRMWARE.BIN\0"; 	// EDIT FILENAME HERE
#include <avr/wdt.h> //Watchdog
#include <stdint.h>
// The following code is recommended in http://avr-libc.nongnu.org/user-manual/group__avr__watchdog.html but is disabled for now because avr_boot doesn't currently do anything with mcusr_mirror so for now we will only reset MCUSR and disable WDT.
//uint8_t mcusr_mirror __attribute__ ((section (".noinit")));void get_mcusr(void) __attribute__((naked)) __attribute__((section(".init3")));void get_mcusr(void){mcusr_mirror = MCUSR;MCUSR = 0;wdt_disable();}
void disable_watchdog(void) __attribute__((naked)) __attribute__((section(".init3")));
void disable_watchdog(void)
{
#if defined(MCUCSR)
	MCUCSR = ~(_BV(WDRF));	//Some MCUs require the watchdog reset flag to be cleared before WDT can be disabled. & operation is skipped to spare few bytes as bits in MCUSR can only be cleared.
#else
	MCUSR = ~(_BV(WDRF));	//Some MCUs require the watchdog reset flag to be cleared before WDT can be disabled. & operation is skipped to spare few bytes as bits in MCUSR can only be cleared.
#endif
	wdt_disable();	//immediately disable watchdog in case it was running in the application to avoid perpetual reset loop
}
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <util/delay.h>
#include <string.h>
#include "pff/src/pff.h"


#if BOOT_ADR > 0xFFFF
  #define PGM_READ_BYTE(x) pgm_read_byte_far(x)
#else
  #define PGM_READ_BYTE(x) pgm_read_byte(x)
#endif

#if USE_UART
  #include "uart/uart.h"
#endif

#if USE_LED
void init_leds();
void led_power_on();
void led_power_off();
void led_power_toggle();
void led_write_on();
void led_write_off();
void led_write_toggle();
#endif
void flash_erase (DWORD);		/* Erase a flash page (asmfunc.S) */
void flash_write (DWORD, const BYTE*);	/* Program a flash page (asmfunc.S) */


FATFS Fatfs;					// Petit-FatFs work area 
BYTE Buff[SPM_PAGESIZE];	        	// Page data buffer 



static uint8_t pagecmp(const DWORD fa, uint8_t buff[SPM_PAGESIZE])
{
	UINT i;
	uint8_t b_flash,b_buff;
	for (i = 0; i < SPM_PAGESIZE; i++) {
                b_flash = PGM_READ_BYTE(fa+i);
                b_buff = buff[i];
		if ( b_flash != b_buff) {
			#if USE_UART  //output first difference
			  UART_puthex32(fa);UART_puts(PSTR(":"));
			  UART_puthex(b_flash);UART_puts(PSTR(" "));
			  UART_puthex(b_buff); UART_newline();
			#endif
			return 1;
		}
	}
	#if USE_UART  //output first difference
		UART_puthex32(fa);UART_puts(PSTR(":"));
		UART_puts(PSTR("="));UART_newline();
	#endif
	return 0;
}


#define PUP1_HEADER_SIZE 12U
#define PUP1_MAX_PAYLOAD 0x7000UL

/* Reserve the final two EEPROM bytes for an application-valid marker. */
#define APP_VALID_EE_ADDR ((uint16_t *)(E2END - 1U))
#define APP_VALID_MAGIC   0xA55AU

static uint32_t read_le32(const BYTE *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Raw reflected IEEE CRC-32 state; caller applies initial/final XOR. */
static uint32_t crc32_update(uint32_t crc, const BYTE *data, UINT len)
{
    UINT i;
    uint8_t bit;
    for (i = 0; i < len; i++) {
        crc ^= data[i];
        for (bit = 0; bit < 8; bit++) {
            crc = (crc & 1U) ? ((crc >> 1) ^ 0xEDB88320UL) : (crc >> 1);
        }
    }
    return crc;
}

/* Keep active-high fan/MOSFET controls low if an update fails after erase. */
static void updater_safe_halt(void)
{
    DDRB |= _BV(DDB1) | _BV(DDB2);
    PORTB &= (uint8_t)~(_BV(PORTB1) | _BV(PORTB2));
    for (;;) { }
}

/*
 * Validate the complete PUP1 payload before the first Flash erase, then
 * program and verify each page. Returns zero only for a pre-erase rejection.
 * A failure after programming starts halts instead of jumping to the app.
 */
uint8_t doFlash(void)
{
    BYTE header[PUP1_HEADER_SIZE];
    uint32_t raw_payload_size;
    uint16_t payload_size;
    uint16_t remaining;
    uint16_t fa;
    UINT br;
    UINT chunk;
    uint32_t expected_crc;
    uint32_t crc;
#if USE_LED
    uint8_t i;
#endif

    if (Fatfs.fsize < PUP1_HEADER_SIZE) return 0;
    if (pf_read(header, PUP1_HEADER_SIZE, &br) != FR_OK || br != PUP1_HEADER_SIZE) return 0;
    if (header[0] != 'P' || header[1] != 'U' ||
        header[2] != 'P' || header[3] != '1') return 0;

    raw_payload_size = read_le32(&header[4]);
    expected_crc = read_le32(&header[8]);
    if (raw_payload_size == 0 || raw_payload_size > PUP1_MAX_PAYLOAD) return 0;
    payload_size = (uint16_t)raw_payload_size;
    if (Fatfs.fsize != (DWORD)PUP1_HEADER_SIZE + raw_payload_size) return 0;

    /* Pass 1: stream and validate every payload byte before touching Flash. */
    /* File position is already at byte 12 after reading the PUP1 header. */
    remaining = payload_size;
    crc = 0xFFFFFFFFUL;
    while (remaining != 0) {
        chunk = remaining > SPM_PAGESIZE ? SPM_PAGESIZE : (UINT)remaining;
        if (pf_read(Buff, chunk, &br) != FR_OK || br != chunk) return 0;
        crc = crc32_update(crc, Buff, chunk);
        remaining -= chunk;
    }
    crc ^= 0xFFFFFFFFUL;
    if (crc != expected_crc) return 0;

    /* Pass 2: reopen the same file and skip the header without pf_lseek().
       This avoids linking Petit FatFs's larger cluster-walking seek routine. */
    if (pf_open(filename) != FR_OK) return 0;
    if (pf_read(header, PUP1_HEADER_SIZE, &br) != FR_OK || br != PUP1_HEADER_SIZE) return 0;

    /* Mark the app invalid before any Flash page can be erased. */
    eeprom_busy_wait();
    eeprom_update_word(APP_VALID_EE_ADDR, 0xFFFFU);
    eeprom_busy_wait();
#if USE_LED
    for (i = 0; i < 50; i++) { led_write_toggle(); _delay_ms(100); }
#endif
    remaining = payload_size;
    for (fa = 0; remaining != 0; fa = (uint16_t)(fa + SPM_PAGESIZE)) {
        memset(Buff, 0xFF, SPM_PAGESIZE);
        chunk = remaining > SPM_PAGESIZE ? SPM_PAGESIZE : (UINT)remaining;
        if (pf_read(Buff, chunk, &br) != FR_OK || br != chunk) updater_safe_halt();

        if (pagecmp(fa, Buff)) {
#if USE_LED
            led_write_off();
            led_power_on();
#endif
            flash_erase(fa);
            flash_write(fa, Buff);
            /* Verify the bytes from Flash after the write, not before it. */
            if (pagecmp(fa, Buff)) updater_safe_halt();
        }
        remaining -= chunk;
    }
    /* Commit validity only after every required page has been verified. */
    eeprom_busy_wait();
    eeprom_update_word(APP_VALID_EE_ADDR, APP_VALID_MAGIC);
    eeprom_busy_wait();
    return 1;
}

void checkFile() {
        uint8_t fresult;

	fresult = pf_mount(&Fatfs);	/* Initialize file system */

	if (fresult != FR_OK) { /* File System could not be mounted */
	  #if USE_UART
		UART_puts(PSTR("File not mounted"));
		UART_newline();
	  #endif
		
          #if USE_LED
	    uint8_t i;
            led_write_on();
            for(i=0;i<2*fresult;i++) { led_power_toggle();_delay_ms(500);}//Give error number while Write led is on
            led_write_off();
          #endif
          return;
	}
/*
	
    WORD flashver = eeprom_read_word((const uint16_t *)E2END - 1);
	if (flashver > 999) {
		flashver = 0;
	}
	BYTE y, tmp;
	WORD x;
	BYTE found = 0;
	
	for (x = flashver+10; x > flashver; x--) {
		y = x / 100;
		filename[5] = y + 0x30;
		tmp = x % 100;

		y = tmp / 10;
		filename[6] = y + 0x30;
		tmp = x % 10;

		filename[7] = tmp + 0x30;

		if (pf_open(filename) == FR_OK) { // File opens normally	
			found = 1;
			doProgram();
		}
		led_power_toggle();
	}
        
	if (found == 0) {*/

        fresult = pf_open(filename);

	if (fresult != FR_OK) { /* File could not be opened */
		
	  #if USE_UART
		UART_puts(PSTR("File not open"));
		UART_newline();
	  #endif
          #if USE_LED
	    uint8_t i;
            led_power_on();
            for(i=0;i<2*fresult;i++) { led_write_toggle();_delay_ms(500);}//Give error number while Power led is on
            led_power_off();
          #endif
          return;
	}

        if (!doFlash()) {
#if USE_UART
          UART_puts(PSTR("Invalid PUP1 image; Flash unchanged"));
          UART_newline();
#endif
          return;
        }

	#if USE_LED
          led_write_off();
          led_power_off();
          _delay_ms(2000);
	  uint8_t i;
          for(i=0;i<40;i++) { led_power_toggle();_delay_ms(50);}//SUCCESS FLASH WILDLY for 2 secs
        #endif

}






int main (void)
{
        /* D10/PB2 is an active-high fan driver: force it low as early as
           software can. External biasing is needed before this code runs. */
        DDRB |= _BV(DDB2);
        PORTB &= (uint8_t)~_BV(PORTB2);

        /* Keep active-low SD chip select inactive before mounting. */
        DDRD |= _BV(DDD4);
        PORTD |= _BV(PORTD4);

        /* Hold D3 to GND during reset to request an SD update. */
        DDRD &= (uint8_t)~_BV(DDD3);
        PORTD |= _BV(PORTD3);
        _delay_us(50);
        if (PIND & _BV(PIND3)) {
          if (eeprom_read_word(APP_VALID_EE_ADDR) == APP_VALID_MAGIC &&
              pgm_read_word(0) != 0xFFFF) {
            ((void(*)(void))0)();
          }
          updater_safe_halt();
        }

#if USE_LED
        init_leds();
#endif
#if USE_UART
        UART_init();
        UART_puts(PSTR("AVR_BOOT"));
        UART_newline();
#endif
        /* One update attempt; don't retry forever if the file is absent or invalid. */
        checkFile();

        /* Wait for release before handing off to the application. */
        while (!(PIND & _BV(PIND3))) {
          _delay_ms(10);
        }

        if (eeprom_read_word(APP_VALID_EE_ADDR) == APP_VALID_MAGIC &&
            pgm_read_word(0) != 0xFFFF) {
          ((void(*)(void))0)();
        }
        updater_safe_halt();
}
