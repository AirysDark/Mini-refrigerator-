#include "Config.h"
#include "TemperatureSensor.h"
#include "Outputs.h"

TemperatureSensor temperatureSensor(TEMP_SENSOR_PIN);
Outputs outputs(CPU_FAN_PWM_PIN, TURBO_FAN_CONTROL_PIN);

volatile uint16_t cpuFanTachPulses = 0;
bool cpuFanRunning = false;
bool turboFanOn = false;
bool turboBoostActive = true;
unsigned long turboBoostStartedAt = 0;
unsigned long lastControlAt = 0;
float previousTemperatureC = NAN;

void onCpuFanTachPulse() {
  ++cpuFanTachPulses;
}

void startTurboBoost(unsigned long now) {
  turboBoostActive = true;
  turboBoostStartedAt = now;
}

uint8_t cpuFanPwmForTemperature(float temperatureC) {
  if (temperatureC >= CPU_FAN_FULL_SPEED_C) {
    return CPU_FAN_PWM_MAX;
  }

  // Keep a stable minimum duty once running, then ramp to full speed.
  float fraction = (temperatureC - CPU_FAN_ON_C) /
                   (CPU_FAN_FULL_SPEED_C - CPU_FAN_ON_C);
  if (fraction < 0.0f) fraction = 0.0f;
  if (fraction > 1.0f) fraction = 1.0f;

  const float pwmRange = CPU_FAN_PWM_MAX - CPU_FAN_MIN_RUNNING_PWM;
  return static_cast<uint8_t>(CPU_FAN_MIN_RUNNING_PWM + fraction * pwmRange);
}

void setup() {
  Serial.begin(115200);
  outputs.begin();

  pinMode(CPU_FAN_TACH_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(CPU_FAN_TACH_PIN),
                  onCpuFanTachPulse, FALLING);

  // Startup boost is retained from the previous firmware.
  turboBoostStartedAt = millis();
  turboFanOn = true;
  outputs.setTurboFan(true);

  Serial.println(F("Mini refrigerator fan controller starting"));
  Serial.println(F("CPU fan: 12 V supply, external MOSFET PWM on D9"));
  Serial.println(F("Turbo fan: regulated 5 V, independent ON/OFF on D10"));
}

void loop() {
  const unsigned long now = millis();
  if ((unsigned long)(now - lastControlAt) < CONTROL_INTERVAL_MS) {
    return;
  }
  lastControlAt = now;

  const float temperatureC = temperatureSensor.readCelsius();
  const bool sensorOK = temperatureSensor.isValid(temperatureC);

  // Sensor failure: maximize both fans. The 12 V and 5 V fan power paths
  // remain separate; Arduino pins only drive external switching circuitry.
  if (!sensorOK) {
    cpuFanRunning = true;
    turboFanOn = true;
    turboBoostActive = false;
    outputs.setCpuFanSpeed(CPU_FAN_PWM_MAX);
    outputs.setTurboFan(true);
    previousTemperatureC = NAN;
    Serial.println(F("ERROR: invalid temperature sensor; CPU and turbo fans ON"));
    return;
  }

  // CPU fan independent hysteresis: start at 5 C, stop at or below 4 C.
  if (temperatureC >= CPU_FAN_ON_C) {
    cpuFanRunning = true;
  } else if (temperatureC <= CPU_FAN_OFF_C) {
    cpuFanRunning = false;
  }
  outputs.setCpuFanSpeed(cpuFanRunning
      ? cpuFanPwmForTemperature(temperatureC)
      : 0);

  // Preserve the startup/rapid-rise boost, while the temperature thresholds
  // provide sustained ON/OFF control with 2 C of hysteresis.
  if (!isnan(previousTemperatureC) &&
      temperatureC >= TURBO_RISE_MIN_C &&
      (temperatureC - previousTemperatureC) >= TURBO_RISE_DELTA_C) {
    startTurboBoost(now);
  }
  if (turboBoostActive &&
      (unsigned long)(now - turboBoostStartedAt) >= TURBO_BOOST_DURATION_MS) {
    turboBoostActive = false;
  }

  if (temperatureC >= TURBO_ON_C || turboBoostActive) {
    turboFanOn = true;
  } else if (temperatureC <= TURBO_OFF_C) {
    turboFanOn = false;
  }
  outputs.setTurboFan(turboFanOn);

  // Read and clear the tach pulse count atomically (one-second sample window).
  noInterrupts();
  const uint16_t pulses = cpuFanTachPulses;
  cpuFanTachPulses = 0;
  interrupts();
  const uint16_t rpm = static_cast<uint16_t>(
      (pulses * 60UL) / CPU_FAN_TACH_PULSES_PER_REV);

  Serial.print(F("Temperature: "));
  Serial.print(temperatureC, 1);
  Serial.print(F(" C | CPU fan PWM: "));
  Serial.print(cpuFanRunning ? cpuFanPwmForTemperature(temperatureC) : 0);
  Serial.print(F(" | CPU tach: "));
  Serial.print(rpm);
  Serial.print(F(" RPM | Turbo: "));
  Serial.println(turboFanOn ? F("ON") : F("OFF"));

  previousTemperatureC = temperatureC;
}
