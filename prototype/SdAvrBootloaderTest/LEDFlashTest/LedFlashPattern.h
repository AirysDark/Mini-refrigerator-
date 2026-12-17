#ifndef LED_FLASH_PATTERN_H
#define LED_FLASH_PATTERN_H

#include <Arduino.h>

// Start the external LED verification pattern.
void ledFlashPatternBegin();

// Advance the pattern without blocking; call frequently from loop().
void ledFlashPatternUpdate();

#endif
