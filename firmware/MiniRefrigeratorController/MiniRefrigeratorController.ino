#include "Config.h"
#include "TemperatureSensor.h"
#include "Outputs.h"

TemperatureSensor temperatureSensor(TEMP_SENSOR_PIN);
Outputs outputs(BOTTOM_FAN_PIN, TURBO_FAN_PIN);

void setup() {
  Serial.begin(115200);
  outputs.begin();
  outputs.setBottomFanSpeed(FAN_PWM_MAX);
  outputs.setTurboFanSpeed(TURBO_PWM_MAX);
  Serial.println(F("Mini refrigerator fan controller starting"));
}

void loop() {
  const float temperatureC = temperatureSensor.readCelsius();
  const bool sensorOK = temperatureSensor.isValid(temperatureC);

  if (!sensorOK) {
    // Fail safe: run both controlled fans at full speed.
    outputs.setBottomFanSpeed(FAN_PWM_MAX);
    outputs.setTurboFanSpeed(TURBO_PWM_MAX);
    Serial.println(F("ERROR: invalid temperature sensor; both controlled fans set to full speed"));
    delay(1000);
    return;
  }

  int bottomPwm = 0;
  if (temperatureC <= FAN_OFF_C) {
    bottomPwm = 0;
  } else if (temperatureC >= FAN_FULL_SPEED_C) {
    bottomPwm = FAN_PWM_MAX;
  } else {
    const float fraction =
        (temperatureC - FAN_OFF_C) / (FAN_FULL_SPEED_C - FAN_OFF_C);
    bottomPwm = FAN_PWM_MIN_ACTIVE +
                static_cast<int>(fraction * (FAN_PWM_MAX - FAN_PWM_MIN_ACTIVE));
  }

  // Turbo exhaust engages at the upper threshold and stays on until the
  // temperature falls to the lower threshold (hysteresis prevents chatter).
  if (temperatureC >= TURBO_ON_C) {
    outputs.setTurboFanSpeed(TURBO_PWM_MAX);
  } else if (temperatureC <= TURBO_OFF_C) {
    outputs.setTurboFanSpeed(0);
  }

  outputs.setBottomFanSpeed(bottomPwm);

  Serial.print(F("Temperature: "));
  Serial.print(temperatureC, 1);
  Serial.print(F(" C | Bottom intake PWM: "));
  Serial.print(bottomPwm);
  Serial.print(F(" | Turbo exhaust PWM: "));
  Serial.println(temperatureC >= TURBO_ON_C ? TURBO_PWM_MAX :
                 (temperatureC <= TURBO_OFF_C ? 0 : -1));

  delay(1000);
}
