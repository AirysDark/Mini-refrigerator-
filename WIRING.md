# Mini-refrigerator controller wiring

This guide matches the firmware pin assignments. **Do not energize the circuit until the exact MOSFET and fan ratings/pinouts have been checked.** The uploaded concept drawing is not a verified schematic.

## Pin assignment

| Keyes MAX / Uno pin | Function |
|---|---|
| A0 | 10 kΩ NTC thermistor divider midpoint |
| D2 / INT0 | 12 V CPU fan tachometer input |
| D9 / PWM | CPU fan MOSFET driver input |
| D10 | Turbo-fan NPN driver input; HIGH = turbo ON |
| 5V | Logic/sensor supply only |
| GND | Logic ground and common low-voltage supply reference |

These assignments are unique; do not connect the tachometer to D9 or D10. The controller's single source of truth is `firmware/MiniRefrigeratorController/pins.h` (declarations) and `pins.cpp` (definitions).

### Separate SD-updater / ISP-installer pins

These pins belong to separate bootloader code paths and are **not active in the normal fan-controller sketch**.

| Pin | Function |
|---|---|
| D4 | SD-card chip select for the SD self-update bootloader |
| D10 | ISP target RESET and SPI SS; also the normal sketch's turbo control, so disconnect the fan-driver circuit before ISP installation |
| D11 / MOSI | Hardware SPI MOSI |
| D12 / MISO | Hardware SPI MISO |
| D13 / SCK | Hardware SPI clock |

The SD/ISP assignments are also listed in `pins.h` / `pins.cpp` so the project has one pin-map reference. The separate bootloader library's SD updater and the ISP installer are not running as part of the normal refrigerator controller.

## Wiring overview

~~~text
12 V battery (+) -- fuse near battery --+-- CPU fan RED (+12 V, always powered)
                                        |
                                        +-- controller supply (use a suitable input/regulator)

CPU fan BLACK (negative) -- MOSFET drain
MOSFET source ------------ common GND
D9 -- suitable gate driver/input -- MOSFET gate
MOSFET gate -- 10 kΩ pull-down -- source/GND
CPU fan YELLOW tach -------- D2 (INT0), only after confirming tach output type
                                |
                              10 kΩ pull-up to +5 V if tach is open-collector
12 V battery (-) ------------- common GND

Regulated +5 V --------------- turbo P-MOSFET SOURCE
Turbo P-MOSFET DRAIN --------- turbo fan RED (+)
Turbo fan BLACK (-) ---------- common GND
Turbo P-MOSFET GATE ---------- 10 kΩ pull-up to +5 V (default OFF)
Turbo P-MOSFET GATE ---------- BC547 COLLECTOR
BC547 EMITTER ---------------- common GND
D10 -- 1 kΩ ------------------ BC547 BASE
BC547 BASE -- 10 kΩ ----------- common GND (default OFF)
~~~

The CPU fan red lead is connected directly to fused +12 V; its current does **not** pass through the Arduino 5 V rail. D9 drives only a suitable switching stage. The turbo fan receives regulated +5 V through its own switch; D10 is only a control signal. Join grounds for the controller, 12 V supply, and 5 V supply unless the chosen driver explicitly requires galvanic isolation.

## CPU fan MOSFET requirement

The available IRF1405 is **not specified as a low-resistance logic-level MOSFET at a 5 V gate drive**; do not connect its gate directly to D9 and assume it will run cool. Use either:

- a logic-level N-channel MOSFET with an RDS(on) specification at VGS = 4.5–5 V and current rating above the fan's startup/stall current, with a gate resistor and 10 kΩ gate-to-source pull-down; or
- a proper gate driver for the IRF1405 that supplies the gate voltage required by its datasheet, while keeping the Arduino isolated from that gate voltage.

For low-side switching, MOSFET drain goes to fan BLACK, source to ground, and fan RED stays at fused +12 V. Use D9 PWM only after the switching stage is verified. PWM of a 3-wire fan by switching its ground can make tach readings unreliable while the fan is off; RPM is meaningful only when the fan is running. If the fan's tach output is not open-collector, do not use the 5 V pull-up until the output's voltage is confirmed. Never feed a 12 V tach signal into D2.

## Turbo high-side switch requirements

The drawing's P-channel arrangement can work only if the unidentified P-channel MOSFET's datasheet confirms:
- correct source/drain pinout for the actual package;
- acceptable RDS(on) at VGS = -4.5 V or less (the gate is pulled from +5 V down to ground);
- VGS(max) safely exceeds the applied 5 V gate-source difference;
- current rating exceeds the turbo fan's startup/stall current.

For the pictured BC547 driver, verify the transistor's actual C/B/E pinout from its manufacturer's datasheet; do not infer pin order from package shape alone. The 1 kΩ base resistor limits base current, the 10 kΩ base pull-down keeps it off at reset, and the 10 kΩ gate pull-up turns the P-channel MOSFET off by default. If the P-MOSFET cannot be positively identified, use a known, correctly rated 5 V high-side switch module instead.

## Thermistor

The installed sensor is a glass-encapsulated NTC thermistor recovered from a water cooler. Its exact nominal resistance and beta value are not confirmed yet. The firmware currently assumes 10 kΩ at 25 °C and B=3950; measure the sensor at room temperature or identify its part number before trusting the temperature reading. If its parameters differ, update `THERMISTOR_NOMINAL_OHMS` and `THERMISTOR_BETA` in `Config.h`.

For the current assumed 10 kΩ NTC, B=3950:

~~~text
+5 V -> 10 kΩ fixed resistor -> A0 -> NTC thermistor -> GND
~~~

Keep the sensor and analog wiring away from fan power wiring. The glass body and exposed leads must not be submerged as-is: use a properly sealed, electrically insulating, waterproof probe enclosure suitable for the intended temperature. Heat-shrink alone is not guaranteed to provide long-term immersion protection. The code averages ADC samples and rejects readings close to either ADC rail or outside -30 to 100 °C. On invalid readings, firmware commands both fans to full/ON.

## Regulators and capacitors

- **L7815CV:** a linear regulator, not a boost converter. A 12 V input cannot produce a regulated 15 V output. Do not use it to create 15 V from this 12 V battery.
- **L7809CV:** a linear 9 V regulator; it is not required for the fan outputs. Check its datasheet, input/output capacitors, heatsinking, and power dissipation before use.
- **78M05A:** commonly a 5 V linear regulator in a lower-current package, but the exact manufacturer's current and thermal limits must be verified. A linear regulator dissipates (Vin - 5 V) × load current. Do not assume it can run the turbo fan; check its startup current and thermal headroom. If uncertain, use a regulated 5 V buck converter rated above the measured fan startup current.
- Put the datasheet-recommended input/output capacitors close to each regulator. 100 nF ceramic plus a suitable bulk electrolytic (for example 470 µF with voltage rating above the rail) can help with transients; confirm polarity and regulator stability requirements.
- The listed 22 pF capacitors are not substitutes for regulator bypass capacitors.
- Fit the 10 A battery fuse close to the battery positive terminal, but size the final fuse and wiring to the actual load and wire gauge. A 10 A fuse is not automatically appropriate for every build.

Do not connect 12 V or 15 V to the board's 5 V pin or any GPIO. If powering the board from its 5 V pin, use a clean regulated 5 V supply and do not simultaneously feed another source into that rail. Otherwise use the board's specified input and account for regulator heat.

## Firmware behaviour

- NTC sampling and temperature conversion occur once per control cycle (about one second).
- CPU fan: starts at 5 °C, stops at or below 4 °C, and ramps from a configured minimum running duty to full speed by 9 °C. D9 PWM controls the external switch, not the fan current directly.
- Turbo: starts at 9 °C and stays on until temperature falls to 7 °C or lower. The existing 20-second startup/rapid-rise boost is retained.
- Invalid sensor: both CPU and turbo fan commands go to full/ON; the controller reports an error over Serial at 115200 baud.
- Tach: pulse count is sampled over approximately one second; the code assumes two tach pulses per revolution. Change the constant if the fan datasheet specifies otherwise.

## Bring-up and tests

1. With battery disconnected, inspect for shorts and verify all component pinouts from datasheets.
2. Test the 5 V rail with a meter before connecting the board or turbo fan. Confirm polarity and that voltage remains in range at startup.
3. Test the NTC divider first with fans disconnected. Open/short the sensor intentionally and verify the serial error and fail-safe commands.
4. Confirm the CPU fan red lead remains at +12 V. Test the MOSFET driver with the fan disconnected, then connect the fan and check MOSFET temperature and fan startup at minimum duty.
5. Verify tach readings against the fan's rated RPM; readings may be absent or unreliable while the PWM output is off.
6. Verify turbo fan voltage is approximately 5 V when on and near 0 V when off. Check that D10 HIGH turns the actual switching circuit on.
7. Test temperatures around 4, 5, 7, and 9 °C and confirm the independent thresholds/hysteresis.
8. Never leave the build unattended during first power-up. Firmware compilation does not verify wiring or hardware operation.
