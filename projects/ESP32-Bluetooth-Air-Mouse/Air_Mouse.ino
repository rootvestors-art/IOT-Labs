#include <Wire.h>
#include <HijelHID_BLEMouse.h>
#include <math.h>

#define MPU_ADDR 0x68
#define LEFT_BUTTON 18
#define RIGHT_BUTTON 19

HijelBLEMouse mouse("ESP32 Air Mouse", "DIY Air Mouse", 100, 3);

// Live settings (defaults)
float sensitivity = 20.0;
float deadzone = 2.0;
float smoothing = 0.35;
bool invertX = true;
bool invertY = true;
bool swapAxes = false;

// Cursor X uses gyro Z; cursor Y uses gyro X
const int xAxis = 2;
const int yAxis = 0;

float gyroBias[3] = {0, 0, 0};
float gyroRate[3] = {0, 0, 0};
float filtered[3] = {0, 0, 0};
unsigned long lastMotionTime = 0;

const unsigned long DEBOUNCE_TIME = 25;
bool leftStableState = HIGH, rightStableState = HIGH;
bool leftLastReading = HIGH, rightLastReading = HIGH;
unsigned long leftTimer = 0, rightTimer = 0;

void writeMPU(byte reg, byte value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

bool readGyro() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x43);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADDR, (uint8_t)6) != 6) return false;

  int16_t rawX = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rawY = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rawZ = (int16_t)((Wire.read() << 8) | Wire.read());

  gyroRate[0] = rawX / 131.0f - gyroBias[0];
  gyroRate[1] = rawY / 131.0f - gyroBias[1];
  gyroRate[2] = rawZ / 131.0f - gyroBias[2];
  return true;
}

void calibrateGyro() {
  Serial.println("Keep the mouse still. Calibrating...");
  const int samples = 700;
  long sumX = 0, sumY = 0, sumZ = 0;

  for (int i = 0; i < samples; i++) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x43);
    if (Wire.endTransmission(false) == 0 &&
        Wire.requestFrom(MPU_ADDR, (uint8_t)6) == 6) {
      int16_t x = (int16_t)((Wire.read() << 8) | Wire.read());
      int16_t y = (int16_t)((Wire.read() << 8) | Wire.read());
      int16_t z = (int16_t)((Wire.read() << 8) | Wire.read());
      sumX += x; sumY += y; sumZ += z;
    }
    delay(3);
  }

  gyroBias[0] = (sumX / (float)samples) / 131.0f;
  gyroBias[1] = (sumY / (float)samples) / 131.0f;
  gyroBias[2] = (sumZ / (float)samples) / 131.0f;
  Serial.println("Calibration complete!");
}

void handleButton(int pin, bool &stableState, bool &lastReading,
                  unsigned long &timer, MouseButton button) {
  bool reading = digitalRead(pin);
  if (reading != lastReading) {
    timer = millis();
    lastReading = reading;
  }
  if (millis() - timer >= DEBOUNCE_TIME && reading != stableState) {
    stableState = reading;
    mouse.setButton(button, stableState == LOW);
  }
}

float applyDeadzone(float value) {
  return (fabs(value) < deadzone) ? 0.0f : value;
}

void showSettings() {
  Serial.println("\n--- AIR MOUSE SETTINGS ---");
  Serial.print("Sensitivity: "); Serial.println(sensitivity);
  Serial.print("Invert X: "); Serial.println(invertX ? "ON" : "OFF");
  Serial.print("Invert Y: "); Serial.println(invertY ? "ON" : "OFF");
  Serial.print("Deadzone: "); Serial.println(deadzone);
  Serial.print("Smoothing: "); Serial.println(smoothing);
  Serial.print("Swap axes: "); Serial.println(swapAxes ? "ON" : "OFF");
}

void showHelp() {
  Serial.println("\nCommands (Serial Monitor, 115200 baud, Newline):");
  Serial.println("S 20    sensitivity");
  Serial.println("X 1/0   invert/normal X");
  Serial.println("Y 1/0   invert/normal Y");
  Serial.println("D 2     deadzone");
  Serial.println("F 0.35 smoothing");
  Serial.println("P 1/0   swap axes on/off");
  Serial.println("R       print settings");
  Serial.println("H       help");
}

void readSerialCommands() {
  if (!Serial.available()) return;
  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toUpperCase();
  if (command.length() == 0) return;

  char type = command.charAt(0);
  float value = (command.length() > 1) ? command.substring(1).toFloat() : 0;

  switch (type) {
    case 'S':
      sensitivity = constrain(value, 1.0f, 80.0f);
      Serial.print("Sensitivity: "); Serial.println(sensitivity);
      break;
    case 'X':
      invertX = (value != 0);
      Serial.println(invertX ? "X inverted" : "X normal");
      break;
    case 'Y':
      invertY = (value != 0);
      Serial.println(invertY ? "Y inverted" : "Y normal");
      break;
    case 'D':
      deadzone = constrain(value, 0.0f, 10.0f);
      Serial.print("Deadzone: "); Serial.println(deadzone);
      break;
    case 'F':
      smoothing = constrain(value, 0.05f, 0.95f);
      Serial.print("Smoothing: "); Serial.println(smoothing);
      break;
    case 'P':
      swapAxes = (value != 0);
      Serial.println(swapAxes ? "Axes swapped" : "Normal axes");
      break;
    case 'R': showSettings(); break;
    case 'H': showHelp(); break;
    default: Serial.println("Unknown command. Enter H for help."); break;
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);

  pinMode(LEFT_BUTTON, INPUT_PULLUP);
  pinMode(RIGHT_BUTTON, INPUT_PULLUP);

  Wire.begin(21, 22);
  Wire.setClock(400000);

  writeMPU(0x6B, 0x00);    // Wake MPU6050
  delay(100);
  writeMPU(0x1A, 0x04);    // Digital low-pass filter
  writeMPU(0x1B, 0x00);    // Gyro range +/-250 degrees/second
  delay(100);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75);      // WHO_AM_I register
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, (uint8_t)1);
  if (!Wire.available() || Wire.read() != 0x68) {
    Serial.println("MPU6050 not detected at address 0x68!");
    while (true) delay(1000);
  }

  calibrateGyro();
  mouse.begin();
  lastMotionTime = micros();

  Serial.println("ESP32 Air Mouse ready. Pair it in Bluetooth settings.");
  showHelp();
  showSettings();
}

void loop() {
  readSerialCommands();

  handleButton(LEFT_BUTTON, leftStableState, leftLastReading,
               leftTimer, MouseButton::Left);
  handleButton(RIGHT_BUTTON, rightStableState, rightLastReading,
               rightTimer, MouseButton::Right);

  unsigned long currentTime = micros();
  float dt = (currentTime - lastMotionTime) / 1000000.0f;
  if (dt < 0.015f) return;
  if (dt > 0.08f) dt = 0.02f;
  lastMotionTime = currentTime;

  if (!readGyro()) return;

  for (int i = 0; i < 3; i++) {
    float rate = applyDeadzone(gyroRate[i]);
    filtered[i] += smoothing * (rate - filtered[i]);
  }

  if (mouse.isPaired()) {
    float movementX = filtered[xAxis] * dt * sensitivity;
    float movementY = filtered[yAxis] * dt * sensitivity;

    if (invertX) movementX = -movementX;
    if (invertY) movementY = -movementY;

    if (swapAxes) {
      float temp = movementX;
      movementX = movementY;
      movementY = temp;
    }

    int dx = constrain((int)round(movementX), -127, 127);
    int dy = constrain((int)round(movementY), -127, 127);
    if (dx != 0 || dy != 0) mouse.move(dx, dy);
  }

  delay(2);
}
