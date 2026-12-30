/*
  SOUND VISUALIZER — Arduino Mega 2560
  8-LED sound-level indicator + animated 16-bar OLED display

  Hardware:
    Arduino Mega 2560
    KY-038 microphone module  (AO → A0, VCC → 5V, GND → GND)
    0.96-inch 128×64 SSD1306 I2C OLED (VDD → 3.3V/5V, GND, SCK → D21, SDA → D20)
    8 × LEDs with individual 220Ω–330Ω resistors on pins 22–29

  Serial commands (115200 baud, Newline):
    S=<1–30>   Set sensitivity
    F=<0–100>  Set noise floor
    M=<20–1023> Set full scale
    H          Print help

  Libraries:
    Adafruit GFX Library
    Adafruit SSD1306
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <stdlib.h>

#define MIC_PIN A0

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

// 8 physical LEDs - Arduino Mega
const byte ledPins[8] = {
  22, 23, 24, 25, 26, 27, 28, 29
};

// Adjustable settings
int sensitivity = 4;
int noiseFloor = 6;
int vuMax = 160;

// OLED
Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// Sound variables
float smoothLevel = 0;
int vuLevel = 0;

// OLED visualizer
const byte NUM_BARS = 16;

float displayBars[NUM_BARS] = {0};
float peakBars[NUM_BARS] = {0};

const float barWeights[NUM_BARS] = {
  0.45, 0.60, 0.78, 0.95,
  0.75, 1.00, 0.88, 0.68,
  0.82, 0.94, 0.70, 0.55,
  0.85, 0.68, 0.48, 0.38
};

float animationPhase = 0;

// Serial control
char commandBuffer[24];
byte commandIndex = 0;

unsigned long lastPrint = 0;
unsigned long lastPeakUpdate = 0;

// ====================================
// SETUP
// ====================================

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < 8; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }

  Wire.begin();

  if (!display.begin(
      SSD1306_SWITCHCAPVCC,
      OLED_ADDRESS)) {
    Serial.println("OLED ERROR!");
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(2);
  display.setCursor(5, 20);
  display.println("SOUND");
  display.setCursor(5, 40);
  display.println("VISUALIZER");
  display.display();

  delay(1500);
  printHelp();
}

// ====================================
// SERIAL COMMANDS
// ====================================

void printHelp() {
  Serial.println();
  Serial.println("===== SOUND VISUALIZER =====");
  Serial.println("S=5    : Sensitivity");
  Serial.println("F=8    : Noise floor");
  Serial.println("M=160  : Full scale");
  Serial.println("H      : Help");
  Serial.println("============================");
}

void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\r') {
      continue;
    }

    if (c == '\n') {
      commandBuffer[commandIndex] = '\0';

      if (commandIndex > 0) {
        if (commandBuffer[0] == 'S' ||
            commandBuffer[0] == 's') {
          sensitivity = constrain(
            atoi(commandBuffer + 2), 1, 30
          );
          Serial.print("Sensitivity = ");
          Serial.println(sensitivity);
        }
        else if (commandBuffer[0] == 'F' ||
                 commandBuffer[0] == 'f') {
          noiseFloor = constrain(
            atoi(commandBuffer + 2), 0, 100
          );
          Serial.print("Noise floor = ");
          Serial.println(noiseFloor);
        }
        else if (commandBuffer[0] == 'M' ||
                 commandBuffer[0] == 'm') {
          vuMax = constrain(
            atoi(commandBuffer + 2), 20, 1023
          );
          Serial.print("Full scale = ");
          Serial.println(vuMax);
        }
        else if (commandBuffer[0] == 'H' ||
                 commandBuffer[0] == 'h') {
          printHelp();
        }
        else {
          Serial.println("Invalid command. Type H.");
        }
      }

      commandIndex = 0;
    }
    else if (commandIndex < sizeof(commandBuffer) - 1) {
      commandBuffer[commandIndex++] = c;
    }
  }
}

// ====================================
// MICROPHONE READING
// ====================================

void readSound() {
  int signalMin = 1023;
  int signalMax = 0;

  unsigned long startTime = micros();

  while (micros() - startTime < 25000) {
    int sample = analogRead(MIC_PIN);

    if (sample < signalMin)
      signalMin = sample;

    if (sample > signalMax)
      signalMax = sample;
  }

  int rawSound = signalMax - signalMin;
  int sound = max(0, rawSound - noiseFloor);

  float amplified = sound * sensitivity;
  float target = amplified * 8.0 / vuMax;
  target = constrain(target, 0, 8);

  if (target > smoothLevel) {
    smoothLevel += (target - smoothLevel) * 0.55;
  }
  else {
    smoothLevel *= 0.72;
  }

  if (smoothLevel < 0.45) {
    smoothLevel = 0;
  }

  vuLevel = constrain((int)smoothLevel, 0, 8);

  if (millis() - lastPrint >= 150) {
    Serial.print("RAW=");
    Serial.print(rawSound);
    Serial.print(" | VU=");
    Serial.print(smoothLevel, 1);
    Serial.print("/8 | Sensitivity=");
    Serial.println(sensitivity);
    lastPrint = millis();
  }
}

// ====================================
// PHYSICAL LED VU METER
// ====================================

void updateLEDs() {
  for (int i = 0; i < 8; i++) {
    digitalWrite(
      ledPins[i],
      (i < vuLevel) ? HIGH : LOW
    );
  }
}

// ====================================
// OLED SOUND VISUALIZER
// ====================================

void drawVisualizer() {
  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("SOUND VISUALIZER");

  display.setCursor(105, 0);
  display.print(vuLevel);

  display.drawLine(0, 11, 127, 11, WHITE);

  animationPhase += 0.12;

  for (int i = 0; i < NUM_BARS; i++) {
    float wave =
      0.90 + 0.10 * sin(animationPhase + i * 0.55);

    float target =
      smoothLevel * 4.6 * barWeights[i] * wave;

    target = constrain(target, 0, 43);

    if (target > displayBars[i]) {
      displayBars[i] +=
        (target - displayBars[i]) * 0.55;
    }
    else {
      displayBars[i] *= 0.82;
    }

    if (displayBars[i] > peakBars[i]) {
      peakBars[i] = displayBars[i];
    }

    int x = 2 + i * 8;
    int baseY = 61;
    int height = (int)displayBars[i];

    if (height > 0) {
      display.fillRect(
        x, baseY - height, 5, height, WHITE
      );
    }

    int peakY = baseY - (int)peakBars[i];

    if (peakBars[i] > 1) {
      display.drawLine(
        x, peakY, x + 5, peakY
      );
    }
  }

  if (millis() - lastPeakUpdate > 100) {
    for (int i = 0; i < NUM_BARS; i++) {
      if (peakBars[i] > 0) {
        peakBars[i] -= 1.0;
      }
      if (peakBars[i] < 0) {
        peakBars[i] = 0;
      }
    }
    lastPeakUpdate = millis();
  }

  display.drawLine(0, 62, 127, 62, WHITE);
  display.display();
}

// ====================================
// MAIN LOOP
// ====================================

void loop() {
  handleSerial();
  readSound();
  updateLEDs();
  drawVisualizer();
}
