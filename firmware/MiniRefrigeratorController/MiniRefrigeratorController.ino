#include "Config.h"
#include "TemperatureSensor.h"
#include "Outputs.h"

TemperatureSensor temperatureSensor(TEMP_SENSOR_PIN);
Outputs outputs(PELTIER_PIN, FAN_PIN);

bool cooling = false;
unsigned long coolingStoppedAt = 0;

void setup() {
  Serial.begin(115200);
  outputs.begin();
  outputs.setPeltier(false);
  outputs.setFan(true);
  coolingStoppedAt = millis();
  Serial.println(F("Mini refrigerator controller starting"));
}

void loop() {
  const float temperatureC = temperatureSensor.readCelsius();
  const bool sensorOK = temperatureSensor.isValid(temperatureC);
  const unsigned long now = millis();

  if (!sensorOK) {
    cooling = false;
    outputs.setPeltier(false);
    outputs.setFan(true); // Fail safe: stop cooling, keep ventilation running.
    Serial.println(F("ERROR: temperature sensor reading invalid; Peltier disabled"));
    delay(1000);
    return;
  }

  if (!cooling && temperatureC >= COOLING_ON_C) {
    cooling = true;
  } else if (cooling && temperatureC <= COOLING_OFF_C) {
    cooling = false;
    coolingStoppedAt = now;
  }

  outputs.setPeltier(cooling);
  const bool fanNeeded = cooling || (now - coolingStoppedAt < FAN_POST_RUN_MS);
  outputs.setFan(fanNeeded);

  Serial.print(F("Temperature: "));
  Serial.print(temperatureC, 1);
  Serial.print(F(" C | Cooling: "));
  Serial.print(cooling ? F("ON") : F("OFF"));
  Serial.print(F(" | Fan: "));
  Serial.println(fanNeeded ? F("ON") : F("OFF"));

  delay(1000);
}