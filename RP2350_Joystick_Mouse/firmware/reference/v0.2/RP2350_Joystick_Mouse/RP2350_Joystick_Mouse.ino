// v0.2 reconstructed from the original sketch and user-confirmed parameter changes.
#include <Arduino.h>
#include <Mouse.h>
#include <math.h>

// XIAO RP2350: D0/A0 = GPIO26, D1/A1 = GPIO27.
// Joystick VCC -> 3V3, GND -> GND.
constexpr int PIN_X = A0;
constexpr int PIN_Y = A1;

// User-adjustable parameters. Ranges are counts from the center.
constexpr bool ENABLE_MOUSE = true;
constexpr bool DEBUG_SERIAL = true;
constexpr bool INVERT_X = true;
constexpr bool INVERT_Y = false;
constexpr int X_NEG_RANGE = 1000;
constexpr int X_POS_RANGE = 1000;
constexpr int Y_NEG_RANGE = 1000;
constexpr int Y_POS_RANGE = 1000;
constexpr float DEADZONE = 0.07f;
constexpr float SPEED_CURVE = 2.5f;
constexpr float MAX_STEP = 5.0f;  // HID counts per report
constexpr float FILTER_ALPHA = 0.25f;
constexpr uint32_t SAMPLE_MS = 1;
constexpr uint32_t REPORT_MS = 8;
int usb_hid_poll_interval = 2;  // Pico SDK USB endpoint polling interval (ms)
constexpr uint32_t DEBUG_MS = 250;
constexpr int CAL_SAMPLES = 256;
constexpr int CAL_MAX_SPAN = 120;

float centerX = 0, centerY = 0;
float filteredX = 0, filteredY = 0;
float remainderX = 0, remainderY = 0;
int rawX = 0, rawY = 0;
int minX = 4095, maxX = 0, minY = 4095, maxY = 0;
bool calibrationOK = false;
uint32_t lastSample = 0, lastReport = 0, lastDebug = 0;

float normalizeAxis(float value, float center, int negRange, int posRange) {
  const float delta = value - center;
  return constrain(delta / (delta < 0 ? negRange : posRange), -1.0f, 1.0f);
}

void calibrateCenter() {
  uint32_t sumX = 0, sumY = 0;
  int loX = 4095, hiX = 0, loY = 4095, hiY = 0;
  for (int i = 0; i < CAL_SAMPLES; ++i) {
    int x = analogRead(PIN_X), y = analogRead(PIN_Y);
    sumX += x;
    sumY += y;
    loX = min(loX, x); hiX = max(hiX, x);
    loY = min(loY, y); hiY = max(hiY, y);
    delay(2);
  }
  centerX = (float)sumX / CAL_SAMPLES;
  centerY = (float)sumY / CAL_SAMPLES;
  filteredX = centerX;
  filteredY = centerY;
  // Refuse movement on unstable or near-rail startup readings.
  calibrationOK = (hiX - loX <= CAL_MAX_SPAN) &&
                  (hiY - loY <= CAL_MAX_SPAN) &&
                  centerX > 200 && centerX < 3895 &&
                  centerY > 200 && centerY < 3895;
}

void sampleJoystick() {
  rawX = analogRead(PIN_X);
  rawY = analogRead(PIN_Y);
  minX = min(minX, rawX); maxX = max(maxX, rawX);
  minY = min(minY, rawY); maxY = max(maxY, rawY);
  filteredX += FILTER_ALPHA * (rawX - filteredX);
  filteredY += FILTER_ALPHA * (rawY - filteredY);
}

void stopMovement() {
  remainderX = 0;
  remainderY = 0;
}

void reportMovement() {
  if (!ENABLE_MOUSE || !calibrationOK) return;

  // A raw reading back in the deadzone stops motion immediately.
  const float rx = normalizeAxis(rawX, centerX, X_NEG_RANGE, X_POS_RANGE);
  const float ry = normalizeAxis(rawY, centerY, Y_NEG_RANGE, Y_POS_RANGE);
  if (rx * rx + ry * ry <= DEADZONE * DEADZONE) {
    filteredX = centerX;
    filteredY = centerY;
    stopMovement();
    return;
  }

  float x = normalizeAxis(filteredX, centerX, X_NEG_RANGE, X_POS_RANGE);
  float y = normalizeAxis(filteredY, centerY, Y_NEG_RANGE, Y_POS_RANGE);
  if (INVERT_X) x = -x;
  if (INVERT_Y) y = -y;
  const float radius = sqrtf(x * x + y * y);
  if (radius <= DEADZONE) {
    stopMovement();
    return;
  }

  // Radial speed curve; diagonal speed is capped at the same maximum.
  const float t = constrain((radius - DEADZONE) / (1.0f - DEADZONE), 0.0f, 1.0f);
  const float speed = MAX_STEP * powf(t, SPEED_CURVE);
  remainderX += (x / radius) * speed;
  remainderY += (y / radius) * speed;
  const int dx = (int)remainderX;
  const int dy = (int)remainderY;
  remainderX -= dx;
  remainderY -= dy;
  if (dx != 0 || dy != 0) Mouse.move(dx, dy, 0);
}

void printDebug() {
  if (!DEBUG_SERIAL || !Serial) return;
  Serial.print("X="); Serial.print(rawX);
  Serial.print(" Y="); Serial.print(rawY);
  Serial.print(" CX="); Serial.print(centerX, 1);
  Serial.print(" CY="); Serial.print(centerY, 1);
  Serial.print(" Xmin="); Serial.print(minX);
  Serial.print(" Xmax="); Serial.print(maxX);
  Serial.print(" Ymin="); Serial.print(minY);
  Serial.print(" Ymax="); Serial.print(maxY);
  Serial.print(" CAL="); Serial.println(calibrationOK ? "OK" : "FAIL");
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  delay(500);  // Keep joystick untouched for about 1 second at power-up.
  calibrateCenter();
  if (ENABLE_MOUSE && calibrationOK) Mouse.begin();
  lastSample = lastReport = lastDebug = millis();
}

void loop() {
  const uint32_t now = millis();
  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;
    sampleJoystick();
  }
  if (now - lastReport >= REPORT_MS) {
    lastReport = now;
    reportMovement();
  }
  if (now - lastDebug >= DEBUG_MS) {
    lastDebug = now;
    printDebug();
  }
  delay(1);
}
