#include "Config.h"
#include "TemperatureSensor.h"
#include "Outputs.h"

TemperatureSensor temperatureSensor(TEMP_SENSOR_PIN);
Outputs outputs(TURBO_FAN_PIN);

bool turboBoostActive = true;
unsigned long turboBoostStartedAt = 0;
float previousTemperatureC = NAN;

void startTurboBoost(unsigned long now) {
  turboBoostActive = true;
  turboBoostStartedAt = now;
}

void setup() {
  Serial.begin(115200);
  outputs.begin();
  outputs.setTurboFanSpeed(0);
  turboBoostStartedAt = millis();  // brief turbo burst at startup
  Serial.println(F("Mini refrigerator fan controller starting"));
  Serial.println(F("Under-unit 12 V intake fan runs continuously at full speed"));
}

void loop() {
  const unsigned long now = millis();
  const float temperatureC = temperatureSensor.readCelsius();
  const bool sensorOK = temperatureSensor.isValid(temperatureC);

  if (!sensorOK) {
    // Fail safe: run the turbo blower at full speed. The under-unit fan is
    // powered independently and continues running regardless of sensor status.
    turboBoostActive = true;
    outputs.setTurboFanSpeed(TURBO_PWM_MAX);
    Serial.println(F("ERROR: invalid temperature sensor; turbo set to full speed"));
    delay(1000);
    return;
  }

  // Trigger the 5 V rear-mounted turbo blower as a brief exhaust boost.
  // Its exhaust tube exits the back. The under-unit intake fan runs continuously.
  if (!turboBoostActive && !isnan(previousTemperatureC) &&
      temperatureC >= TURBO_RISE_MIN_C &&
      (temperatureC - previousTemperatureC) >= TURBO_RISE_DELTA_C) {
    startTurboBoost(now);
  }
  if (!turboBoostActive && temperatureC >= TURBO_HOT_TEMP_C) {
    startTurboBoost(now);
  }

  // Turbo also gives a short boost when the controller first starts.
  if (turboBoostActive &&
      (unsigned long)(now - turboBoostStartedAt) >= TURBO_BOOST_DURATION_MS) {
    turboBoostActive = false;
  }

  outputs.setTurboFanSpeed(turboBoostActive ? TURBO_PWM_MAX : 0);

  Serial.print(F("Temperature: "));
  Serial.print(temperatureC, 1);
  Serial.print(F(" C | Under-unit intake: ALWAYS ON | Turbo boost: "));
  Serial.println(turboBoostActive ? F("ON") : F("OFF"));

  previousTemperatureC = temperatureC;
  delay(1000);
}
