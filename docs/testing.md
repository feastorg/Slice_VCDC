---
title: "Testing Instructions"
description: "First power-up and first checks for the DC voltage and current slice."
---

# Testing

The board is not built, so nothing has been measured. If a step fails, switch off, do what it says, and
repeat it before you go on. Values marked "calculated" are mine.

- **You need** a Nano with the sketch of `firmware/`, which has not run on a board yet, and two 1 × 15
  sockets for the Nano, soldered in its place; a 12 V bench supply and a **second bench supply** that can be
  set from 3 V to 30 V, 5 A or more, both with a current limit and an output switch; a battery-powered
  meter; an oscilloscope; 10 kΩ; the **stop lead**, a wire with 1 kΩ and a switch in it; a thermometer
  (infrared, or a probe under insulating tape); and at the end a Loaf with its e-stop wired and **its own 12
  V supply**, because step 12 uses both bench supplies. That can be the plug-in supply the Loaf will get
  anyway.
- **What can hurt:** nothing protects against reversed polarity on J1. J2 has no fuse: here the limits of
  the second supply do that job. Step 12 puts up to 60 V on J2: hands off J2 and the back while it is on.
  **Never put mains, or anything rectified from mains, on J2.** The board drives nothing, so nothing starts
  when the stop is released.
- **"Switch off"** means: the second supply, then USB out, then the 12 V. Wait until +5V reads under 1 V.
- **If something smokes or gets hot: both supplies off at their output switches (in the Loaf, its supply
  too), then USB.**
- **Two grounds.** GND is J1 pins 1, 5 and 10. The oscilloscope's ground is earthed, and so is a computer's
  USB: they go to GND only, never to J2 or to the parts on the back between J2 and U3 or U4, tip included.
  Those parts stand on the bus you measure. Only the meter may go there.
- **Does it float?** For each bench supply, with nothing connected and its output off, measure from its plus
  and its minus to the earth pin of its mains plug: both open. If a metal link joins minus to earth, take it
  off. If both supplies are in one case, measure also from each output of one to each output of the other:
  open. The second supply must float in every step, both in step 12.

## Before power

1. **Look.** Lay the board on something that does not conduct, with the Nano out of its socket. D1 shines
   out over the nearest board edge, and its pin 1 is at the end nearer the bus socket. U2, on the back, has
   pin 1 at its mark, pins 1 to 4 toward J2. J2's pins are trimmed. For step 13: was the board ordered in 2
   oz copper? Write it down.
2. **Measure,** meter on ohms. A climbing reading can take a minute.

   | Red lead | Black lead | Good | If not |
   | --- | --- | --- | --- |
   | J1 pin 2 (12V) | GND | climbs above 10 kΩ | near 0: a short near U1 or C1 |
   | +5V (Nano socket, 5V) | GND | climbs above 1 kΩ | near 0: a short near U1, L1, U2, U4 or D1 |
   | U1 pin 1 (back, at `*`), on the pin itself | +5V | under 1 Ω | solder it: without it +5V can rise far above 5 V |
   | J2 `DC_BUS+` | J2 `DC_BUS-` | 610 to 630 kΩ | open or wrong: RX1 to RX6, RSNS1, NT2 |
   | J2 `I_IN+` | J2 `I_IN-` | under 1 Ω | U2 is turned round or badly soldered |
   | J2 `DC_BUS-` | GND | open | the isolation is bridged. Do not use the board |
   | J2 `I_IN-` | GND | open | the same: look for solder under U2 |
   | J2 `I_IN-` | J2 `DC_BUS-` | open | the two channels are joined: look near J2 and U2 |

## First power

Off the Loaf, J2 empty, Nano out. 12 V supply: minus to J1 pin 1 ("GND"), plus to J1 pin 2 ("12V"), **limit
0.1 A**. Check the polarity at the wire ends with the meter first. Pin 3, beside the plus, is the bus clock:
12 V must not touch it. Use the output switch, not a live plug.

3. Set 6 V and switch on: +5V stays near 0 V. Raise it slowly to 12 V: +5V comes at 7.1 to 8.1 V and reads
   4.9 to 5.1 V. The supply shows under 0.05 A (calculated). Lower it: +5V goes at 6.1 to 7.4 V.
   - +5V above 5.3 V: the 12 V off at once, then check U1's pin 1. Supply at its limit: back to step 2.
   - +5V missing, or at other voltages: check R13, R14, U1 and L1.
4. **Both channels at zero, without the Nano.** At 12 V, count the holes of the Nano's socket on J2's side
   from the end away from "USB". +5V is the 4th. The 10th (A2, the voltage) and the 12th (A0, the current)
   each read half of +5V, within 0.08 V. The 5th hole on the other side (D2) reads 0 V: stop.
   - A2 near 0 V: the isolated side has no supply. Check U4, R2, R3 and C9. A2 elsewhere: U3, U5, U6.
   - A0 wrong: check U2 and R1. D2 at 5 V with nothing on J1 pin 6: check U7 and R11.

## USB and 12 V together

5. Switch off and put the Nano in, its USB socket over the word "USB". Load the sketch with `pio run -t
   upload` in `firmware/`, the 12 V still off. +5V reads 4.3 to 5.0 V. The LED is red after a second.
   - +5V under 4 V, or something warm: USB out, back to step 2. LED dark: check D1.
6. Limit 0.2 A. Oscilloscope on +5V, single shot, trigger at 5.3 V. Switch the 12 V on with USB in: the peak
   stays under 5.5 V, and +5V then reads 4.9 to 5.1 V. This once: normally the 12 V comes first. Switch the
   12 V off, wait 10 s, and repeat with the trigger halfway between the two readings of +5V: it must fire,
   or the first result proves nothing. Take the oscilloscope off.
   - Above 5.5 V: check R13 and R14, and until then never have USB and 12 V on together.

## Functions

From here on: 12 V on first, then USB, then the second supply. `pio device monitor` in `firmware/` prints
lines such as `0.12, nan, -0.15, nan`: the current in A, and third the bus voltage in V. The other two are
always `nan`, and all four are for the first second.

7. **Zero.** J2 empty: the current reads −0.4 to 0.4 A at 25 °C or more (−0.9 to 0.9 A in the cold), the
   voltage −0.7 to 0.7 V. Write the current down: it is the zero for step 10.
   - `nan` on the first or third place: back to step 4.
8. **Voltage.** Switch off. Second supply at 12 V, limit 10 mA or its lowest: plus to `DC_BUS+`, minus to
   `DC_BUS-`, nothing on the other two poles. Switch on, the meter across J2. At 12 V the third number is
   within 1.1 V of the meter, and at 30 V within 1.7 V. The first number does not move.
   - Negative, or `nan`: plus and minus are swapped. Near 0 with the meter at 12 V: a broken joint in RX1 to
     RX6. About 6 times too low: RX1 to RX6 are 665 kΩ. Do not go on until they are 100 kΩ.
9. **Isolation.** Switch off and take the wires off J2. Join all four poles of J2 with short wires. Second
   supply at 12 V, or up to 30 V, lowest limit: plus through the 10 kΩ to J2, minus to J1 pin 1. This is the
   only step in which the second supply touches GND. Switch on. The voltage and the current still read zero
   as in step 7. Across the 10 kΩ the meter reads under 10 mV, which is under 1 µA, and from J2 to GND the
   supply's voltage, or the step proves nothing.
   - More across the 10 kΩ: something bridges the isolation. Clean the back between J2, U2, U3 and U4 of
     flux, and repeat. If it stays, do not use the board.
   - In both cases switch off and take the wires and the 10 kΩ off again, the one on J1 too.
10. **Current.** Second supply at 3 V, limit 1 A, output off: plus to `I_IN+`, minus to `I_IN-`. It feeds
    into about a milliohm, so it goes to its limit: that is right here. **Turn the limit down before you
    connect it.** Switch on. Less the zero of step 7, the first number reads 0.8 to 1.2 A, and the third
    stays at zero. At 5 A it reads 4.6 to 5.4 A.
    - Switch off, swap the two wires, and repeat at 1 A: now −0.8 to −1.2 A.
    - No change: the supply does not show its current either, or U2 or R1 has a bad joint. `nan`: more than
      50 A, or a dead sensor. Then switch off and take the wires off.

## E-stop

This board drives nothing: a stop shows only on the LED, and the readings go on.

11. The LED is red so far, as the line is open. Switch off. The stop lead goes, closed, from +5V to J1 pin 6
    ("ESTOP"), touching no other pin. Take +5V from the Nano's 6-pin ICSP header with a socket wire, not a
    clip: VCC, the pin that reads under 1 Ω to C3, the end away from J1, with everything off. Switch on: the
    LED is green. Open the lead: red at once, and the lines on serial go on. Close it: green again.
    - Always red: J1 pin 6 should read about 5 V. Check R10, U7 and R15. Always green: check U7 and R11.
    - In both cases switch off and take the stop lead off.

## In the Loaf, at 60 V

12. Seat the Slice with the Loaf off, no other Slice in it, and its stop pressed. Loaf on, then USB: the LED
    is red. Release the stop: green. Then switch off, USB first.
    - Both bench supplies are free now and add up in series. **Both must float,** as measured at the top. If
      one does not, or its manual forbids a series connection, use one supply, stop at 30 V, and write that
      down. Outputs off, each at 30.0 V and its lowest limit. First supply's plus to the second's minus,
      first supply's minus to `DC_BUS-`, second supply's plus to `DC_BUS+`.
    - Clip the meter across J2 now, so that nobody has to touch it later. Loaf on, USB, then both outputs.
      The third number is within 0.7 V plus a thirtieth of what the meter reads across J2: 2.7 V at 60 V.
      **60 V is the board's limit.** Write down how far you got: above that the channel is not tested.
    - Too low, and it does not follow above some voltage: check U3 and U6. In both cases both outputs off,
      wait until J2 reads under 1 V. If it falls slowly, clip the 10 kΩ across J2: clips only, no fingers.
      Then USB out, Loaf off, and take the wires off J2.

## At its limits

13. **Heat.** On the Loaf or on the bench, everything off. Wires of 1.5 mm² or more. Second supply at 3 V as
    in step 10. 5 A for 30 minutes, then 10 A for 30 minutes, or until nothing rises by more than 1 °C in 5
    minutes. **10 A only on a board in 2 oz copper.** Stay beside it. Measure U2, the copper beside its pins
    3 and 4, and J2. **Second supply off at 85 °C,** which is my own limit. The narrowest copper should rise
    by about 16 °C at 10 A in 2 oz (calculated).
    - At 10 A the first number, less the zero, reads 9.3 to 10.7 A.
    - A supply that gives only 5 A tests the board for 5 A. Write that down as its limit.
    - **If you have an electronic load,** it can set the current instead of the supply's limit, more
      exactly. Everything off, load at constant current and 0 A. Second supply at 5 V, limit 1 A above the
      test: plus to `I_IN+`, `I_IN-` to the load's plus, the load's minus to the supply's minus. If the
      load's minus is earthed, that is harmless here, but leave `DC_BUS` empty. Supply on, then slowly 5 A
      and 10 A, 0 A again before you switch off. Above the 10 A it must take 5 V, so 60 W or more. The
      readings stay the same.
    - Then switch off, let it cool, and take the wires off.

**A board that passes this page is still not ready for** a bus made from mains, or one above 60 V: step 9
shows that nothing leaks, not that the gaps hold a surge. Also not tested: the readings over I2C (address
17), INT, SYNC and the watchdog.

## Results

| What (step first) | Expected | Read | Date |
| --- | --- | --- | --- |
| Board number, sketch commit, instruments, copper 1 or 2 oz | | | |
| 2: `DC_BUS+` to `DC_BUS-` / J2 to GND, three times | 610 to 630 kΩ / open | | |
| 3: +5V comes, reads, goes | 7.1 to 8.1 V, 4.9 to 5.1 V, 6.1 to 7.4 V | | |
| 4: A2 and A0 | half of +5V, within 0.08 V | | |
| 6: peak on +5V | under 5.5 V | | |
| 7: zero of current / voltage | within 0.4 A / 0.7 V | | |
| 8: at 12 V (30 V) | within 1.1 V (1.7 V) | | |
| 9: across the 10 kΩ | under 10 mV | | |
| 10: 1 A / 5 A / −1 A, less the zero | 0.8 to 1.2 / 4.6 to 5.4 / −0.8 to −1.2 A | | |
| 12: highest voltage, and the difference there | 60 V, within 2.7 V | | |
| 13: hottest part at 5 A / 10 A | under 85 °C | | |
| 11 and 12: LED as written | yes | | |
