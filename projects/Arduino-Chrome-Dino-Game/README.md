# Arduino Chrome Dino Game 🦖

A compact Chrome-style dinosaur game built with an Arduino, a 16×2 I2C LCD, one push button and a passive buzzer. Press the button to start or restart the game and to jump over the moving cactus. The score increases when an obstacle passes, while the game gradually speeds up.

> **Actual build:** Arduino Mega 2560. The same sketch can be used with an Arduino Uno by changing only the LCD I2C wiring.

## Features
- Custom dinosaur and cactus characters on the LCD.
- Single-button start, jump and restart control.
- Debounced button input using `INPUT_PULLUP`.
- Non-blocking game timing using `millis()`.
- Score display, increasing difficulty and buzzer feedback.
- Basic collision detection and game-over screen.

## Components
| Component | Quantity | Purpose |
|---|---:|---|
| Arduino Mega 2560 | 1 | Main controller (actual build) |
| 16×2 LCD with I2C backpack | 1 | Game display |
| Momentary push button | 1 | Start, jump and restart |
| Passive buzzer | 1 | Sound effects |
| Breadboard | 1 | Convenient connections |
| Jumper wires | As required | Wiring |

## Circuit diagrams
### Arduino Mega 2560 — actual build
![Arduino Mega circuit diagram](circuit-mega.png)

### Arduino Uno — alternative build
![Arduino Uno circuit diagram](circuit-uno.png)

## Connections
### Arduino Mega 2560
| Module terminal | Arduino pin |
|---|---|
| LCD VCC | 5V |
| LCD GND | GND |
| LCD SDA | 20 (SDA) |
| LCD SCL | 21 (SCL) |
| Push button, one side | D2 |
| Push button, other side | GND |
| Passive buzzer (+) | D10 |
| Passive buzzer (−) | GND |

### Arduino Uno (alternative)
| Module terminal | Arduino pin |
|---|---|
| LCD VCC | 5V |
| LCD GND | GND |
| LCD SDA | A4 (SDA) |
| LCD SCL | A5 (SCL) |
| Push button, one side | D2 |
| Push button, other side | GND |
| Passive buzzer (+) | D10 |
| Passive buzzer (−) | GND |

**Important:** Mega uses pins 20/21 for I2C; Uno uses A4/A5. The button and buzzer pins stay the same. The sketch uses `Wire`, which selects the board's hardware I2C pins.

## How it works
1. On power-up, the LCD displays the RootVestors Dino Game start screen.
2. A button press starts the game.
3. During play, a button press moves the dinosaur to the upper LCD row for a fixed jump duration.
4. The cactus moves from right to left. When it leaves the screen, it reappears at the right and the score increases.
5. The obstacle movement interval decreases as the score rises, down to a minimum delay.
6. If the cactus reaches the dinosaur's column while the dinosaur is on the ground, the game-over screen displays the score. Press the button to restart.

## Software setup
1. Install Arduino IDE.
2. Install a compatible **LiquidCrystal_I2C** library using Library Manager.
3. Open `Dino_Game.ino`.
4. Confirm the LCD I2C address. This sketch uses `0x27`; some modules use `0x3F`. If needed, change `LiquidCrystal_I2C lcd(0x27, 16, 2);` accordingly.
5. Select **Arduino Mega or Mega 2560** for the actual build, or **Arduino Uno** for the alternative.
6. Select the correct COM port and upload.

## Troubleshooting
| Problem | What to check |
|---|---|
| `LiquidCrystal_I2C.h` not found | Install a compatible LiquidCrystal_I2C library. |
| Backlight on, no readable text | Adjust the blue contrast trimmer on the I2C backpack. |
| LCD blank | Check 5V/GND and SDA/SCL; try address `0x3F` if `0x27` fails. |
| Button not responding | Ensure the button bridges the breadboard centre gap and connects D2 to GND. |
| Buzzer silent | Check polarity and use a passive buzzer compatible with `tone()`. |

## Code
The complete Arduino sketch is in [`Dino_Game.ino`](Dino_Game.ino).

## Documentation
See [`Project-Documentation.pdf`](Project-Documentation.pdf) for the detailed project guide, including both board wiring references.

## Notes and possible improvements
The current version uses one cactus at a time, a fixed-duration jump and a simple single-column collision check. These are intentionally basic game mechanics and can be extended with additional obstacles, high-score storage or more advanced movement.

## Video
Youtube video (https://youtube.com/shorts/4i7tiZ8POdI?si=zK7iAf5rum0kF-yU)


