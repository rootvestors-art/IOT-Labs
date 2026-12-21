# ESP32 Bluetooth Air Mouse

A DIY wireless air mouse built using an **ESP32**, an **MPU6050 motion sensor**, and **two push buttons**. Rotate the device with your wrist to move the computer cursor; use the buttons for left- and right-click.

> **How motion works:** This project uses the MPU6050 gyroscope to measure angular velocity. It responds to wrist rotation (relative movement); it does not track the device's absolute position in space.

## Features

- Wireless mouse connection over Bluetooth Low Energy (BLE) HID.
- Wrist-rotation-based cursor movement.
- Two physical buttons for left- and right-click.
- Startup gyroscope bias calibration.
- Software deadzone and smoothing to reduce jitter.
- Optional live tuning through the Arduino Serial Monitor.

## Components

| Component | Quantity | Purpose |
|---|---:|---|
| ESP32 DevKit V1 / ESP32-WROOM-32 | 1 | Reads the sensor and buttons, processes movement and sends BLE mouse reports. |
| MPU6050 module | 1 | 3-axis accelerometer and 3-axis gyroscope; this firmware uses the gyroscope. |
| Momentary push buttons | 2 | Left- and right-click inputs. |
| Jumper wires | As needed | Connections between the modules. |
| USB cable | 1 | Uploading the firmware and powering the ESP32. |

## Circuit diagram

![ESP32 Air Mouse circuit diagram](circuit-diagram.png)

### Wiring table

| Module pin | ESP32 connection |
|---|---|
| MPU6050 VCC | 3V3 |
| MPU6050 GND | GND |
| MPU6050 SDA | GPIO 21 (SDA) |
| MPU6050 SCL | GPIO 22 (SCL) |
| Left-click button | GPIO 18 to GND |
| Right-click button | GPIO 19 to GND |

**Button wiring:** Connect one leg of each momentary button to its GPIO and the other leg to GND. The sketch uses `INPUT_PULLUP`, so a pressed button reads LOW. Do not wire the button to 3.3V.

**Power:** For this wiring, connect the MPU6050 VCC to ESP32 3V3 and share GND. Check the labels on your own ESP32 board; board layouts can differ.

## How it works

1. The ESP32 starts I2C and wakes the MPU6050.
2. At startup, keep the device still while the firmware samples the gyroscope and calculates its bias for each axis.
3. The firmware subtracts the bias, applies a deadzone and smooths the readings.
4. Selected gyroscope axes are converted into relative X/Y cursor movement. Axis inversion and swapping can be adjusted.
5. The BLE HID mouse interface sends movement and button states to the paired computer.
6. Software debouncing prevents one physical button press from being read as multiple rapid clicks.

## Software and upload

1. Install the Arduino IDE and the ESP32 board package.
2. Install **HijelHID BLEMouse** and its required **NimBLE-Arduino** dependency. Use compatible versions specified by the library maintainer.
3. Open `Air_Mouse.ino` in Arduino IDE.
4. Select **ESP32 Dev Module** (or the appropriate ESP32-WROOM-32 board) and the correct COM port.
5. Upload the sketch.
6. Keep the device completely still during startup calibration.
7. Open the computer's Bluetooth settings, scan for **ESP32 Air Mouse**, and pair it.

## Using the air mouse

Hold the device in the same orientation used during calibration. Rotate your wrist gently to move the cursor. The button on GPIO 18 performs a left-click; the button on GPIO 19 performs a right-click.

## Optional live settings

Open Serial Monitor at **115200 baud** and choose **Newline** as the line ending. Send these commands to tune the mouse. Settings remain only until the ESP32 restarts; this version does not store them permanently.

| Command | Action |
|---|---|
| `S 30` | Set sensitivity to 30 (range 1–80). |
| `X1` / `X0` | Invert / normal X direction. |
| `Y1` / `Y0` | Invert / normal Y direction. |
| `D 2.5` | Set deadzone (range 0–10). |
| `F 0.50` | Set smoothing factor (range 0.05–0.95). |
| `P1` / `P0` | Swap axes on / off. |
| `R` | Print current settings. |
| `H` | Show command help. |

## Troubleshooting

- **MPU6050 not detected:** Check 3V3, GND, SDA GPIO 21 and SCL GPIO 22. The sketch expects I2C address `0x68`; some modules can be configured as `0x69`, which requires changing `MPU_ADDR`.
- **Mouse not visible in Bluetooth:** Confirm that the board is a Bluetooth-capable classic ESP32 such as ESP32-WROOM-32, the upload completed, and the board restarted. Some ESP32 variants (including many C3/S3 boards) have different Bluetooth support and may require different firmware/library support.
- **Cursor direction is wrong:** Use `X1`/`X0` or `Y1`/`Y0` in Serial Monitor.
- **Cursor is too slow:** Increase sensitivity gradually, for example `S 25` or `S 30`.
- **Cursor jitters:** Keep the device still during startup calibration and increase the deadzone slightly, for example `D 2.5` or `D 3`.
- **Buttons do not click:** Check that each button connects its assigned GPIO to GND when pressed and that the pins match GPIO 18 and GPIO 19.

## Limitations and possible improvements

A gyroscope measures rotation rate, not absolute position. Small sensor errors can cause drift, so recalibrate while still if the pointer starts moving unexpectedly. Possible extensions include a compact enclosure, rechargeable battery, calibration button and persistent configuration storage.

## Project guide

For the expanded project guide, see [Project-Guide.pdf](Project-Guide.pdf).

## Repository contribution

If you improve this project, you can open an issue or submit a pull request with a clear description of your changes. Please test hardware and software changes before submitting them.

---

**Project:** ESP32 Bluetooth Air Mouse  
**Platform:** ESP32 + Arduino IDE  
**Communication:** Bluetooth Low Energy HID
