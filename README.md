# Mini Refrigerator Fan Controller

🌐 **Firmware Flasher:** https://airysdark.github.io/Mini-refrigerator-/

Arduino Uno-compatible firmware for the mini-fridge airflow arrangement. It uses one NTC temperature-reading implementation and independently controls the 12 V CPU fan and 5 V rear turbo fan.

## Current hardware arrangement

- **Temperature sensor:** glass-encapsulated NTC thermistor recovered from a water cooler, connected to A0 through a 10 kΩ fixed-resistor divider. The sensor's nominal resistance and beta value have not yet been verified; firmware currently assumes 10 kΩ and B=3950, so measure/identify the sensor before relying on displayed temperatures.
- **12 V CPU fan:** 3-wire fan mounted underneath the unit. Red receives fused +12 V directly and continuously. Its black/ground lead is PWM-switched by an external, suitable MOSFET circuit controlled from D9. Yellow tach can be read on D2 if its output type is verified.
- **5 V turbo fan:** mounted inside the unit at the back, exhausting through a tube/duct that exits the back. It receives regulated +5 V through a separate P-channel high-side switch controlled by D10 through a BC547 driver, only if the exact MOSFET and transistor pinouts/rating are verified.
- **Main heatsink exhaust fan and fridge-top exhaust fan:** remain independently powered and always on.
- **12 V heating pad:** remains independently powered; this firmware does not switch it.

The fans have separate control outputs. Arduino GPIO pins are control signals only and must never carry fan current. The CPU fan red lead must not be powered from the Arduino 5 V rail.

## Pin assignments

| Pin | Function |
|---|---|
| A0 | NTC thermistor divider midpoint |
| D2 / INT0 | CPU fan tachometer input |
| D9 / PWM | CPU fan external MOSFET driver control |
| D10 | Turbo high-side-switch NPN driver control; HIGH = ON |
| GND | Common low-voltage reference |

## Temperature and control behaviour

- Temperature is sampled about once per second and converted to Celsius using the configured 10 kΩ B3950 NTC equation. These values are assumptions until the recovered glass-encapsulated sensor is measured or identified.
- CPU fan starts at **5 °C**, stops at or below **4 °C**, and ramps from its configured minimum running duty to full speed by **9 °C**.
- Turbo fan turns on at **9 °C** and remains on until temperature reaches **7 °C or lower** (hysteresis).
- The previous 20-second startup/rapid-rise turbo boost is retained.
- If the thermistor reading is invalid or outside the configured valid range, firmware commands both controlled fans to full/ON and reports an error over Serial at 115200 baud.
- CPU fan tach calculation assumes two pulses per revolution; change the configuration constant if the actual fan datasheet differs. Tach readings may be unreliable while the fan's ground is PWM-switched or the fan is off.

Thresholds and sensor/control tuning are in `firmware/MiniRefrigeratorController/Config.h`. All controller GPIO assignments are centralised in `firmware/MiniRefrigeratorController/pins.h` and `pins.cpp`; see [WIRING.md](WIRING.md) for the pin table and physical wiring.

## Power supply and PCB reference

The intended power arrangement has two rails from the 12 V battery:

- **12 V rail:** direct battery output through suitable fuse protection for the 12 V loads.
- **5 V rail:** regulated output for the 5 V rear turbo fan. The TL494 is a PWM controller, not a complete regulator by itself; a working switching converter also needs a correctly designed MOSFET drive stage, inductor, rectifier, capacitors, and voltage-feedback network.

The repository's existing image is included below as a **PCB reference photo**, not as a verified schematic:

![Power PCB reference image](Power%20pcb/image_f4579c3b.jpg)

The available parts discussed for a possible converter include a TL494, IRF1405 N-channel MOSFET, IRF9540N P-channel MOSFET, a part marked F9540N, and an HBR3045A Schottky diode. The exact identity/package/pinout of the F9540N-marked part must be confirmed. These parts have not been verified as a complete, compatible converter design, and the image should not be used as a wiring instruction.

## Electrical compatibility warnings

- **IRF1405:** do not drive its gate directly from a 5 V Arduino GPIO. Use a suitable gate driver or a logic-level N-channel MOSFET whose low RDS(on) is specified at 4.5–5 V gate drive.
- **IRF9540N / F9540N:** verify the exact part number, package, pinout, maximum gate-source voltage, on-resistance at the intended gate voltage, and current rating before use. Do not assume the two markings mean identical parts.
- **HBR3045A:** verify the manufacturer's datasheet, pinout, current rating, reverse-voltage rating, and thermal requirements before using it as a converter rectifier.
- **BC547:** confirm the actual C/B/E pinout from the manufacturer's datasheet; package lead order must not be guessed.
- **78M05A:** verify the exact manufacturer's current limit and thermal rating. Its output current and heat dissipation may be inadequate for a fan. Use a regulated 5 V buck converter if startup current or regulator temperature is uncertain.
- **L7815CV:** a linear regulator cannot make 15 V from a 12 V input. It is not a boost converter.
- **22 pF capacitors:** these are not substitutes for regulator bypass capacitors.
- Never connect 12 V or 15 V to the Arduino 5 V pin or a GPIO. Use a fused 12 V supply for the CPU fan and a properly rated regulated 5 V supply for the turbo fan.

## Wiring and setup

See [WIRING.md](WIRING.md) for the wiring overview, component checks, regulator guidance, sensor wiring, and staged bring-up tests. Any generated concept diagram is illustrative only and must not be treated as a verified schematic.

1. Open `firmware/MiniRefrigeratorController/MiniRefrigeratorController.ino` in Arduino IDE.
2. Keep the sketch and its .h/.cpp files in the same folder.
3. Select Arduino Uno (or the compatible board's correct profile), select the serial port, and compile.
4. With power disconnected, wire and verify the NTC divider and both external switching circuits.
5. Test the regulated 5 V rail and sensor first. Then test each fan separately and check temperatures near 4, 5, 7, and 9 °C.
6. Inspect MOSFET/regulator temperatures and verify fan voltages with a meter during first power-up. Firmware compilation does not prove hardware safety.

## Automated build

GitHub Actions compiles the firmware for `arduino:avr:uno` on pushes affecting `firmware/**` and on manual workflow runs. The build artifact is named `mini-refrigerator-firmware-uno`.

## Browser-based firmware flasher

The repository includes a GitHub Pages flasher for the Keyestudio MAX KS0500 / KS0501 (ATmega328P, Uno-compatible):

- Website (after Pages is enabled and the deployment workflow succeeds): https://airysdark.github.io/Mini-refrigerator-/
- The flasher workflow compiles the current sketch as `arduino:avr:uno`, places the resulting Intel HEX file into the Pages artifact, and deploys the website.
- Use a desktop Chrome or Edge browser with Web Serial support, a USB-C data cable, and the CP210x driver if required.
- Close Serial Monitor and disconnect anything attached to D0/RX and D1/TX before flashing.
- The website writes firmware directly over USB serial using the Uno STK500 bootloader. It does not need an account or a server-side upload of your board data.

**First-time setup:** In the GitHub repository, open **Settings → Pages** and set the build/deployment source to **GitHub Actions** if it is not already configured. Then open **Actions → Deploy firmware flasher to GitHub Pages** and confirm that the run completes. The website will not be live until GitHub Pages is enabled and the workflow succeeds.

The flasher is intended for desktop Chromium browsers; Android mobile browsers may not expose Web Serial. Flashing overwrites the existing program. Confirm sensor assumptions and inspect the hardware before powering the fan/heater circuits.
