#pragma once
#include <Arduino.h>
#include <SD.h>

// Reads and validates an Intel HEX file. Flash writes are delegated to
// FlashWriter, which must be linked and executed from the AVR boot section.
bool flashIntelHexFile(File &file);
