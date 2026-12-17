#pragma once
#include <Arduino.h>

// These routines use avr/boot.h and are valid only when executed from the
// configured AVR boot section. Do not use them from an ordinary application.
void flashWriterBegin();
bool flashWriterWriteByte(uint32_t address, uint8_t value);
bool flashWriterFinish();
