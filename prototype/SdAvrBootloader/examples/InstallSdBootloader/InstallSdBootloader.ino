#include <Arduino.h>
#include <SPI.h>
#include <string.h>
#include <EmbeddedBootloader.h>

// EXPERIMENTAL: provision a SPARE ATmega328P only.
static const uint8_t TARGET_RESET=10;
static const uint16_t PAGE_BYTES=128, BOOT_START_WORD=0x3800; // byte address 0x7000
static uint8_t xfer(uint8_t a,uint8_t b,uint8_t c,uint8_t d){SPI.transfer(a);SPI.transfer(b);SPI.transfer(c);return SPI.transfer(d);}
// AVR ISP programming-enable response is returned during the third transfer.
static uint8_t enableResponse(){SPI.transfer(0xAC);SPI.transfer(0x53);uint8_t echo=SPI.transfer(0x00);SPI.transfer(0x00);return echo;}
static void warnUser(){
 Serial.println(F("\n!!! EXPERIMENTAL ISP PROGRAMMER !!!"));
 Serial.println(F("EXPERIMENTAL — Hardware validation still required. Do not flash the refrigerator controller until boot-section size, linker placement, fuses, and ISP recovery have been verified on a spare ATmega328P. Disconnect D9 and D10 from fan MOSFETs."));
 Serial.println(F("This operation erases flash and writes fuses. Use a spare chip and keep ISP recovery connected."));
}
static bool enterISP(){
 for(uint8_t i=0;i<3;i++){
  digitalWrite(TARGET_RESET,HIGH);delay(20);
  SPI.endTransaction();
  digitalWrite(SCK,LOW);
  SPI.beginTransaction(SPISettings(125000,MSBFIRST,SPI_MODE0));
  digitalWrite(TARGET_RESET,LOW);delay(30);
  if(enableResponse()==0x53)return true;
 }
 return false;
}
static uint8_t signature(uint8_t i){SPI.transfer(0x30);SPI.transfer(0);SPI.transfer(i);return SPI.transfer(0);}
static uint8_t readLF(){return xfer(0x50,0,0,0);}
static uint8_t readHF(){return xfer(0x58,0x08,0,0);}
static uint8_t readEF(){return xfer(0x50,0x08,0,0);}
static void writeFuse(uint8_t op,uint8_t v){xfer(0xAC,op,0,v);delay(10);}
static bool confirmFlash(){
 Serial.println(F("Type FLASH (uppercase) then Enter within 30 seconds:"));
 char s[8]={0};uint8_t n=0;uint32_t start=millis();
 while(millis()-start<30000UL){while(Serial.available()){char c=Serial.read();if(c=='\r'||c=='\n'){if(n==5&&!strcmp(s,"FLASH"))return true;n=0;memset(s,0,sizeof(s));}else if(n<sizeof(s)-1)s[n++]=c;else{n=0;memset(s,0,sizeof(s));}}}
 return false;
}
static uint8_t imageByte(uint16_t i){return pgm_read_byte(&SD_BOOTLOADER_IMAGE[i]);}
static void loadByte(uint16_t w,uint8_t v,bool high){SPI.transfer(high?0x48:0x40);SPI.transfer(w>>8);SPI.transfer(w);SPI.transfer(v);}
static void writePage(uint16_t w){xfer(0x4C,w>>8,w,0);delay(10);}
static uint8_t readFlash(uint16_t w,bool high){SPI.transfer(high?0x28:0x20);SPI.transfer(w>>8);SPI.transfer(w);return SPI.transfer(0);}
static void programImage(){
 uint16_t pages=(SD_BOOTLOADER_SIZE+PAGE_BYTES-1)/PAGE_BYTES;
 for(uint16_t p=0;p<pages;p++){uint16_t off=p*PAGE_BYTES,w=BOOT_START_WORD+off/2;
  for(uint16_t j=0;j<PAGE_BYTES;j+=2){uint16_t i=off+j;uint8_t lo=i<SD_BOOTLOADER_SIZE?imageByte(i):0xFF;uint8_t hi=i+1<SD_BOOTLOADER_SIZE?imageByte(i+1):0xFF;loadByte(w+j/2,lo,false);loadByte(w+j/2,hi,true);}
  writePage(w);Serial.print(F("Programmed page "));Serial.println(p+1);
 }
}
static bool verifyImage(){for(uint16_t i=0;i<SD_BOOTLOADER_SIZE;i++){uint16_t a=SD_BOOTLOADER_START+i;uint8_t got=readFlash(a>>1,(a&1)!=0);if(got!=imageByte(i)){Serial.print(F("VERIFY FAIL at byte 0x"));Serial.println(a,HEX);return false;}}return true;}
void setup(){
 pinMode(TARGET_RESET,OUTPUT);digitalWrite(TARGET_RESET,HIGH);pinMode(SS,OUTPUT);digitalWrite(SS,HIGH);
 Serial.begin(115200);uint32_t t=millis();while(!Serial&&millis()-t<4000UL){}
 warnUser();
 if(!SD_BOOTLOADER_IMAGE_VALID || SD_BOOTLOADER_SIZE==0 || SD_BOOTLOADER_SIZE>4096){Serial.println(F("ABORT: no validated generated boot image is embedded; target unchanged."));return;}
 Serial.print(F("Image size: "));Serial.println(SD_BOOTLOADER_SIZE);Serial.print(F("Image CRC32: 0x"));Serial.println(SD_BOOTLOADER_CRC32,HEX);
 SPI.begin();SPI.beginTransaction(SPISettings(125000,MSBFIRST,SPI_MODE0));
 if(!enterISP()){Serial.println(F("ABORT: ISP enable failed; no erase/fuse writes."));SPI.endTransaction();return;}
 uint8_t a=signature(0),b=signature(1),c=signature(2);Serial.print(F("Signature: "));Serial.print(a,HEX);Serial.print(' ');Serial.print(b,HEX);Serial.print(' ');Serial.println(c,HEX);
 if(a!=0x1E||b!=0x95||c!=0x0F){Serial.println(F("ABORT: signature mismatch; target unchanged."));SPI.endTransaction();return;}
 if(!confirmFlash()){Serial.println(F("ABORT: exact confirmation absent; target unchanged."));SPI.endTransaction();return;}
 Serial.println(F("Confirmed. Erasing chip."));xfer(0xAC,0x80,0,0);delay(30);
 if(!enterISP()){Serial.println(F("FATAL: failed to re-enter ISP after chip erase."));SPI.endTransaction();return;}
 writeFuse(0xA0,0xFF);writeFuse(0xA8,0xD8);writeFuse(0xA4,0xFD);
 uint8_t l=readLF(),h=readHF(),e=readEF();Serial.print(F("Fuse readback LF/HF/EF: "));Serial.print(l,HEX);Serial.print(' ');Serial.print(h,HEX);Serial.print(' ');Serial.println(e,HEX);
 if(l!=0xFF||h!=0xD8||e!=0xFD){Serial.println(F("FATAL: fuse mismatch; keep ISP connected for recovery."));SPI.endTransaction();return;}
 Serial.println(F("Programming boot image at byte address 0x7000."));programImage();
 Serial.println(F("Readback verification of every image byte."));
 if(!verifyImage()){Serial.println(F("FATAL: flash verify failed; keep ISP connected."));SPI.endTransaction();return;}
 Serial.println(F("PASS: image bytes and fuses verified. Hardware validation is still required."));
 SPI.endTransaction();
}
void loop(){}
