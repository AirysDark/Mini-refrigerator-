# Mini Refrigerator Fan Controller

Arduino firmware for the mini-fridge airflow arrangement. The controller operates **only the single bottom intake fan** using temperature-based PWM speed control.

## Fan and heater arrangement
- **Main heatsink exhaust fan:** always on; power independently of the controller output.
- **Fridge-top exhaust fan:** always on; power independently of the controller output.
- **One bottom intake fan:** controlled by the board on PWM pin D9 through a suitably rated MOSFET module.
- **12 V heating pad:** not switched or power-regulated by this firmware; connect it only to a correctly rated supply if its intended use and placement are confirmed.

The two always-on fans do not connect to the controlled fan output. The temperature sensor changes only the bottom fan speed.

## Temperature behaviour
- At or below 4 °C: bottom fan off.
- Between 4 °C and 7 °C: bottom fan PWM increases as temperature rises.
- At or above 7 °C: bottom fan runs at full speed.
- If the sensor reading is invalid: bottom fan runs at full speed as a fail-safe.

The minimum active PWM is set to 90/255. Increase it if the fan does not start reliably at that duty cycle.

## Current assumptions — verify before powering hardware
- Keyes MAX / Arduino-compatible 5 V board with Arduino Uno-style PWM support on D9.
- 10 kΩ NTC thermistor, B value 3950, connected to A0 using a 10 kΩ fixed resistor.
- A logic-level, suitably rated MOSFET module compatible with the fan's current and PWM switching.
- The 12 V heating pad and two always-on fans are powered independently and are not controlled by this firmware.

These are starter settings, not confirmation of your exact sensor, board, fan, heater, or power-supply ratings. Confirm component labels, wiring, current ratings, and thermal placement before connecting power. Fans can move heat but do not themselves create refrigeration. Keep mains voltage isolated from the low-voltage controller.

## Thermistor wiring
`+5V -> 10 kΩ fixed resistor -> A0 -> 10 kΩ NTC -> GND`

## Install
Open `firmware/MiniRefrigeratorController/MiniRefrigeratorController.ino` in Arduino IDE. Keep all source files in that folder. Select the correct board and port, then compile and upload.

If your sensor is a DS18B20 or another type rather than a 10 kΩ NTC, the sensor code must be changed before use.
