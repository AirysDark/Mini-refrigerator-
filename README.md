# Mini Refrigerator Controller

Arduino firmware for a small thermoelectric (Peltier) refrigerator. The sketch is split into separate source files under `firmware/MiniRefrigeratorController/`.

## Current assumptions — verify before powering hardware
- Keyes MAX / Arduino-compatible 5 V board.
- 10 kΩ NTC thermistor, B value 3950, connected to A0 using a 10 kΩ fixed resistor.
- Peltier power is switched by a suitably rated MOSFET module on D7.
- 12 V fan power is switched by a suitably rated MOSFET module on D8.
- Cooling turns on at 7 °C and turns off at 4 °C; fans continue for 60 seconds after cooling stops.

These are starter settings, not confirmation of your exact sensor or Peltier ratings. Confirm the component labels and wiring before connecting power. Do not power an unidentified Peltier module from 12 V, 15 V, or 24 V. Never run the Peltier without a working hot-side heatsink and fan. Keep mains voltage isolated from the low-voltage Arduino circuit.

## Thermistor wiring
`+5V -> 10 kΩ fixed resistor -> A0 -> 10 kΩ NTC -> GND`

## Install
Open `firmware/MiniRefrigeratorController/MiniRefrigeratorController.ino` in Arduino IDE. Keep all files in that folder. Select the correct board and port, then compile and upload.

If your sensor is a DS18B20 or another type rather than a 10 kΩ NTC, the sensor code must be changed before use.