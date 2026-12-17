#ifndef LED_FLASH_PATTERN_H
#define LED_FLASH_PATTERN_H

#include <Arduino.h>

// Start the external LED verification pattern.
// Pass true only when a structurally valid PUP1 firmware file was found.
// Missing/invalid firmware selects a repeating three-flash error pattern.
void ledFlashPatternBegin(bool firmwareValid);

// Advance the pattern without blocking; call frequently from loop().
void ledFlashPatternUpdate();

#endif
