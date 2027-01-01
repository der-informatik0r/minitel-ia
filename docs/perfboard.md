# Perfboard layout

This is the soldered version of the circuit in the [README](../README.md#wiring). It is powered
by the Minitel and fits the [printed case](../case).

![The finished board with the ESP32 plugged in and the DIN plug](perfboard.jpg)

## Parts

| Part | Holes |
|---|---|
| Perfboard `PY-5CM*7CM`, 18 columns x 24 rows | |
| ESP32-WROOM-32 DevKit, **30 pins** | plugs into the sockets, USB end toward row X |
| Two female header strips, 15 pins each | W11 to I11 and W01 to I01 |
| 2N2222 transistor | E = Q14, B = Q15, C = Q16 |
| 10 kΩ resistor (D16 pull-up) | W12 and R12 |
| 10 kΩ resistor (base pull-up) | W16 and S16 |
| 20 kΩ resistor (base to GND) | V13 and R14 |
| 470 µF capacitor | + in A09, stripe in A10 |
| Insulated jumper wire | X11 to X09 |
| Mini 560 converter, **3.3 V version** | see "Wires" |
| 5-pin DIN plug (180°) with cable | see "Wires" |

The legs of a 2N2222 are not in the same order from every manufacturer. Check the datasheet.

## The board

Hole names use the board's own printing: row letter, then column number. **W11** is row W,
column 11. Hold the board printed side up with `PY-5CM*7CM` at the top: row X is at the top,
column 18 on the left and column 01 on the right.

This board already joins some holes with copper. A board with another pattern needs another
layout.

| Columns | Joined |
|---|---|
| 01-02 | in pairs, row by row |
| 03, 04, 05 | not joined |
| 06-07-08 | in threes, row by row |
| **09** | **one long strip, X to A: 3.3 V** |
| **10** | **one long strip, X to A: GND** |
| 11-12-13 | in threes, row by row |
| 14, 15, 16 | not joined |
| 17-18 | in pairs, row by row |

## Map (printed side)

```text
     18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01
  X  .  .  .  .  .  .  .  j  -  j  .  .  .  .  .  .  .  .
  W  .  .  b  .  .  .  a  3  -  O  .  .  .  .  .  .  .  H
  V  .  .  .  .  .  c  .  G  -  +  .  .  .  .  .  .  .  H
  U  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  T  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  S  .  .  b  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  R  .  .  .  .  c  g  a  d  -  +  .  .  .  .  .  .  .  H
  Q  u  .  C  B  E  .  .  t  -  +  .  .  .  .  .  .  .  H
  P  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  O  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  N  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  M  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  L  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  K  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  J  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  I  .  .  .  .  .  .  .  H  -  +  .  .  .  .  .  .  .  H
  H  .  .  .  .  .  .  .  .  -  +  .  .  .  .  .  .  .  .
  G  .  .  .  .  .  .  .  .  N  +  .  .  .  .  .  .  .  .
  F  .  .  .  .  .  .  .  .  -  +  .  .  .  .  .  .  .  .
  E  .  .  .  .  .  .  .  .  k  +  .  .  .  .  .  .  .  .
  D  .  .  .  .  .  .  .  .  -  +  .  .  .  .  .  .  .  .
  C  .  .  .  .  .  .  .  .  -  +  .  .  .  .  .  .  I  y
  B  .  .  .  .  .  .  .  .  -  +  .  .  .  .  .  .  .  .
  A  .  .  .  .  .  .  .  .  M  P  .  .  .  .  .  .  .  .

H  ESP32 socket pin        3 3V3 pin   G GND pin   d D16   t D17
+  3.3 V strip             -  GND strip
a  10k (D16 pull-up)       b  10k (base pull-up)   c  20k (base to GND)
E B C  transistor          j  insulated jumper
g  green wire   u  blue wire   k  black wire   y  yellow wire
O  Mini 560 OUT+   N  Mini 560 IN-   I  Mini 560 IN+
P  capacitor +     M  capacitor - (stripe)
```

The sockets run from row W to row I in columns 11 and 01. Only four of its pins are used:
3V3 = W11, GND = V11, D16 = R11 and D17 = Q11. W01 is VIN: don't connect anything to it.

## Bridges on the copper side

Made with bent component legs or short pieces of bare wire, soldered at every hole.

| Bridge | Joins |
|---|---|
| X13 - W13 | 3V3 pin to the jumper |
| W13 - W14 - W15 - W16 | 3V3 to the base pull-up |
| V10 - V11 | GND pin to the GND strip |
| Q13 - Q14 | D17 to the emitter |
| Q16 - Q17 | collector to the blue wire |
| S16 - S15 - R15 - Q15 | base pull-up to the base |
| R14 - R15 | 20k to the base |

V10 - V11 can instead be an insulated wire from V12 to F10 on the printed side.

## Wires

The colours are the ones used here. Go by the DIN pin numbers, not by the colours of your cable.

| Wire | Hole |
|---|---|
| DIN 1, data into the Minitel (blue) | Q18 |
| DIN 2, ground (black) | E10 |
| DIN 3, data out of the Minitel (green) | R13 |
| DIN 4 | leave empty |
| DIN 5, power out, about 8.5 V (yellow) | C01 |
| Mini 560 IN+ | C02 |
| Mini 560 IN- | G10 |
| Mini 560 OUT+ | W09 |
| Mini 560 OUT- | no wire, joined to IN- inside the converter |

The Mini 560 lies label side up between the two socket strips, taped underneath, with its
printed arrow pointing to row X.

## Rules

- **Unplug the DIN plug from the Minitel before connecting USB.** There is no switch, so this is
  the only way to keep the two power sources apart.
- Never connect DIN 5 to the ESP32 directly.
- The converter feeds the **3V3** pin, not VIN.
- The capacitor's stripe goes to GND. Fitted the wrong way round, it can burst.

## Checks before the ESP32 goes in

Everything unplugged. These pairs must **not** beep:

| Pair | What it would mean |
|---|---|
| W11 - V11 | 3V3 shorted to GND (a short beep is the capacitor charging, fine) |
| R11 - Q11 | D16 shorted to D17 |
| R13 - R14 | data wire touching the base |
| C01 - G10 | DIN 5 shorted to GND |
| any 09 hole - the 10 hole next to it | the two strips bridged |

Then plug the board into the Minitel, still without the ESP32, and switch on:

| Measure | Expected |
|---|---|
| C01 to G10 | about 8.5 V (from the Minitel) |
| W11 to V11 | about 3.3 V (from the converter) |
| R11 to V11 | about 3.3 V, never above 3.6 V |
