#include "SdFirmware.h"
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include "BootConfig.h"
#include "IntelHex.h"

bool updateFirmwareFromSd() {
  if (!SD.begin(SD_CS_PIN)) return false;

  File firmware = SD.open(FIRMWARE_PATH, FILE_READ);
  if (!firmware) return false;

  const bool ok = flashIntelHexFile(firmware);
  firmware.close();
  return ok;
}
