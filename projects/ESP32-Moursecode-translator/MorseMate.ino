/*
  MORSEMATE - ESP32 Morse Code Translator
  Stage 1: Two-button input + SSD1306 I2C OLED

  Hardware:
    ESP32 DevKit V1
    0.96-inch 128x64 SSD1306 I2C OLED
    Dot button:  GPIO 18 to GND
    Dash button: GPIO 19 to GND
    OLED: VDD->3V3, GND->GND, SCK->GPIO22, SDA->GPIO21

  Controls:
    Tap GPIO18: add dot (.)
    Tap GPIO19: add dash (-)
    Wait 1 second: decode current letter
    Wait 3 seconds after the last input: add word space
    Hold BOTH buttons 1-3 seconds: insert a word space
    Hold BOTH buttons for 3 seconds: clear message

  Libraries:
    Adafruit GFX Library
    Adafruit SSD1306
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

#define DOT_PIN 18
#define DASH_PIN 19

const unsigned long DEBOUNCE_MS = 35;
const unsigned long LETTER_GAP_MS = 1000;
const unsigned long WORD_GAP_MS = 3000;
const unsigned long BOTH_SPACE_MS = 1000;
const unsigned long BOTH_CLEAR_MS = 3000;

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET
);

const char *morseTable[] = {
  ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---",
  "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-",
  "..-", "...-", ".--", "-..-", "-.--", "--..",
  "-----", ".----", "..---", "...--", "....-",
  ".....", "-....", "--...", "---..", "----."
};

const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

String currentMorse = "";
String messageText = "";

struct DebouncedButton {
  uint8_t pin;
  bool stableState;
  bool lastRawState;
  unsigned long lastChange;
  bool pressedEvent;
};

DebouncedButton dotButton  = {DOT_PIN, HIGH, HIGH, 0, false};
DebouncedButton dashButton = {DASH_PIN, HIGH, HIGH, 0, false};

unsigned long lastSymbolTime = 0;
unsigned long lastMessageActivity = 0;

bool bothHeld = false;
bool bothSpaceDone = false;
bool bothClearDone = false;
unsigned long bothPressedAt = 0;

void updateButton(DebouncedButton &button) {
  bool raw = digitalRead(button.pin);
  button.pressedEvent = false;
  if (raw != button.lastRawState) {
    button.lastRawState = raw;
    button.lastChange = millis();
  }

  if ((millis() - button.lastChange) >= DEBOUNCE_MS &&
      raw != button.stableState) {
    button.stableState = raw;
    if (button.stableState == LOW) {
      button.pressedEvent = true;
    }
  }
}

char decodeMorse(const String &code) {
  for (int i = 0; i < 36; i++) {
    if (code.equals(morseTable[i])) {
      return alphabet[i];
    }
  }
  return '?'; // Sequence not present in the table
}

void drawDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("MORSEMATE");
  display.setCursor(91, 0);
  display.print("STAGE 1");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 14);
  display.print("MORSE INPUT:");
  display.setTextSize(2);
  display.setCursor(0, 25);
  if (currentMorse.length() == 0) {
    display.print("_");
  } else {
    display.print(currentMorse);
  }

  display.setTextSize(1);
  display.setCursor(0, 46);
  display.print("TRANSLATION:");
  // Show the most recent 20 characters on the 128x64 screen.
  String visible = messageText;
  if (visible.length() > 20) {
    visible = visible.substring(visible.length() - 20);
  }
  display.setCursor(0, 56);
  display.print(visible);

  display.display();
}

void addSymbol(char symbol) {
  // Limit one Morse character to a maximum of 6 symbols.
  if (currentMorse.length() < 6) {
    currentMorse += symbol;
    lastSymbolTime = millis();
    lastMessageActivity = millis();
    drawDisplay();
    Serial.print("Morse input: ");
    Serial.println(currentMorse);
  }
}

void finishLetter() {
  if (currentMorse.length() == 0) return;

  char decoded = decodeMorse(currentMorse);
  messageText += decoded;

  Serial.print(currentMorse);
  Serial.print(" -> ");
  Serial.println(decoded);

  currentMorse = "";
  lastMessageActivity = millis();
  drawDisplay();
}

void addWordSpace() {
  if (currentMorse.length() > 0) {
    finishLetter();
  }

  if (messageText.length() > 0 &&
      messageText.charAt(messageText.length() - 1) != ' ') {
    messageText += ' ';
  }
  lastMessageActivity = millis();
  drawDisplay();
  Serial.println("Word space added");
}

void clearMessage() {
  currentMorse = "";
  messageText = "";
  lastSymbolTime = 0;
  lastMessageActivity = millis();
  drawDisplay();
  Serial.println("Message cleared");
}

void setup() {
  Serial.begin(115200);

  pinMode(DOT_PIN, INPUT_PULLUP);
  pinMode(DASH_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);
  Wire.setClock(100000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("SSD1306 initialization failed.");
    Serial.println("Check wiring, I2C address and OLED controller.");
    while (true) delay(100);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(12, 15);
  display.println("MORSEMATE");
  display.setTextSize(1);
  display.setCursor(20, 43);
  display.println("Morse translator");
  display.display();
  delay(1200);

  drawDisplay();
  Serial.println("MorseMate Stage 1 ready.");
}

void loop() {
  updateButton(dotButton);
  updateButton(dashButton);

  unsigned long now = millis();
  bool dotDown = (dotButton.stableState == LOW);
  bool dashDown = (dashButton.stableState == LOW);

  // Combined-button gestures take priority over individual button events.
  if (dotDown && dashDown) {
    if (!bothHeld) {
      bothHeld = true;
      bothSpaceDone = false;
      bothClearDone = false;
      bothPressedAt = now;
    }

    unsigned long heldFor = now - bothPressedAt;

    if (heldFor >= BOTH_CLEAR_MS && !bothClearDone) {
      clearMessage();
      bothClearDone = true;
      bothSpaceDone = true;
    } else if (heldFor >= BOTH_SPACE_MS && !bothSpaceDone) {
      addWordSpace();
      bothSpaceDone = true;
    }
    return;
  }

  if (bothHeld) {
    bothHeld = false;
    return; // Ignore release transition after a combined gesture.
  }

  // A short individual press adds exactly one symbol.
  if (dotButton.pressedEvent) addSymbol('.');
  if (dashButton.pressedEvent) addSymbol('-');

  // Finish a letter after 1 second with no new symbol.
  if (currentMorse.length() > 0 &&
      now - lastSymbolTime >= LETTER_GAP_MS) {
    finishLetter();
  }

  // Add a word gap after 3 seconds without message activity.
  if (messageText.length() > 0 &&
      currentMorse.length() == 0 &&
      now - lastMessageActivity >= WORD_GAP_MS) {
    if (messageText.charAt(messageText.length() - 1) != ' ') {
      messageText += ' ';
      drawDisplay();
    }
    lastMessageActivity = now;
  }
}
