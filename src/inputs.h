#pragma once
#include <Wire.h>
#include <math.h>
#include "config.h"

// ---- Touch: a tap is detected from the interrupt line ----
volatile bool touchFlag = false;
void IRAM_ATTR onTouch() { touchFlag = true; }

void touchBegin() {
  pinMode(TP_RST, OUTPUT);
  digitalWrite(TP_RST, LOW);  delay(20);
  digitalWrite(TP_RST, HIGH); delay(100);
  pinMode(TP_INT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TP_INT), onTouch, FALLING);
}

bool tapped() {
  static unsigned long lastEdge = 0;
  if (!touchFlag) return false;
  touchFlag = false;
  unsigned long now = millis();
  bool isNew = now - lastEdge > 250;  // a held finger counts once
  lastEdge = now;
  return isNew;
}

// Finger position as you see the screen (CST9217)
bool readTouch(int &x, int &y) {
  uint8_t b[15] = {0};
  Wire.beginTransmission(0x5A);
  Wire.write(0xD0); Wire.write(0x00);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(0x5A, 15) != 15) return false;
  for (int i = 0; i < 15; i++) b[i] = Wire.read();
  Wire.beginTransmission(0x5A);
  Wire.write(0xD0); Wire.write(0x00); Wire.write(0xAB);
  Wire.endTransmission();
  if (b[6] != 0xAB || (b[5] & 0x7F) == 0 || (b[0] & 0x0F) != 0x06) return false;
  int rawX = (b[1] << 4) | (b[3] >> 4);
  int rawY = (b[2] << 4) | (b[3] & 0x0F);
  x = 466 - rawY;
  y = rawX;
  return true;
}

// ---- Button: returns 0, 1 (single) or 2 (double) ----
void buttonBegin() {
  pinMode(BTN_BOOT, INPUT_PULLUP);
  pinMode(BTN_EXT, INPUT_PULLUP);
}

int buttonPresses() {
  static bool stable = false, lastRaw = false;
  static unsigned long changed = 0, lastPress = 0;
  static int count = 0;
  unsigned long now = millis();
  bool raw = digitalRead(BTN_BOOT) == LOW || digitalRead(BTN_EXT) == LOW;
  if (raw != lastRaw) { lastRaw = raw; changed = now; }
  if (raw != stable && now - changed >= 30) {  // debounce
    stable = raw;
    if (stable) { count++; lastPress = now; }
  }
  if (count && !stable && now - lastPress > 350) {
    int result = count > 1 ? 2 : 1;
    count = 0;
    return result;
  }
  return 0;
}

// ---- Tilt: QMI8658 accelerometer ----
uint8_t imuAddr = 0x6B;
bool imuOk = false;
float refX, refY, refZ;

void imuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

bool imuRead(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(imuAddr, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

// returns a unit vector pointing along gravity
bool readGravity(float &x, float &y, float &z) {
  uint8_t b[6];
  if (!imuRead(0x35, b, 6)) return false;
  x = (int16_t)(b[0] | (b[1] << 8));
  y = (int16_t)(b[2] | (b[3] << 8));
  z = (int16_t)(b[4] | (b[5] << 8));
  float m = sqrtf(x * x + y * y + z * z);
  if (m < 1) return false;
  x /= m; y /= m; z /= m;
  return true;
}

void imuBegin() {
  uint8_t id = 0;
  if (!imuRead(0x00, &id, 1) || id != 0x05) { imuAddr = 0x6A; imuRead(0x00, &id, 1); }
  if (id != 0x05) { Serial.println("IMU not found"); return; }
  imuWrite(0x02, 0x40);  // auto-increment
  imuWrite(0x03, 0x06);  // accel 2g, 125 Hz
  imuWrite(0x08, 0x01);  // accel on
  delay(100);
  imuOk = readGravity(refX, refY, refZ);  // boot position = upright
}

// true once when tilted over; re-arms only after being upright again
bool tiltedToSleep() {
  static unsigned long lastRead = 0, tiltStart = 0, uprightStart = 0;
  static bool armed = true;
  unsigned long now = millis();
  if (!imuOk || now - lastRead < 50) return false;
  lastRead = now;

  float x, y, z;
  if (!readGravity(x, y, z)) return false;
  float angle = acosf(constrain(x * refX + y * refY + z * refZ, -1.0f, 1.0f)) * 180.0f / PI;

  if (armed) {
    if (angle < SLEEP_ANGLE) tiltStart = 0;
    else if (!tiltStart) tiltStart = now;
    else if (now - tiltStart >= TILT_HOLD_MS) {
      armed = false; tiltStart = 0; uprightStart = 0;
      return true;
    }
  } else {
    if (angle > UPRIGHT_ANGLE) uprightStart = 0;
    else if (!uprightStart) uprightStart = now;
    else if (now - uprightStart >= REARM_MS) armed = true;
  }
  return false;
}
