# Mini Refrigerator Fan Controller

Arduino firmware for the mini-fridge airflow arrangement. It controls two fans independently through two suitably rated MOSFET modules.

## Fan and heater arrangement
- **Main heatsink exhaust fan:** always on, powered independently.
- **Fridge-top exhaust fan:** always on, powered independently.
- **Under-unit intake fan (12 V):** mounted underneath the unit; MOSFET 1, PWM pin D9. Draws replacement air from outside and uses normal temperature-based airflow control.
- **Rear ducted turbo exhaust blower (5 V):** MOSFET 2, D10. The blower is inside the unit at the back and extracts compartment air through a tube/duct that exits the back of the unit. It runs at full speed only for temporary boosts, not continuously.
- **12 V heating pad:** not switched or power-regulated by this firmware.

## Turbo boost behaviour
- A short turbo boost starts when the controller powers up.
- Turbo runs at full speed for 20 seconds when a rapid temperature rise is detected (for example, a door opening on a hot day).
- Turbo also triggers when measured temperature reaches 9 °C.
- When the boost timer expires, turbo switches off automatically; the 12 V bottom fan continues normal temperature control.
- If the sensor reading is invalid, both controlled fans run at full speed as a fail-safe.

The rapid-rise trigger uses a rise of at least 0.4 °C between successive one-second readings, while above 4 °C. Adjust this threshold if sensor noise causes false triggers. The turbo blower is an air-mover, not a refrigeration device. Keep the rear exhaust tube clear, and ensure the intake underneath the unit can draw replacement air from outside. This creates a deliberate airflow path through the compartment; it does not create cold air by itself.

## Hardware assumptions — verify before powering
- Keyes MAX / Arduino-compatible 5 V board with Uno-style PWM support on D9 and D10.
- 10 kΩ NTC thermistor, B value 3950, connected to A0 with a 10 kΩ fixed resistor.
- Each MOSFET module is logic-level compatible and rated for its fan's startup/stall current.
- Power the 5 V turbo blower from a suitable 5 V supply, **not from an Arduino I/O pin**. Use MOSFET 2 to switch its supply path; share ground with the controller where required by the module. The firmware commands full-on/full-off, not variable turbo speed.
- The two always-on fans and 12 V heating pad are powered independently and are not controlled by this firmware.

These are starter settings; verify the exact board, sensor, fans, MOSFET module wiring and power ratings. A fan can exchange air quickly but cannot make incoming air colder by itself. Keep mains voltage isolated from the low-voltage controller.

## Thermistor wiring
`+5V -> 10 kΩ fixed resistor -> A0 -> 10 kΩ NTC -> GND`

## Install
Open `firmware/MiniRefrigeratorController/MiniRefrigeratorController.ino` in Arduino IDE. Keep all source files in that folder, select the correct board and port, then compile and upload.

If your sensor is a DS18B20 or another type rather than a 10 kΩ NTC, change the sensor code before use.
