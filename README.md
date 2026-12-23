# IoT Message Display

Type a message on a web page and it appears on a small OLED screen connected to an ESP32, over the internet. A virtual display is included, so you can try it without any hardware.

Built in December 2026 with help from Claude (AI).

**Status:** not yet tested on a real ESP32 board. The web page and virtual display were tested together on a computer.

## What it does

- Sends a message of up to 50 characters to the display
- Says it was shown only after the display confirms it
- Shows whether the display is online or offline
- Keeps the last message for a display that is offline
- Clears the screen, and sends recent messages again with one tap
- Rejects messages from anyone who doesn't have the secret code

## How it works

Web page -> MQTT broker -> ESP32 -> OLED screen

1. The web page signs the message with the secret code (HMAC-SHA256) and sends it to a free public MQTT broker (HiveMQ).
2. The ESP32 is connected to the same broker and receives it.
3. It checks the signature. It also checks that the message isn't older than the last one, so nobody can record a message and send it again later.
4. It shows the text and sends a confirmation back to the web page.

## Files

| File | What it does |
|---|---|
| `sketch/sketch.ino` | Main ESP32 program |
| `sketch/message.h` | Reads messages and splits them into lines |
| `sketch/config.example.h` | Wi-Fi, Display ID, secret code and pins |
| `sketch/diagram.json`, `sketch/libraries.txt` | Wiring and libraries for the Wokwi simulator |
| `docs/index.html` | Page for sending messages |
| `docs/display.html` | Virtual display |
| `docs/common.js` | Code shared by both pages |
| `docs/mqtt.min.js` | MQTT.js library (MIT licence, see `docs/mqtt-LICENSE.md`) |
| `tests/test_message.cpp` | Tests for `message.h` |
| `.github/workflows/check.yml` | Runs the tests and compiles the ESP32 program on every change |

## Try it without hardware

Open the sender page, click "Open the virtual display", and send a message.

To run the actual ESP32 program in the free Wokwi simulator:

1. Go to https://wokwi.com and start a new ESP32 Arduino project.
2. Replace the contents of `sketch.ino` and `diagram.json` with the ones in `sketch`.
3. Add `message.h` and `libraries.txt`. Add `config.h` with the contents of `config.example.h`.
4. In `config.h`, enter the Display ID and secret code from the web page's settings.
5. Press play, wait for "Ready", then send a message. Close the virtual display first.

## Use a real board

Parts: ESP32 dev board, 0.96 inch SSD1306 OLED (128x64, I2C), 4 jumper wires.

| OLED | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | GPIO 22 |
| SDA | GPIO 21 |

1. In the Arduino IDE, install ESP32 board support and the libraries in `libraries.txt`.
2. Copy `config.example.h` to `config.h`. Fill in your Wi-Fi, Display ID and secret code. Git ignores `config.h`, but don't upload it by hand.
3. Upload `sketch/sketch.ino`.

## Limits

- Messages are signed, not encrypted. Anyone who knows the Display ID can read them, so don't send anything private.
- Online status and confirmations are not signed.
- If two people send from devices whose clocks differ, the display may refuse the one that is behind.
- English letters, numbers and symbols only.
