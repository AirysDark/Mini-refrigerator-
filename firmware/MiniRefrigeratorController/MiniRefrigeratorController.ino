#include "Config.h"
#include "TemperatureSensor.h"
#include "Outputs.h"

TemperatureSensor temperatureSensor(TEMP_SENSOR_PIN);
Outputs outputs(BOTTOM_FAN_PIN, TURBO_FAN_PIN);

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
  outputs.setBottomFanSpeed(FAN_PWM_MAX);
  outputs.setTurboFanSpeed(0);
  turboBoostStartedAt = millis();  // brief turbo burst at startup
  Serial.println(F("Mini refrigerator fan controller starting"));
}

void loop() {
  const unsigned long now = millis();
  const float temperatureC = temperatureSensor.readCelsius();
  const bool sensorOK = temperatureSensor.isValid(temperatureC);

  if (!sensorOK) {
    // Fail safe: run both controlled fans at full speed.
    turboBoostActive = true;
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

  // Trigger the 5 V rear-mounted turbo blower as a brief exhaust boost.
  // It draws compartment air and sends it through a duct to outside the unit;
  // the bottom fan supplies replacement air from outside. Full-on/full-off only.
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

  outputs.setBottomFanSpeed(bottomPwm);
  outputs.setTurboFanSpeed(turboBoostActive ? TURBO_PWM_MAX : 0);

  Serial.print(F("Temperature: "));
  Serial.print(temperatureC, 1);
  Serial.print(F(" C | Bottom intake PWM: "));
  Serial.print(bottomPwm);
  Serial.print(F(" | Turbo boost: "));
  Serial.println(turboBoostActive ? F("ON") : F("OFF"));

  previousTemperatureC = temperatureC;
  delay(1000);
}
