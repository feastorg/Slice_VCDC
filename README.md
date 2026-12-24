# DC Voltage and Current Sensor (VCDC)

A BREAD Slice that measures a DC bus's voltage and current with both
measurements isolated from the slice's logic. The voltage channel divides the
bus down to the input of an AMC1311 reinforced isolation amplifier, powered
on its high side by an ADuM5010 isolated DC-DC converter, and a TLV9001
turns its differential output into one ADC input. The current channel is an
ACS724 Hall-effect sensor with the measured current passing through its
package.

**Board:** S, 70 × 100 mm, 2 layers · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_VCDC/)

## Connections

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J2 | `DC_BUS+`, `DC_BUS-`, `I_IN-`, `I_IN+` beside the terminal | WAGO 2606-1104, 4 pins: **pin 1 DC_BUS+, pin 2 DC_BUS−** (voltage channel), **pins 3 and 4 the measured current path** (pin 4 to the ACS724's IP+, pin 3 to its IP−) |

J1 is the bus socket.

J2's pin names are on the top silkscreen beside the terminal, one per pole.
The isolated side (GNDISO) is tied to DC_BUS− through NT2 and floats at the
bus voltage.

### Ratings

**r1: buses up to 60 V DC only.** The isolated side floats at the bus
voltage. Above 60 V, every primary-side item (GND, +5V, the Nano, I2C) needs
5.3 mm creepage and clearance to the isolated side, the ADuM5010's rating
(datasheet Table 10). r1 does not have it: the ACS724 current sensor is
rated for 4.2 mm creepage, and its primary-side parts (R1, C5, C6, C7) sit
1.639 mm from the isolated side's C11. The fix for higher buses is tracked in
[#2](https://github.com/feastorg/Slice_VCDC/issues/2).

**r1: current sensor up to 10 A continuous.** Order it in 2 oz
copper. The narrowest copper on the path, 2.67 mm on B.Cu beside the
ACS724's pins, rises about 16 °C at 10 A in 2 oz, and about 51 °C in 1 oz
(IPC-2221). The ACS724's full ±50 A range is tracked in
[#2](https://github.com/feastorg/Slice_VCDC/issues/2).

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP | E-stop input, LOW = stop; bus pin 6 through R10 (1k), R11 (100k) to GND on the Nano side |
| D3 | INT | bus pin 7 |
| D4 | SYNC | bus pin 8 |
| D5 | LED | WS2812B-4020 status LED (D1) |
| D6 | ISO_DIS | ADuM5010 PDIS (U4.8), the isolated supply's power-disable input |
| A0 | CURR1 | current channel (ACS724 output) |
| A2 | VOLT1 | voltage channel (AMC1311 through the TLV9001) |
| A4 | I2C_DAT | bus pin 4 |
| A5 | I2C_CLK | bus pin 3 |

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice / Current &
  Voltage Reader / SLC_VCDC / G3 r1 12-2026".
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1.
- Tested: no bench records. The two front ends are checked in simulation
  (see [Use](#use)).
- Known issues:
  [#2](https://github.com/feastorg/Slice_VCDC/issues/2) (r2: 5.3 mm
  isolation for buses above 60 V),
  [#13](https://github.com/feastorg/Slice_VCDC/issues/13) (leftovers after
  the core v1 round).

## Use

Firmware: `firmware/CR10.ino`, an I2C peripheral at address 18 that also prints
its readings on serial, 115200 baud. Build it with `pio run` in `firmware/`;
`make -C test/host` there runs its host tests, after `pio pkg install`. It has not
run on a board.

Its four channels are the Nano's A0 to A3, for example `-1.27, nan, 48.10, nan`:

| Channel | Reads |
| --- | --- |
| 1 | the measured current in A, from A0, or `nan` when the sensor gives under 0.4 V or over 4.8 V |
| 2, 4 | `nan`: A1 and A3 are not connected |
| 3 | the bus voltage in V, from A2, or `nan` when the isolated side has no supply |

The sketch holds D6 LOW, which turns the isolated supply on. Versions from before
this read A2 as a current, left D6 floating, and gave the current about 5 times too
low.

An I2C read returns one little-endian float per enabled channel. A serial line such
as `1,0,1,0` picks them; anything but four whole numbers answers `ERR`. Wait for the
reply before the next line: when the 63-byte receive buffer has been full, the sketch
prints `ERR: OVERRUN, input dropped` and takes nothing until the line has been idle
for 100 ms.

All four read `nan` for the first second after a start, until the first reading.

**`nan` on channel 1 can mean a dead sensor or a large overcurrent.** The sensor's
range, ±50 A, is 0.5 to 4.5 V. Under 0.4 V it has lost its supply or its output is
shorted to GND, or more than about 52 A flows in reverse: a healthy ACS724 stops at
about 0.3 V. Over 4.8 V its output is shorted to +5V, or the forward current is far
out of range: the sensor stops at about 4.7 V, which reads as 55 A. An output that
is broken off floats, and can read as any current.

The default I2C address, 18, is also Slice_THRM_31855's. If both share a Loaf,
change `I2C_ADR` in one of the two sketches and build it again.

E-stop: the sketch reads D2 on every loop pass, with no internal pull-up. The board
drives no outputs, so a stop only shows: the status LED is red while D2 is LOW, and
green otherwise, after 25 ms HIGH. Readings go on. The state is not on serial or I2C.

Watchdog: a 1 s hardware watchdog resets the Nano if the loop hangs; a loop pass
takes about 12 ms in simulation. A reset enables all four channels again, and
readings start after 1 s. Recovery works with the "New Bootloader" (optiboot) and
with no bootloader. With the old one (ATmegaBOOT) the Nano may keep resetting before
it reaches the sketch, until its power is cycled: I read that in the bootloader's
source and have not tested it.

What the Nano reads, at +5V = 5.0 V:

- **A2 = 2.5 V + bus voltage / 200.5:** 2.50 V at 0 V, 2.80 V at 60 V (r1's
  limit) and 4.50 V at 400 V, the design's full scale. One count of the
  10-bit ADC is about 1 V of bus. A2 near 0 V means the isolated side has
  no supply.
- **A0 = 2.5 V + 40 mV/A:** 2.1 to 2.9 V over ±10 A (r1's limit), 0.5 to
  4.5 V over the sensor's ±50 A. Its bandwidth is about 58 kHz.

The bus voltage scale follows the Nano's 5 V, which is the ADC's reference: at 4.6 V,
for example on USB power, a bus reads about 9 % high. The current mostly does not
follow it, because the sensor's own output scales with the same 5 V.

These are nominal figures from the SPICE check in `hardware/sim/`
(`expect.toml`). Run `python3 hardware/sim/check.py` from the repo root,
with `kicad-cli` and `ngspice` on PATH and TI's AMC1311 and TLV9002 models
fetched as the script's header describes.
