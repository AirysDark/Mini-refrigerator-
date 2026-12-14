#include "TemperatureSensor.h"
#include "Config.h"
#include <math.h>

TemperatureSensor::TemperatureSensor(uint8_t analogPin) : pin_(analogPin) {}

float TemperatureSensor::readCelsius() {
  // Average several samples to reduce ADC noise.
  uint32_t total = 0;
  for (uint8_t i = 0; i < 8; ++i) {
    total += analogRead(pin_);
    delay(3);
  }
  const float adc = total / 8.0f;
  if (adc <= 1.0f || adc >= 1022.0f) return NAN;

  // Divider wiring: +5V -> fixed resistor -> A0 -> NTC -> GND.
  const float resistance = SERIES_RESISTOR_OHMS * adc / (1023.0f - adc);
  const float nominalK = THERMISTOR_NOMINAL_C + 273.15f;
  const float steinhart = log(resistance / THERMISTOR_NOMINAL_OHMS) / THERMISTOR_BETA;
  return 1.0f / ((1.0f / nominalK) + steinhart) - 273.15f;
}

bool TemperatureSensor::isValid(float temperatureC) const {
  return isfinite(temperatureC) &&
         temperatureC > SENSOR_MIN_VALID_C &&
         temperatureC < SENSOR_MAX_VALID_C;
}
