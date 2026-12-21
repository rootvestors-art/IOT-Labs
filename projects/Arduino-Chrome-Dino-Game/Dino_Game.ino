#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// I2C LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin connections
const int buttonPin = 2;
const int buzzerPin = 10;

// Dinosaur character
byte dino[8] = {
  B00000, B00111, B00111, B10111,
  B11100, B01111, B00101, B00101
};

// Cactus character
byte cactus[8] = {
  B00000, B00100, B10100, B10101,
  B11111, B00100, B00100, B00100
};

int dinoPos = 1;
int oldDinoPos = 1;
int cactusPos = 15;
int oldCactusPos = 15;
int score = 0;

bool isGameOver = false;
bool isJumping = false;
bool gameStarted = false;

unsigned long jumpTimer = 0;
const unsigned long jumpDuration = 350;

unsigned long previousMillis = 0;
int gameSpeed = 100;

// Debounced button press detector
bool buttonPressed() {
  static unsigned long lastDebounce = 0;
  static bool stableState = HIGH;
  static bool previousReading = HIGH;

  bool reading = digitalRead(buttonPin);

  if (reading != previousReading) {
    lastDebounce = millis();
    previousReading = reading;
  }

  if (millis() - lastDebounce > 40) {
    if (reading != stableState) {
      stableState = reading;
      if (stableState == LOW) return true;
    }
  }
  return false;
}

void showStartScreen() {
  lcd.clear();
  lcd.setCursor(2, 0);
  lcd.print("RootVestors");
  lcd.setCursor(3, 1);
  lcd.print("Dino Game");
}

void startGame() {
  score = 0;
  dinoPos = 1;
  oldDinoPos = 1;
  cactusPos = 15;
  oldCactusPos = 15;
  gameSpeed = 100;
  isJumping = false;
  isGameOver = false;
  gameStarted = true;
  previousMillis = millis();
  lcd.clear();
  tone(buzzerPin, 800, 150);
}

void showGameOver() {
  isGameOver = true;
  tone(buzzerPin, 200, 500);
  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print("GAME OVER");
  lcd.setCursor(2, 1);
  lcd.print("Score: ");
  lcd.print(score);
}

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, dino);
  lcd.createChar(1, cactus);
  showStartScreen();
}

void loop() {
  bool pressed = buttonPressed();

  // Wait for the start button
  if (!gameStarted) {
    if (pressed) startGame();
    return;
  }

  // Restart after game over
  if (isGameOver) {
    if (pressed) startGame();
    return;
  }

  unsigned long currentMillis = millis();

  // Jump
  if (pressed && !isJumping) {
    isJumping = true;
    dinoPos = 0;
    jumpTimer = currentMillis;
    tone(buzzerPin, 900, 100);
  }

  // End jump
  if (isJumping && currentMillis - jumpTimer >= jumpDuration) {
    isJumping = false;
    dinoPos = 1;
  }

  // Move cactus
  if (currentMillis - previousMillis >= (unsigned long)gameSpeed) {
    previousMillis = currentMillis;

    if (oldCactusPos >= 0 && oldCactusPos <= 15) {
      lcd.setCursor(oldCactusPos, 1);
      lcd.print(" ");
    }

    cactusPos--;
    if (cactusPos < 0) {
      cactusPos = 15;
      score++;
      gameSpeed = 100 - (score * 3);
      if (gameSpeed < 35) gameSpeed = 35;
      tone(buzzerPin, 1200, 50);
    }
  }

  // Clear old dinosaur position
  if (oldDinoPos != dinoPos) {
    lcd.setCursor(1, oldDinoPos);
    lcd.print(" ");
  }

  // Draw dinosaur
  lcd.setCursor(1, dinoPos);
  lcd.write(byte(0));

  // Draw cactus
  if (cactusPos >= 0 && cactusPos <= 15) {
    lcd.setCursor(cactusPos, 1);
    lcd.write(byte(1));
  }

  // Score at top-right
  lcd.setCursor(11, 0);
  lcd.print("S:");
  if (score < 10) lcd.print("0");
  lcd.print(score);

  // Collision detection
  if (cactusPos == 1 && dinoPos == 1) {
    showGameOver();
    return;
  }

  oldDinoPos = dinoPos;
  oldCactusPos = cactusPos;
}
