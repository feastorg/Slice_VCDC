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
| J2 | `DC_BUS+`, `DC_BUS-`, `I_IN-`, `I_IN+` beside the terminal | Phoenix Contact 1719215 (SPT 5/ 4-H-7,5-ZB), a 4-way push-in terminal: **pin 1 DC_BUS+, pin 2 DC_BUS−** (voltage channel), **pins 3 and 4 the measured current path** (pin 4 to the ACS724's IP+, pin 3 to its IP−) |

J1 is the bus socket.

J2's pin names are on the top silkscreen beside the terminal, one per pole. Its
wire entries and release slots face the front edge. The entries are 6.9 mm above
the board at their centre and take a wire up to 6.9 mm over its insulation. The
panel's wire slot ends at 7.3 mm, so the case has a notch over it for these
wires, 30.5 mm wide and up to 11.0 mm above the board. CE1 to CE4
(`KMLib_Mechanical:Cable_Exit_W7.0mm`, no pads, not in the BOM or the position
files) mark where the wires of pins 4 to 1 cross the panel.

**To release a wire,** switch the bus and the measured current off, then take the
front panel off: the release slots sit above the notch, behind the panel. The notch
is open at the bottom, so the panel goes back on over the fitted wires.

The isolated side (GNDISO) is tied to DC_BUS− through NT2 and floats at the
bus voltage.

**Fuse it outside the board:** 10 A or less in the measured current path, and a
small fuse in the DC_BUS+ lead, at the bus. The board has none.

**0 V on the voltage channel does not prove that the bus is dead.** A broken wire,
a blown fuse or an open divider reads 0 V too. Check with a meter.

**Mind the polarity of the bus.** Reversed, nothing is damaged: at 60 V the
AMC1311's input sees -1.94 V, and it takes -6 V. But the amplifier works only down
to -0.1 V, about 3 V of reversed bus, so channel 3 then shows a wrong negative
voltage, or `nan`.

### Ratings

**r1: 60 V DC at most, on both the bus and the current path**, to the slice's
ground and to each other.

**Use it only on a bus fed by an isolated extra-low-voltage supply.** Never on a
bus made from rectified mains, or a drive tied to mains, even if it reads under
60 V.

**The isolation breaks ground loops and carries common-mode steps. It is not
protection against electric shock.** The parts are rated for more than the board:

| Between | Smallest gap on the board | The part's own rating |
| --- | --- | --- |
| voltage side and the slice's ground side | 1.64 mm (C13 to R1); 2.21 mm between layers | ADuM5010: 5.3 mm, basic, 300 V rms. AMC1311B: 8.5 mm, reinforced |
| current path and the slice's ground side | 2.94 mm (at U2); 2.82 mm between layers | ACS724: 4.2 mm, basic, 420 V DC |
| current path and DC_BUS− | 5.46 mm on one layer; 2.78 mm sideways between layers, through the board | |

`hardware/BREAD_Slice.kicad_dru` holds these gaps in the design rule check. The fix
for higher buses is tracked in
[#2](https://github.com/feastorg/Slice_VCDC/issues/2).

**r1: current sensor up to 10 A continuous.** Order it in 2 oz
copper. The narrowest copper on the path, 2.67 mm on B.Cu beside the
ACS724's pins, rises about 16 °C at 10 A in 2 oz, and about 51 °C in 1 oz
(IPC-2221). The ACS724's full ±50 A range is tracked in
[#2](https://github.com/feastorg/Slice_VCDC/issues/2).

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP_D2 | E-stop input, LOW = stop, through the buffer U7 |
| D3 | INT | bus pin 7 |
| D4 | SYNC | bus pin 8 |
| D5 | LED | WS2812B-4020 status LED (D1) |
| D6 | ISO_DIS | ADuM5010 PDIS (U4.8), the isolated supply's power-disable input. R12 (10k) pulls it LOW = on |
| A0 | CURR1 | current channel (ACS724 output) |
| A2 | VOLT1 | voltage channel (AMC1311 through the TLV9001) |
| A4 | I2C_DAT | bus pin 4 |
| A5 | I2C_CLK | bus pin 3 |

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice / Current &
  Voltage Reader / SLC_VCDC / G3 r1 12-2026".
- Hand parts: A1 (Arduino A000005), D1, J1 (Sullins PPTC101LGBN-RC), J2 (Phoenix
  Contact 1719215) and U2 (ACS724LLCTR-50AB-T, on the back).
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1.
  Trim J2's pins after soldering: they come 3.0 mm through the board, and the case
  has 3.23 mm under it.
- Tested: no bench records. The first power-up is in [Testing](docs/testing.md). The
  two front ends are checked in simulation (see [Use](#use)).
- Known issues:
  [#2](https://github.com/feastorg/Slice_VCDC/issues/2) (r2: 5.3 mm
  isolation for buses above 60 V),
  [#13](https://github.com/feastorg/Slice_VCDC/issues/13) (leftovers after
  the core v1 round).

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at most), so it
stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an unpowered Loaf: do not plug
USB into a Slice there. Unplug it before you switch the Loaf off: other Slices may lack this protection.

Firmware: `firmware/CR10.ino`, an I2C peripheral at address 17 that also prints
its readings on serial, 115200 baud. Build it with `pio run` in `firmware/`;
`make -C test/host` there runs its host tests, after `pio pkg install`. It has not
run on a board.

Its four channels are the Nano's A0 to A3, for example `-1.27, nan, 48.10, nan`:

| Channel | Reads |
| --- | --- |
| 1 | the measured current in A, from A0, or `nan` when the sensor gives under 0.4 V or over 4.8 V |
| 2, 4 | `nan`: A1 and A3 are not connected |
| 3 | the bus voltage in V, from A2, or `nan` when the isolated side has no supply or the bus is reversed by more than about 39 V |

The sketch holds D6 LOW, which turns the isolated supply on. `BUS_RATIO` in the
sketch must match the divider: 31.0 for RX1-RX6 of 100k, as here, or 200.5 for a
board with 665k. Versions from before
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

**The I2C address is 17 (0x11).** Up to 2026-12-27 it was 18, the same as Slice_THRM_31855's. A
controller set up for 18 no longer finds a Slice with this sketch: set it to 17. To keep the old
number, add the line `build_flags = -DI2C_ADR=18` to `firmware/platformio.ini` and build the sketch
again. **Never run it at 18 beside a Slice_THRM_31855:** they answer together, and the controller
reads a mix of the two that can look like a number.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U7 keeps such a sketch from
holding the other Slices at run, but this Slice would no longer see a stop. Do not run example sketches that use
pins 2 to 5: D3, D4 and D5 are INT, SYNC and the status LED.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

The sketch reads D2 on every loop pass. The board
drives no outputs, so a stop only shows: the status LED is red while D2 is LOW, and
green otherwise, after 25 ms HIGH. Readings go on. The state is not on serial or I2C.

Watchdog: a 1 s hardware watchdog resets the Nano if the loop hangs; a loop pass
takes about 12 ms in simulation. A reset enables all four channels again, and
readings start after 1 s. Recovery works with the "New Bootloader" (optiboot) and
with no bootloader. With the old one (ATmegaBOOT) the Nano may keep resetting before
it reaches the sketch, until its power is cycled: I read that in the bootloader's
source and have not tested it.

What the Nano reads, at +5V = 5.0 V:

- **A2 = 2.5 V + bus voltage / 31.0:** 2.50 V at 0 V and 4.44 V at 60 V, r1's
  limit. It clips at about 78 V. One count of the 10-bit ADC is 0.15 V of bus.
  A2 near 0 V means the isolated side has no supply.
- **A0 = 2.5 V + 40 mV/A:** 2.1 to 2.9 V over ±10 A (r1's limit), 0.5 to
  4.5 V over the sensor's ±50 A. Its bandwidth is about 58 kHz.

The bus voltage scale follows the Nano's 5 V, which is the ADC's reference: at 4.6 V,
for example on USB power, a bus reads about 9 % high. The current mostly does not
follow it, because the sensor's own output scales with the same 5 V.

### Accuracy

Worst cases from the datasheets, not measured:

- **Bus voltage:** within about 2.7 V at 60 V and 0.7 V near 0 V, before any
  calibration. The 1 % divider resistors make 1.2 V of it, and the 1 % of the
  Nano's 5 V 0.6 V. Correct it against a meter for better.
- **Current:** the ACS724's offset is up to 0.25 A at 25 °C and above, and 0.75 A
  below. Its sensitivity is within 1.5 % at 25 °C and above and 5.5 % below, plus
  up to 3 % over its life. One ADC count is 0.12 A.

The figures under "What the Nano reads" are nominal, from the SPICE check in
`hardware/sim/` (`expect.toml`). Run `python3 hardware/sim/check.py` from the repo root,
with `kicad-cli` and `ngspice` on PATH and TI's AMC1311 and TLV9002 models
fetched as the script's header describes.
