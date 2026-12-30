# SOUND VISUALIZER - Arduino Mega 2560

A sound-reactive visual display built with an Arduino Mega 2560, a KY-038 microphone sensor, eight LEDs and a 0.96-inch SSD1306 OLED. The microphone picks up nearby audio and the Mega converts loudness into two simultaneous outputs: a physical 8-LED level meter and an animated 16-bar graphic on the OLED — creating an equalizer-like effect driven entirely by sound amplitude.

> **Actual build:** Arduino Mega 2560 with a KY-038 microphone module, eight ordinary LEDs with individual 220Ω resistors, and a 128×64 I2C OLED. Powered and programmed via USB.

## Features
- Eight physical LEDs illuminate progressively as the sound level rises.
- A 16-bar OLED animation rises and falls smoothly with the sound.
- Peak markers remain briefly above the moving OLED bars.
- Sensitivity, noise threshold, and full-scale response can be changed live in Serial Monitor.
- Asymmetric smoothing filter for natural rise/fall behaviour with a small noise gate.
- Individual bar weights create an equalizer-like visual effect from a single amplitude measurement.
- Startup splash screen with project name on the OLED.
- The project uses an Arduino Mega 2560; it can also be adapted to an Arduino Uno by changing the pin assignments.

## Components
| Component | Quantity | Purpose |
|---|---:|---|
| Arduino Mega 2560 | 1 | Main controller; Mega pins 22–29 are used for the eight LEDs |
| KY-038 microphone module | 1 | Sound pickup module; use AO (analogue output); DO is not used |
| 0.96-inch I2C OLED (SSD1306, 128×64) | 1 | Displays the animated 16-bar sound visualizer |
| Ordinary LEDs | 8 | Physical sound-level indication |
| 220Ω–330Ω resistors | 8 | One separate current-limiting resistor per LED |
| Breadboard and jumper wires | As needed | For prototyping and connections |
| USB cable | 1 | Programming and powering the Mega during testing |

**Note:** A bidirectional I2C logic-level shifter may be required if the OLED breakout is strictly 3.3V logic-only. Check the specifications of the exact OLED module before connecting it to the Mega's 5V I2C signals.

## Circuit diagram
![Arduino Mega 2560 Sound Visualizer wiring diagram](circuit-diagram.png)

## Connections

### KY-038 microphone module
| KY-038 Pin | Arduino Mega 2560 | Notes |
|---|---|---|
| VCC | 5V | Power supply |
| GND | GND | Common ground |
| AO | A0 | Analogue sound signal used by the sketch |
| DO | Not connected | Digital threshold output is not used |

### OLED display
| OLED Pin | Arduino Mega 2560 | Notes |
|---|---|---|
| VDD | 3.3V or 5V as supported | Follow the exact OLED breakout's voltage specification |
| GND | GND | Common ground |
| SCK / SCL | Digital 21 (SCL) | I2C clock |
| SDA | Digital 20 (SDA) | I2C data |

### Eight physical LEDs
| LED | Mega Pin | Series Resistor |
|---|---|---|
| LED 1 | 22 | 220Ω–330Ω |
| LED 2 | 23 | 220Ω–330Ω |
| LED 3 | 24 | 220Ω–330Ω |
| LED 4 | 25 | 220Ω–330Ω |
| LED 5 | 26 | 220Ω–330Ω |
| LED 6 | 27 | 220Ω–330Ω |
| LED 7 | 28 | 220Ω–330Ω |
| LED 8 | 29 | 220Ω–330Ω |

**Important:** For each LED, connect the Arduino output pin through its own resistor to the LED anode (long leg). Connect the LED cathode (short leg) to GND. Do not use one shared resistor for all eight LEDs. Connect all grounds together.

## How it works
1. The code reads the KY-038 AO signal repeatedly for approximately 25 milliseconds and records the minimum and maximum ADC readings.
2. The difference between the maximum and minimum samples is used as a simple peak-to-peak sound-amplitude estimate.
3. The configured noise floor value is subtracted so small background variations are less likely to activate the display.
4. The remaining amplitude is multiplied by sensitivity, then mapped to a level from 0 to 8.
5. A smoothing filter makes the level rise and fall less abruptly. A small noise gate helps turn the LEDs off in quiet conditions.
6. The level controls the eight physical LEDs. The same smoothed value drives the 16 OLED bars, which have individual visual weights and peak-hold markers.

## Software setup
1. Install the Arduino IDE (v1.8+ or v2.x).
2. Connect the Arduino Mega 2560 by USB.
3. In **Tools → Board**, select **Arduino Mega or Mega 2560**.
4. Select the correct COM port under **Tools → Port**.
5. Install the following libraries from Library Manager (**Sketch → Include Library → Manage Libraries**):
   - **Adafruit GFX Library**
   - **Adafruit SSD1306**
6. Open `Sound_Visualizer.ino`, verify it, and upload.
7. Open Serial Monitor at **115200 baud** and select **Newline** as the line ending.

If the compiler reports a missing library, install or update the named Adafruit library and try compiling again.

## Serial commands
| Command | Effect |
|---|---|
| `S=<1–30>` | Set sensitivity (default 4) |
| `F=<0–100>` | Set noise floor (default 6) |
| `M=<20–1023>` | Set full scale / VU max (default 160) |
| `H` | Print the help menu |

Type commands in Serial Monitor with **Newline** line ending. Changes take effect immediately — no reboot needed.

## Troubleshooting
| Problem | What to check |
|---|---|
| OLED stays blank | Check VDD voltage, GND, SCK→D21, SDA→D20. Confirm I2C address is 0x3C (or change to 0x3D in code). |
| LEDs don't light up | Verify each LED has its own resistor, anode to Mega pin, cathode to GND. Check pins 22–29. |
| No sound response | Confirm KY-038 AO is wired to A0. Try increasing sensitivity with `S=10` in Serial Monitor. |
| Always maxed out | Lower sensitivity (`S=2`) or raise noise floor (`F=15`). Check for electrical noise on the breadboard. |
| Bars animate but LEDs don't match | Ensure LED pins 22–29 are correctly wired. Mega pin numbering differs from Uno. |
| Serial Monitor shows RAW=0 | The microphone module may not be powered. Check VCC→5V and GND connections. |

## Code
The complete Arduino sketch is in [`Sound_Visualizer.ino`](Sound_Visualizer.ino).

## Documentation
See [`Project-Documentation.pdf`](Project-Documentation.pdf) for the detailed project guide, including the full circuit diagram, operating principle, wiring tables and software setup instructions.

## Notes and possible improvements
The current version reacts to overall sound amplitude — it does not perform FFT frequency analysis. The 16 OLED bars use pre-set weights and a sine-based animation offset to create an equalizer-like visual effect from a single microphone reading. Possible extensions include true FFT spectrum analysis using the arduinoFFT library, beat detection with tempo display, additional LED colours or an addressable LED strip (WS2812B), a potentiometer for hardware sensitivity control, SD card audio logging, and adaptation to an Arduino Uno with different pin assignments.
