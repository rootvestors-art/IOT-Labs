# MORSEMATE - ESP32 Morse Code Translator

A compact Morse code communication device built with an ESP32 microcontroller and a 0.96-inch SSD1306 I2C OLED display. Two physical buttons let you enter dots and dashes, and the ESP32 decodes each Morse sequence into letters and numbers in real time — displayed directly on the OLED screen. No internet or computer needed once uploaded.

> **Stage 1 build:** ESP32 DevKit V1 with two tactile push buttons and a 128×64 I2C OLED. Standalone operation. Wi-Fi dashboard planned for Stage 2.

## Features
- Two-button Morse input: one for dots (.), one for dashes (-).
- Real-time Morse-to-text translation displayed on a 128×64 OLED screen.
- Supports all 26 letters (A–Z) and 10 digits (0–9).
- Automatic letter decoding after a 1-second pause between symbols.
- Automatic word spacing after 3 seconds of inactivity.
- Hold both buttons briefly (1–3 s) to insert a word space manually.
- Hold both buttons for 3+ seconds to clear the entire message.
- Software debouncing using a struct-based state machine for clean button reads.
- Non-blocking timing with `millis()` — no delays in the main loop.
- Startup splash screen with project name and stage indicator.
- Serial Monitor output at 115200 baud for debugging decoded characters.

## Components
| Component | Quantity | Purpose |
|---|---:|---|
| ESP32 DevKit V1 | 1 | Reads buttons, decodes Morse and drives the OLED; Wi-Fi ready for Stage 2 |
| 0.96-inch I2C OLED (SSD1306, 128×64) | 1 | Displays Morse input and translated text |
| Tactile push buttons | 2 | One enters dots, the other enters dashes |
| Breadboard | 1 | Temporary, solderless circuit assembly |
| Jumper wires | As needed | Connect the ESP32, OLED and buttons |
| USB cable | 1 | Powers and programs the ESP32 from a computer |

## Circuit diagram
The circuit uses a simple I2C connection for the OLED and two GPIO pins for the buttons. Each button connects between its GPIO pin and GND; the code enables the ESP32's internal pull-up resistors (`INPUT_PULLUP`), so no external resistors are needed.

Refer to the [Project Documentation](Project-Documentation.pdf) (page 3) for the full circuit diagram.

## Connections

### OLED to ESP32
| OLED Pin | ESP32 Pin | Description |
|---|---|---|
| VDD | 3V3 | 3.3V power |
| GND | GND | Ground |
| SCK | GPIO 22 | I2C clock (SCL) |
| SDA | GPIO 21 | I2C data |

### Push buttons
| Button | One terminal | Other terminal |
|---|---|---|
| Dot button | GPIO 18 | GND |
| Dash button | GPIO 19 | GND |

**Power note:** Connect OLED VDD to the ESP32 3V3 pin, not 5V, unless the specific OLED module documentation explicitly supports 5V.

**Button note:** A common four-legged tactile switch has two internally connected legs on each side. Place the button across the breadboard's centre gap. Connect GPIO to one side and GND to the opposite side.

## How it works
1. The ESP32 monitors GPIO 18 and GPIO 19. Both pins use internal pull-up resistors, so a pressed button reads LOW and a released button reads HIGH.
2. A press on GPIO 18 appends a dot (.) to the current Morse character. A press on GPIO 19 appends a dash (-).
3. If no new symbol is entered for 1 second, the ESP32 compares the accumulated sequence with a Morse lookup table.
4. The matching character is decoded and appended to the translated message shown on the OLED.
5. A longer pause (3 seconds) adds a word separator. Holding both buttons provides manual space and clear gestures.

## Software setup
1. Install Arduino IDE (v1.8+ or v2.x).
2. Add the ESP32 board package: go to **File > Preferences**, add `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json` to Additional Board Manager URLs.
3. Go to **Tools > Board > Board Manager**, search `esp32`, install the package by Espressif Systems.
4. Install required libraries via **Sketch > Include Library > Manage Libraries**:
   - **Adafruit GFX Library**
   - **Adafruit SSD1306**
   - Adafruit BusIO is a dependency and installs automatically when prompted.
5. Open `MorseMate.ino`.
6. Select **ESP32 Dev Module** under **Tools > Board**.
7. Select the correct COM port and upload.

## Button controls
| Action | Result |
|---|---|
| Tap dot button (GPIO 18) | Append a dot (.) to the current Morse character |
| Tap dash button (GPIO 19) | Append a dash (-) to the current Morse character |
| No new symbol for 1 second | Decode and append the current character |
| No message activity for 3 seconds | Append a word space |
| Hold both buttons for 1–3 seconds | Insert a word space |
| Hold both buttons for 3+ seconds | Clear the current input and translated message |

## Morse code reference
| Letter | Code | Letter | Code | Digit | Code |
|:---:|---|:---:|---|:---:|---|
| A | .- | N | -. | 0 | ----- |
| B | -... | O | --- | 1 | .---- |
| C | -.-. | P | .--. | 2 | ..--- |
| D | -.. | Q | --.- | 3 | ...-- |
| E | . | R | .-. | 4 | ....- |
| F | ..-. | S | ... | 5 | ..... |
| G | --. | T | - | 6 | -.... |
| H | .... | U | ..- | 7 | --... |
| I | .. | V | ...- | 8 | ---.. |
| J | .--- | W | .-- | 9 | ----. |
| K | -.- | X | -..- | | |
| L | .-.. | Y | -.-- | | |
| M | -- | Z | --.. | | |

## Troubleshooting
| Symptom | What to check |
|---|---|
| OLED stays blank | Check VDD→3V3, GND→GND, SCK→GPIO22 and SDA→GPIO21. Confirm the OLED address (0x3C or 0x3D). |
| Only a thin line appears | May be wrong controller/library, incorrect display geometry, poor power, grounding fault or a defective cable. |
| I2C scanner finds no device | Check all four wires, breadboard contacts, ESP32 pin numbers and 3.3V supply. Try shorter jumper wires. |
| Scanner finds 0x3D | Change `OLED_ADDRESS` from `0x3C` to `0x3D` in the sketch. |
| Text is cut off or shifted | Verify the display is 128×64 and uses an SSD1306 controller. Some similar OLEDs use SH1106 and need a different library. |
| Buttons act erratically | Check that each button bridges the breadboard centre gap and GPIO/GND are on opposite sides of the switch. |

## Code
The complete Arduino sketch is in [`MorseMate.ino`](MorseMate.ino).

## Documentation
See [`Project-Documentation.pdf`](Project-Documentation.pdf) for the detailed project guide, including the circuit wiring reference, Morse code table, testing checklist and full feature breakdown.

## Notes and possible improvements
This is Stage 1 — a standalone two-button Morse translator with OLED output. Future improvements include a Wi-Fi web dashboard (Stage 2) for viewing Morse input and translations on any browser, message history, clear/undo controls, an on-screen keyboard for reverse translation, sound feedback via a piezo buzzer, and a practice mode that quizzes the user on Morse characters.
