# Mini Refrigerator Fan Controller

Arduino firmware for the mini-fridge airflow arrangement. It controls two fans independently through two suitably rated MOSFET modules.

## Fan and heater arrangement
- **Main heatsink exhaust fan:** always on, powered independently.
- **Fridge-top exhaust fan:** always on, powered independently.
- **Bottom intake fan (12 V):** MOSFET 1, PWM pin D9; speed ramps up as the measured temperature rises.
- **Turbo exhaust fan (5 V):** MOSFET 2, PWM pin D10; switches to full speed at 7 °C and stays on until temperature reaches 4 °C.
- **12 V heating pad:** not switched or power-regulated by this firmware.

The temperature sensor controls the two MOSFET-driven fans only. If the sensor reading is invalid, both controlled fans run at full speed as a fail-safe.

## Temperature behaviour
- At or below 4 °C: bottom intake fan off and turbo exhaust off.
- Between 4 °C and 7 °C: bottom intake fan ramps up with temperature.
- At or above 7 °C: bottom intake fan full speed and turbo exhaust full speed.
- The turbo fan remains on between 4 °C and 7 °C after activation, avoiding rapid switching.

## Hardware assumptions — verify before powering
- Keyes MAX / Arduino-compatible 5 V board with Uno-style PWM support on D9 and D10.
- 10 kΩ NTC thermistor, B value 3950, connected to A0 with a 10 kΩ fixed resistor.
- Each MOSFET module is logic-level compatible and rated for its fan's startup/stall current.
- Power the 5 V turbo fan from a suitable 5 V supply, **not from the Arduino I/O pin**. The MOSFET switches the fan's supply path; share ground with the controller if required by the module's wiring.
- The two always-on fans and 12 V heating pad are powered independently and are not controlled by this firmware.

These are starter settings; verify the exact board, sensor, fans, MOSFET module wiring and power ratings. Fans move air but do not themselves create refrigeration. Keep mains voltage isolated from the low-voltage controller.

## Thermistor wiring
`+5V -> 10 kΩ fixed resistor -> A0 -> 10 kΩ NTC -> GND`

## Install
Open `firmware/MiniRefrigeratorController/MiniRefrigeratorController.ino` in Arduino IDE. Keep all source files in that folder, select the correct board and port, then compile and upload.

If your sensor is a DS18B20 or another type rather than a 10 kΩ NTC, change the sensor code before use.
