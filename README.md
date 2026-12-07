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

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/Slice_VCDC/)

## Connections

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J2 | none ([#5](https://github.com/feastorg/Slice_VCDC/issues/5)) | WAGO 2606-1104, 4 pins: **pin 1 DC_BUS+, pin 2 DC_BUS−** (voltage channel), **pins 3 and 4 the measured current path** (pin 4 to the ACS724's IP+, pin 3 to its IP−) |

J1 is the bus socket.

J2's pins are not labelled on the silkscreen, so check pin 1 against the
board renders before wiring. The isolated side (GNDISO) is tied to DC_BUS−
through NT2 and floats at the bus voltage.

### Ratings

**r1: buses up to 60 V DC only.** The isolated side floats at the bus
voltage. Above 60 V, every primary-side item (GND, +5V, the Nano, I2C) needs
5.3 mm creepage and clearance to the isolated side, the ADuM5010's rating
(datasheet Table 10). r1 does not have it: the ACS724 current sensor is
rated for 4.2 mm creepage, and its primary-side parts (R1, C5, C6, C7) sit
1.639 mm from the isolated side's C11. The fix for higher buses is tracked in
[#2](https://github.com/feastorg/Slice_VCDC/issues/2).

**r1: current sensor up to 10 A continuous.** The path from J2.3/J2.4
through the ACS724 is copper on both layers sized for 10 A at a 20 °C rise
(IPC-2221, 1 oz). The ACS724's full ±50 A range is tracked in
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
  Voltage Reader / SLC_VCDC / R1 11-2026".
- Tested: no bench records.
- Known issues:
  [#2](https://github.com/feastorg/Slice_VCDC/issues/2) (r2: 5.3 mm
  isolation for buses above 60 V),
  [#5](https://github.com/feastorg/Slice_VCDC/issues/5) (label J2's pins on
  the silkscreen),
  [#6](https://github.com/feastorg/Slice_VCDC/issues/6) (rename VREF, a
  primary-side net named under the isolated sheet),
  [#8](https://github.com/feastorg/Slice_VCDC/issues/8) (add a SPICE check
  of the isolated front ends),
  [#13](https://github.com/feastorg/Slice_VCDC/issues/13) (leftovers after
  the core v1 round: buck values, input parts, part numbers, 0603 parts, J2
  placement, the silkscreen title).

## Use

Firmware: `firmware/CR10.ino`, an I2C peripheral at address 18 that reads
A0-A3 as four current channels and prints them over serial. This board has
one current channel on A0 and the voltage channel on A2, so the sketch does
not match it yet, and it does not read the e-stop. Firmware for this board
must read the e-stop (D2) with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board.
