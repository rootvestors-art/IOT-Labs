# PROJECT ORBIT - Interactive Solar System Explorer

An interactive solar system exploration tool built with an ESP32 microcontroller and a KY-023 joystick module. The ESP32 creates its own WiFi access point and serves a full-screen HTML5 Canvas visualization to any connected device's browser. Navigate the solar system with the joystick, cycle through celestial bodies with the button press, and explore real data about the Sun and all 8 planets — no internet required.

> **Actual build:** ESP32 DevKit V1 (ESP-WROOM-32). The joystick connects via 5 jumper wires. Power is supplied through USB.

## Features
- Full interactive solar system with the Sun and all 8 planets rendered on HTML5 Canvas.
- Joystick pans the entire view in all four directions; button press cycles through celestial bodies.
- Always-visible info panel showing name, type, description, stats and fun facts for the selected body.
- Real-time WebSocket communication between ESP32 and browser for low-latency control.
- Glowing Sun with golden corona, 3D-shaded planets with radial gradients, and dashed orbital paths.
- Meteor shower effect, black hole mode with accretion disk and "EVENT HORIZON DETECTED" overlay.
- Slow-motion toggle, zoom controls, mouse/touch/keyboard input alongside joystick.
- Twinkling starfield background, smooth camera interpolation, and selection glow effects.
- Space-themed typography using Orbitron and Exo 2 Google Fonts.

## Components
| Component | Quantity | Purpose |
|---|---:|---|
| ESP32 DevKit V1 (ESP-WROOM-32) | 1 | Main controller with built-in WiFi, hosts web server and reads joystick |
| KY-023 Dual-Axis Joystick Module | 1 | Provides X/Y analog output for panning and a digital button for selection |
| Jumper wires (Male-to-Female) | 5 | Connecting joystick module pins to ESP32 GPIO pins |
| USB Micro-B cable | 1 | Powers the ESP32 and used for uploading the sketch |
| Breadboard (optional) | 1 | For prototyping connections; direct jumper wires also work |

## Circuit diagram
![ESP32 + KY-023 Joystick wiring diagram](circuit-diagram.png)

## Connections
| KY-023 Pin | ESP32 Pin | Function | Wire Color |
|---|---|---|---|
| GND | GND | Ground reference | Black |
| +5V / VCC | 3V3 | Power supply to joystick | Red |
| VRx | GPIO 34 (ADC1_CH6) | X-axis analog input | Blue |
| VRy | GPIO 35 (ADC1_CH7) | Y-axis analog input | Blue |
| SW | GPIO 27 | Button press (digital, active LOW) | Green |

**Important:** GPIO 34 and 35 are input-only pins on the ESP32, ideal for reading analog values. GPIO 27 uses the internal pull-up resistor (`INPUT_PULLUP`) so no external resistor is needed for the button.

## How it works
1. On power-up, the ESP32 creates a WiFi access point named **SolarSystem_Explorer** (password: **Solar1234**).
2. A web server on port 80 serves the embedded HTML page; a WebSocket server on port 81 handles real-time communication.
3. The ESP32 reads the joystick's analog X/Y values and digital button state every 45 ms.
4. Joystick movement is converted into directional commands (UP, DOWN, LEFT, RIGHT) and sent via WebSocket.
5. The browser receives commands and pans the solar system view accordingly with smooth camera interpolation.
6. Pressing the joystick button sends a SELECT command, which cycles through the 9 celestial bodies (Sun, Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune).
7. The info panel on the right updates to show the selected body's data: diameter, distance, orbital period, gravity, temperature, moons, atmosphere and a fun fact.

## Software setup
1. Install Arduino IDE (v1.8+ or v2.x).
2. Add the ESP32 board package: go to **File > Preferences**, add `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json` to Additional Board Manager URLs.
3. Go to **Tools > Board > Board Manager**, search `esp32`, install the package by Espressif Systems.
4. Install the WebSockets library: go to **Sketch > Include Library > Manage Libraries**, search `WebSockets`, install by Markus Sattler.
5. Open `project_orbit.ino`.
6. Select **ESP32 Dev Module** under **Tools > Board**.
7. Select the correct COM port and upload.

## Network configuration
| Parameter | Value |
|---|---|
| SSID | SolarSystem_Explorer |
| Password | Solar1234 |
| IP Address | 192.168.4.1 |
| Web Server Port | 80 (HTTP) |
| WebSocket Port | 81 |

## Running the project
1. Upload the sketch to the ESP32.
2. Open Serial Monitor at **115200 baud** to verify the AP started successfully.
3. On your phone or laptop, connect to WiFi: **SolarSystem_Explorer** (password: **Solar1234**).
4. Open a browser and go to **http://192.168.4.1**.
5. The interactive solar system loads with joystick control enabled.

## Controls
### Joystick
| Input | Action |
|---|---|
| Push forward | Pan view upward |
| Pull backward | Pan view downward |
| Push left | Pan view left |
| Push right | Pan view right |
| Press button | Cycle to next body (Sun > Mercury > ... > Neptune > Sun) |

### On-screen (browser)
| Input | Action |
|---|---|
| Mouse drag / touch | Pan the solar system |
| Scroll wheel / pinch | Zoom in and out |
| Arrow keys | Pan using keyboard |
| Click / tap a planet | Select that body |
| Toolbar: Prev / Next | Navigate between bodies |
| Toolbar: Zoom +/- | Zoom controls |
| Toolbar: Reset | Reset to default view |
| Toolbar: Slow | Toggle slow-motion orbits |
| Toolbar: Meteor | Trigger meteor shower effect |
| Toolbar: Black Hole | Activate black hole mode |

## Troubleshooting
| Problem | What to check |
|---|---|
| WiFi network not visible | Ensure ESP32 is powered and sketch uploaded. Check Serial Monitor for "AP started". |
| Page not loading | Verify correct WiFi. Try `http://192.168.4.1` (not https). Clear browser cache. |
| Joystick not responding | Check wiring: VRx to GPIO 34, VRy to GPIO 35, SW to GPIO 27. Verify 3.3V to VCC. |
| Button not cycling planets | Check SW wire to GPIO 27. Active LOW with internal pull-up. 300 ms debounce in code. |
| Jerky movement | Ensure only one browser tab connected. Close other devices on the ESP32 AP. |
| Fonts not loading | Orbitron and Exo 2 require internet access on the device. Falls back to sans-serif. |

## Code
The complete Arduino sketch is in [`project_orbit.ino`](project_orbit.ino).

## Documentation
See [`Project-Documentation.pdf`](Project-Documentation.pdf) for the detailed project guide, including the circuit wiring reference and full feature breakdown.

## Notes and possible improvements
The current version uses a 2D Canvas rendering with pre-defined orbital radii. These are intentionally simplified mechanics for educational purposes and can be extended with realistic orbital ellipses, additional moons, asteroid belt rendering, 3D WebGL graphics, sound effects, multi-user support, or an OLED display on the hardware.
