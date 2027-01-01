# minitel-ia: AI chat on a Minitel

*What if AI chat had existed at the same time as the Minitel?*

This turns a French Minitel 1B from the 1980s into an AI terminal. An ESP32 board connects
the Minitel to your WiFi and to an AI service of your choice. You type on the original
keyboard, and answers appear at 4800 baud.

![3615 MISTRAL running on a Minitel 1B](docs/minitel.jpg)

- **Three themes** with their own art, animations and AI personality: MISTRAL, ORACLE (a
  fortune teller) and ESPACE (the computer of a space station)
- **Drawings:** ask for a picture and watch it being painted, block by block
- **Setup by phone:** WiFi and API key are entered on a web page, nothing is in the code
- **Connexion/Fin** hangs up and dials 3615 again, with an imaginary bill in francs

![The three themes](docs/themes.png)

![A cat drawn by the AI, on the Minitel's screen](docs/cat.jpg)

![More pictures drawn by the AI](docs/drawings.png)

*The cat is a photo of the real screen. The pictures below it are real answers from the AI, shown
with a preview of the ESP32's drawing code.*

> This is an unofficial hobby project. It has no connection with Mistral AI, Orange or
> France Télécom.

## What you need

- A Minitel 1B with the 5-pin DIN socket at the back. Only this model has been tested.
- An ESP32 board, "ESP32-WROOM-32 DevKit" type with 4 MB flash
- One 2N2222 transistor, two 10 kΩ resistors and one 20 kΩ resistor (or two more 10 kΩ in series)
- A 5-pin DIN plug (180°)
- Only for power from the Minitel: a Mini 560 converter, **3.3 V version**, and a 470 µF capacitor
- Optional, to make it permanent: a perfboard, sockets and a printed case, see
  [Building it](#building-it)
- An API key for Mistral, or for another service with an OpenAI-style `/v1` interface

## Wiring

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

### Power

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

### Quick checks

| Measure | Expected |
|---|---|
| DIN 5 to DIN 2, Minitel on | about 8.5 V |
| GPIO16 to GND, everything on, nobody typing | about 3.3 V, never above 3.6 V |
| Converter OUT+ to OUT- | about 3.3 V |
| 3V3 to GND and DIN 5 to DIN 2, everything unplugged | no short |

### Building it

- **[Perfboard layout](docs/perfboard.md)** with the parts list, every hole, and the checks to do
  before the ESP32 goes in
- **[Case](case)** to print, in two parts

## Installing

### From the browser

Open **https://der-informatik0r.github.io/minitel-ia/** with Chrome or Edge on a computer,
connect the ESP32 by USB and press Install. If it is powered by the Minitel, unplug it there first.

### From source

1. Install the ESP32 boards (tested with 4.0.0) in the Arduino IDE or `arduino-cli`.
2. Install the libraries [ArduinoJson](https://arduinojson.org) (tested with 7.4.3) and
   [Minitel1B_Hard](https://github.com/eserandour/Minitel1B_Hard) (as a ZIP file).
3. The folder must be called `minitel-ia`. GitHub's ZIP file adds `-main`, so rename it.
4. Choose the board "ESP32 Dev Module" and the partition scheme "Huge APP", then upload. With
   `arduino-cli`, `sketch.yaml` takes care of both:

```
arduino-cli compile .
arduino-cli upload -p /dev/ttyUSB0 .
```

## First start

1. Switch on the Minitel. It shows a WiFi name, a password and a QR code.
2. Join that WiFi with your phone. If no page opens, go to `http://192.168.4.1`.
3. Choose your WiFi (2.4 GHz only), your AI service and a theme, and enter the API key.
4. Press "Test and save". The Minitel starts when everything works.

![The setup screen with WiFi name, password and QR code](docs/setup.jpg)

### AI services

Mistral is tested. OpenAI, OpenRouter, Groq and others with the same interface, including a
server in your own network, should work but **have not been tested with the real services**.

"Model for drawings" can be a different model. Drawing needs a capable one: with Mistral,
`mistral-small-2603` is good for chatting but draws poorly, while `mistral-5-flash` draws well
and thinks for 15 to 40 seconds first.

You pay for the AI service yourself. Set a spending limit there if you can.

## Using it

| Key | |
|---|---|
| ENVOI | send |
| CORRECTION / ANNULATION | delete a character / everything |
| RETOUR / SUITE | page up / down |
| SOMMAIRE | new chat |
| GUIDE | help, same as `*help` |
| CONNEXION/FIN | hang up, dial again |

| Command | |
|---|---|
| `*help` | show the keys and commands |
| `*theme`, `*theme oracle` | list themes, change the theme |
| `*show` | show the last drawing again |
| `*beep` | sound on or off. The Minitel's beep is loud, so it starts switched off |
| `*setup` | open the setup page again |
| `*erase` | delete all settings |

The "F" at the top right belongs to the Minitel: it means that there is no telephone call.

## Privacy and safety

- WiFi password and API key are stored **unencrypted** in the ESP32's flash. Anyone who has the
  board can read them. Use `*erase` before you give it away.
- The key is sent only to the service you chose, over a verified HTTPS connection. Plain
  `http://` addresses are allowed for computers in your own network and are not encrypted.
- The setup page is reachable only through the ESP32's own WiFi, which has a new random
  password each time. It never shows a saved password or key.
- Your questions go to the AI service. Its privacy rules apply.

## Adding a theme

Draw the art in `tools/make_art.py`, run it, and add an entry in `themes.cpp`. The setup page
and `*theme` find it by themselves.

## Thanks

A big thank you to **[Eric Sérandour](https://github.com/eserandour)** for
[Minitel1B_Hard](https://github.com/eserandour/Minitel1B_Hard). This project is built on that
library: it handles the connection, the keyboard and the screen commands of the Minitel. If you
want to make something of your own with a Minitel, start there.

## Credits and license

Copyright (C) 2026 [der-informatik0r](https://github.com/der-informatik0r).
Free software under the [GNU General Public License 3](LICENSE), without any warranty.

Uses [Minitel1B_Hard](https://github.com/eserandour/Minitel1B_Hard) by Eric Sérandour (GPL 3),
[ArduinoJson](https://arduinojson.org) (MIT) and
[arduino-esp32](https://github.com/espressif/arduino-esp32) (LGPL 2.1). The installer page
uses [ESP Web Tools](https://esphome.github.io/esp-web-tools/) (Apache 2.0). The Minitel's
commands are described in the [STUM 1B](https://jbellue.github.io/stum1b/).
