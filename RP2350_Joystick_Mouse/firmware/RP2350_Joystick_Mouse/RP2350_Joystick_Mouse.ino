// v0.5 DIAG3 | XIAO RP2350, Arduino-Pico, USB Stack: Pico SDK.
#include <Arduino.h>
#if !defined(ARDUINO_ARCH_RP2040) || defined(USE_TINYUSB) || defined(NO_USB)
#error "Use XIAO RP2350 with the Arduino-Pico core and USB Stack: Pico SDK"
#endif
#include <USB.h>
#include <CoreMutex.h>
#include "tusb.h"
#include <tusb-hid.h>
#include "class/hid/hid_device.h"
#include "Controls.h"
#include "DriftTracker.h"
#include <math.h>

// XIAO RP2350: D0/A0 = GPIO26, D1/A1 = GPIO27.
// Joystick VCC -> 3V3, GND -> GND.
constexpr int PIN_X = A0;
constexpr int PIN_Y = A1;

// User-adjustable parameters. Ranges are counts from the center.
constexpr bool ENABLE_MOUSE = true;
constexpr bool DEBUG_SERIAL = true;
constexpr bool INVERT_X = false;
constexpr bool INVERT_Y = true;
constexpr int X_NEG_RANGE = 1000;
constexpr int X_POS_RANGE = 1000;
constexpr int Y_NEG_RANGE = 1000;
constexpr int Y_POS_RANGE = 1000;
constexpr float DEADZONE = 0.07f;
constexpr float SPEED_CURVE = 2.5f;
// Match the R36S screen width on both axes to preserve diagonal angles.
// Set POINTER_SCALE to 1.0f for the original Full HD speed.
constexpr float POINTER_SCALE = 640.0f / 1920.0f;
constexpr float MAX_STEP = 5.0f * POINTER_SCALE;  // HID counts per report
static_assert(MAX_STEP > 0.0f && MAX_STEP <= 127.0f, "Invalid pointer speed for HID");
constexpr float FILTER_ALPHA = 0.25f;
constexpr uint32_t SAMPLE_MS = 1;
constexpr uint32_t REPORT_MS = 8;
int usb_hid_poll_interval = 8;  // Pico SDK USB endpoint polling interval (ms)
constexpr uint32_t DEBUG_MS = 250;
constexpr int CAL_SAMPLES = 256;
constexpr int CAL_MAX_SPAN = 120;
constexpr float MAX_SCROLL_PER_REPORT = 0.12f;  // 15 notches/s at 8 ms
Controls controls;
DriftTracker drift;
static const uint8_t mouseDescriptor[] = { TUD_HID_REPORT_DESC_MOUSE(HID_REPORT_ID(1)) };
uint8_t mouseHid = 0, deliveredButtons = 0;
int pendingWheel = 0;
bool scrollMode = false;
bool waitForNeutral = false;

// Cumulative since boot, including movement before opening the serial monitor.
struct HidDiagnostics {
  uint32_t attempts=0, queued=0, busy=0, rejected=0, lockMiss=0, maxSampleGapMs=0, usbDown=0;
  uint32_t pointerReports=0, scrollReports=0, suppressed=0;
  int dx=0, dy=0;
  uint8_t reportId=0;
} diag;

void beginMouse() {
  // Same descriptor/registration as Arduino-Pico Mouse, but expose its pan byte.
  USB.disconnect();
  mouseHid = USB.registerHIDDevice(mouseDescriptor, sizeof(mouseDescriptor), 20, 0x0002);
  USB.connect();
}

bool sendMouse(uint8_t buttons, int dx, int dy, int wheel, int pan) {
  ++diag.attempts;
  if (dx || dy) ++diag.pointerReports;
  if (wheel || pan) ++diag.scrollReports;
  CoreMutex lock(&USB.mutex);
  if (!lock) { ++diag.lockMiss; return false; }
  tud_task();
  // Check once per report. USB.HIDReady() can poll for 500 ms.
  const bool online = tud_ready();
  const bool ready = online && tud_hid_ready();
  bool sent = false;
  if (ready) {
    diag.reportId = USB.findHIDReportID(mouseHid);
    sent = tud_hid_mouse_report(diag.reportId, buttons, dx, dy, wheel, pan);
    if (sent) ++diag.queued;
    else ++diag.rejected;
  } else {
    ++diag.busy;
    if (!online) ++diag.usbDown;
  }
  tud_task();
  return sent;
}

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

void reportMovement(uint32_t now) {
  if (!ENABLE_MOUSE || !calibrationOK) return;

  const uint8_t buttons = controls.held & (Controls::Left | Controls::Right);
  const int tick = controls.wheelTick(now);
  if (tick) pendingWheel = tick;  // Never replay a burst of missed button ticks.
  if ((controls.held & (Controls::Up | Controls::Down)) == (Controls::Up | Controls::Down)) {
    pendingWheel = 0;
  }

  // Raw D6 suppresses pointer movement immediately; only debounced D6 scrolls.
  const bool nextMode = bool(controls.held & Controls::Scroll);
  const bool pointerSuppressed = bool((controls.raw | controls.held) & Controls::Scroll);
  const float rx = normalizeAxis(rawX, centerX, X_NEG_RANGE, X_POS_RANGE);
  const float ry = normalizeAxis(rawY, centerY, Y_NEG_RANGE, Y_POS_RANGE);
  const bool neutral = rx * rx + ry * ry <= DEADZONE * DEADZONE;
  if (pointerSuppressed) waitForNeutral = true;
  if (!pointerSuppressed && neutral) waitForNeutral = false;
  if (nextMode != scrollMode || neutral || (!nextMode && waitForNeutral)) {
    filteredX = centerX;
    filteredY = centerY;
    stopMovement();
  }
  const bool modeChanged = nextMode != scrollMode;
  scrollMode = nextMode;

  int dx = 0, dy = 0, pan = 0, stickWheel = 0;
  if (!neutral && !modeChanged && (scrollMode || !waitForNeutral)) {
    float x = normalizeAxis(filteredX, centerX, X_NEG_RANGE, X_POS_RANGE);
    float y = normalizeAxis(filteredY, centerY, Y_NEG_RANGE, Y_POS_RANGE);
    if (INVERT_X) x = -x;
    if (INVERT_Y) y = -y;
    const float radius = sqrtf(x * x + y * y);
    if (radius <= DEADZONE) {
      stopMovement();
    } else {
      const float t = constrain((radius - DEADZONE) / (1.0f - DEADZONE), 0.0f, 1.0f);
      const float step = (scrollMode ? MAX_SCROLL_PER_REPORT : MAX_STEP) * powf(t, SPEED_CURVE);
      remainderX += (x / radius) * step;
      remainderY += (y / radius) * step;
      const int ix = int(remainderX), iy = int(remainderY);
      remainderX -= ix;
      remainderY -= iy;
      if (scrollMode) { pan = ix; stickWheel = -iy; }
      else { dx = ix; dy = iy; }
    }
  }

  diag.dx = dx;
  diag.dy = dy;
  if (!neutral && (pointerSuppressed || waitForNeutral)) ++diag.suppressed;
  const int wheel = pendingWheel + stickWheel;
  if (buttons != deliveredButtons || dx || dy || wheel || pan) {
    if (sendMouse(buttons, dx, dy, wheel, pan)) {
      deliveredButtons = buttons;
      pendingWheel = 0;
    }
  } else if (pendingWheel && stickWheel == -pendingWheel) {
    pendingWheel = 0;  // Opposite vertical intentions cancel within this report.
  }
}

void printDebug() {
  if (!DEBUG_SERIAL || !Serial) return;
  Serial.print("DIAG3 ms="); Serial.print(millis());
  Serial.print(" CAL="); Serial.print(calibrationOK ? "OK" : "FAIL");
  Serial.print(" X="); Serial.print(rawX);
  Serial.print(" Y="); Serial.print(rawY);
  Serial.print(" CX="); Serial.print(centerX, 1);
  Serial.print(" CY="); Serial.print(centerY, 1);
  Serial.print(" D2-6=");
  for (int i=0; i<5; ++i) Serial.print((controls.raw >> i) & 1);
  Serial.print(" held="); Serial.print(int(controls.held));
  Serial.print(" scroll="); Serial.print(int(scrollMode));
  Serial.print(" wait="); Serial.print(int(waitForNeutral));
  Serial.print(" blocked="); Serial.print(diag.suppressed);
  Serial.print(" dx="); Serial.print(diag.dx);
  Serial.print(" dy="); Serial.print(diag.dy);
  Serial.print(" move="); Serial.print(diag.pointerReports);
  Serial.print(" wheel="); Serial.print(diag.scrollReports);
  Serial.print(" try="); Serial.print(diag.attempts);
  Serial.print(" id="); Serial.print(int(diag.reportId));
  Serial.print(" queued="); Serial.print(diag.queued);
  Serial.print(" notReady="); Serial.print(diag.busy);
  Serial.print(" reject="); Serial.print(diag.rejected);
  Serial.print(" lockMiss="); Serial.print(diag.lockMiss);
  Serial.print(" usbDown="); Serial.print(diag.usbDown);
  Serial.print(" hidBusy="); Serial.print(diag.busy - diag.usbDown);
  Serial.print(" maxSampleGapMs="); Serial.println(diag.maxSampleGapMs);
}

void setup() {
  controls.begin();
  Serial.begin(115200);
  analogReadResolution(12);
  delay(500);  // Keep joystick untouched for about 1 second at power-up.
  calibrateCenter();
  if (calibrationOK) drift.begin(centerX, centerY);
  if (ENABLE_MOUSE && calibrationOK) beginMouse();
  lastSample = lastReport = lastDebug = millis();
}

void loop() {
  const uint32_t now = millis();
  controls.poll(now);
  if (now - lastSample >= SAMPLE_MS) {
    const uint32_t gap = now - lastSample;
    if (gap > diag.maxSampleGapMs) diag.maxSampleGapMs = gap;
    lastSample = now;
    sampleJoystick();
    if (calibrationOK) drift.update(now, rawX, rawY, controls.busy(), centerX, centerY);
  }
  if (now - lastReport >= REPORT_MS) {
    lastReport = now;
    reportMovement(now);
  }
  if (now - lastDebug >= DEBUG_MS) {
    lastDebug = now;
    printDebug();
  }
  delay(1);
}
