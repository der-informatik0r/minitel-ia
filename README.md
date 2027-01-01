# minitel-ia

**AI chat on a real Minitel 1B, with an ESP32.** What if it had existed back then?

![3615 MISTRAL running on a Minitel 1B](docs/minitel.jpg)

You type on the original keyboard, and the answers of a current AI model appear at 4800 baud.

- **Three services** with their own art, animations and personality: MISTRAL, ORACLE (a fortune
  teller) and ESPACE (the computer of a space station)
- **Drawings:** ask for a picture and watch it being painted, block by block
- **Setup by phone:** WiFi and API key are entered on a web page, nothing is in the code
- **Your choice of AI:** Mistral, or another service with an OpenAI-style `/v1` interface
- **Connexion/Fin** hangs up and dials 3615 again, with an imaginary bill in francs

| A drawing on the real screen | The finished box |
|---|---|
| ![A cat drawn by the AI, on the Minitel's screen](docs/cat.jpg) | ![The printed case with its USB opening](case/case.jpg) |

> This is an unofficial hobby project. It has no connection with Mistral AI, Orange or
> France Télécom.

## Build it

You need a Minitel 1B with the 5-pin DIN socket (only this model has been tested), an
ESP32-WROOM-32 DevKit, one transistor, three resistors, a DIN plug and an API key for the AI.

1. **[Wiring](docs/wiring.md):** parts, circuit and power. Enough for a breadboard.
2. **[Perfboard layout](docs/perfboard.md):** the soldered version, powered by the Minitel.
3. **[Case](case):** two parts to print.

**Never connect USB while the Minitel powers the ESP32. Unplug the DIN plug first.**

## Install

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

Draw the art in `tools/make_art.py`, run it, and add an entry in `src/themes.cpp`. The setup page
and `*theme` find it by themselves.

![The title art of the three themes](docs/themes.png)

## Thanks

A big thank you to **[Eric Sérandour](https://github.com/eserandour)** for
[Minitel1B_Hard](https://github.com/eserandour/Minitel1B_Hard). This project is built on that
library: it handles the connection, the keyboard and the screen commands of the Minitel. If you
want to make something of your own with a Minitel, start there.

## License

Copyright (C) 2026 [der-informatik0r](https://github.com/der-informatik0r).
Free software under the [GNU General Public License 3](LICENSE), without any warranty.

Uses [Minitel1B_Hard](https://github.com/eserandour/Minitel1B_Hard) by Eric Sérandour (GPL 3),
[ArduinoJson](https://arduinojson.org) (MIT) and
[arduino-esp32](https://github.com/espressif/arduino-esp32) (LGPL 2.1). The installer page
uses [ESP Web Tools](https://esphome.github.io/esp-web-tools/) (Apache 2.0). The Minitel's
commands are described in the [STUM 1B](https://jbellue.github.io/stum1b/).
