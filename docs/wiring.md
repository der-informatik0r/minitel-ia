# Wiring

## Parts

- A Minitel 1B with the 5-pin DIN socket at the back. Only this model has been tested.
- An ESP32 board, "ESP32-WROOM-32 DevKit" type with 4 MB flash
- One 2N2222 transistor, two 10 kΩ resistors and one 20 kΩ resistor (or two more 10 kΩ in series)
- A 5-pin DIN plug (180°)
- Only for power from the Minitel: a Mini 560 converter, **3.3 V version**, and a 470 µF capacitor
- An API key for Mistral, or for another service with an OpenAI-style `/v1` interface

## Circuit

The Minitel's data output needs a pull-up to 3.3 V, and its data input works with 5 V signals
that the ESP32 doesn't tolerate. The transistor keeps the two apart.

```text
                 3V3
                  |
                 10k
                  |
DIN 3 ------------+------------ GPIO16 (D16 / RX2)


DIN 1 ----------- C  2N2222  E ---- GPIO17 (D17 / TX2)
                       B
                       |
              3V3 -10k-+-20k- GND


DIN 2 ------------------------- GND
```

| DIN pin | Function | Goes to |
|---|---|---|
| 1 | data into the Minitel | collector of the transistor |
| 2 | ground | GND |
| 3 | data out of the Minitel (open collector) | GPIO16 |
| 4 | not used | leave empty |
| 5 | power out, about 8.5 V | leave empty, or see below |

On the **solder side of the plug, notch up**, the pins are from left to right: **3, 5, 2, 4, 1**.
The pin order of the 2N2222 differs between manufacturers, so check the datasheet.

## Power

USB is the simplest. The Minitel can also power the ESP32:

```text
DIN 5 --[500 mA fuse, optional]-- IN+  Mini 560  OUT+ ---- 3V3
DIN 2 --------------------------- IN-  (3.3 V)   OUT- ---- GND
```

Put the 470 µF capacitor between 3V3 and GND, with the striped leg to GND. Leave the converter's
EN pin unconnected.

- **Never use USB and power from the Minitel together. Unplug the DIN plug from the Minitel
  before plugging in USB.**
- Never connect DIN 5 directly to the ESP32.
- Measure the converter's output before connecting the ESP32: it must be about 3.3 V, because the
  3V3 pin has no protection.
- DIN 5 and DIN 2 must never touch.

## Quick checks

| Measure | Expected |
|---|---|
| DIN 5 to DIN 2, Minitel on | about 8.5 V |
| GPIO16 to GND, everything on, nobody typing | about 3.3 V, never above 3.6 V |
| Converter OUT+ to OUT- | about 3.3 V |
| 3V3 to GND and DIN 5 to DIN 2, everything unplugged | no short |

To make it permanent, see the [perfboard layout](perfboard.md) and the [case](../case).
