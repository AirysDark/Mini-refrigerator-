#include "Config.h"
#include "TemperatureSensor.h"
#include "Outputs.h"

TemperatureSensor temperatureSensor(TEMP_SENSOR_PIN);
Outputs outputs(FAN_PIN);

void setup() {
  Serial.begin(115200);
  outputs.begin();
  outputs.setFanSpeed(FAN_PWM_MAX);
  Serial.println(F("Mini refrigerator fan controller starting"));
}

void loop() {
  const float temperatureC = temperatureSensor.readCelsius();
  const bool sensorOK = temperatureSensor.isValid(temperatureC);

  if (!sensorOK) {
    // Fail safe: run the controlled bottom fan at full speed.
    outputs.setFanSpeed(FAN_PWM_MAX);
    Serial.println(F("ERROR: invalid temperature sensor; bottom fan set to full speed"));
    delay(1000);
    return;
  }

  int fanPwm = 0;
  if (temperatureC <= FAN_OFF_C) {
    fanPwm = 0;
  } else if (temperatureC >= FAN_FULL_SPEED_C) {
    fanPwm = FAN_PWM_MAX;
  } else {
    const float fraction =
        (temperatureC - FAN_OFF_C) / (FAN_FULL_SPEED_C - FAN_OFF_C);
    fanPwm = FAN_PWM_MIN_ACTIVE +
             static_cast<int>(fraction * (FAN_PWM_MAX - FAN_PWM_MIN_ACTIVE));
  }

  outputs.setFanSpeed(fanPwm);

  Serial.print(F("Temperature: "));
  Serial.print(temperatureC, 1);
  Serial.print(F(" C | Bottom fan PWM: "));
  Serial.println(fanPwm);

  delay(1000);
}
