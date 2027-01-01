#pragma once
#include <initializer_list>
#include "display.h"
#include "audio.h"

// ---- Startle: raise this if he's too jumpy, lower it if he never reacts ----
const int STARTLE_LEVEL = 5000;
unsigned long noiseQuietUntil = 0;

bool loudNoise() {
  static int16_t buf[512];
  static float background = 300;
  static unsigned long lastStartle = 0;
  size_t got = i2s.readBytes((char *)buf, sizeof(buf));
  int n = got / 4;
  if (n == 0) return false;
  long mean = 0, level = 0;
  for (int i = 0; i < n; i++) mean += buf[2 * i];
  mean /= n;
  for (int i = 0; i < n; i++) level += labs(buf[2 * i] - mean);
  level /= n;
  unsigned long now = millis();
  bool ownSound = now - lastSoundAt < 1500;
  bool loud = level > STARTLE_LEVEL && level > background * 5 && !ownSound &&
              (long)(now - noiseQuietUntil) >= 0 && (!lastStartle || now - lastStartle > 30000);
  if (!ownSound) background = background * 0.98f + level * 0.02f;
  if (loud) { lastStartle = now; Serial.printf("STARTLE: %ld\n", level); }
  return loud;
}

// ---- Drawing (x, y as you see the screen) ----
// a thick ^ arch, tipped by "tilt" pixels towards the middle
void arch(int cx, int cy, int w, int tilt, uint16_t c) {
  for (int i = -w; i <= w; i += 3) {
    float f = (float)i / w;
    canvas->fillCircle(cx + i, cy - 38 + (int)(70 * f * f + tilt * f), 12, c);
  }
}
void sparkle(int x, int y, int s) {
  canvas->fillRect(x - s, y - 1, 2 * s + 1, 3, 0xFFFF);
  canvas->fillRect(x - 1, y - s, 3, 2 * s + 1, 0xFFFF);
}

unsigned long extraStart = 0, petUntil = 0;

void drawPet() {
  unsigned long t = millis() - extraStart;
  int w = min(56, 30 + (int)t / 12);
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  arch(leftEyeX, 251, w, 9, COLOR_IDLE);
  arch(rightEyeX, 251, w, -9, COLOR_IDLE);
  const int sx[6] = {80, 140, 233, 320, 390, 250}, sy[6] = {180, 120, 150, 110, 190, 350};
  for (int i = 0; i < 6; i++) {
    int s = (int)((t / 60 + i * 5) % 16);
    if (s < 12) sparkle(sx[i], sy[i], 4 + (s < 6 ? s : 12 - s) * 2);
  }
  canvas->setRotation(0);
  canvas->flush();
}
void purr() { for (int i = 0; i < 6; i++) sweep(900 + i * 220, 1200 + i * 240, 45); }

void petBegin() {
  extraStart = millis();
  petUntil = extraStart + 2000;
  drawPet();
  purr();
}

void drawStretch() {
  unsigned long t = millis() - extraStart;
  int up = (int)(60 * fabsf(sinf(t / 700.0f)));
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  for (int cx : {leftEyeX, rightEyeX})  // eyes squeeze as he reaches
    canvas->fillRoundRect(cx - 42, 235 - up / 4, 84, 70 - up, 5, COLOR_IDLE);
  for (int side = -1; side <= 1; side += 2) {  // arms
    for (int k = 0; k <= 20; k++)
      canvas->fillCircle(233 + side * (150 + k * 2), 300 - k * (3 + up) / 14, 9, COLOR_IDLE);
  }
  canvas->setTextSize(5);
  canvas->setTextColor(COLOR_EYE);
  canvas->setCursor(233 - 8 * 15, 360);
  canvas->print("STRETCH!");
  canvas->setRotation(0);
  canvas->flush();
}

void stretchBegin() {
  extraStart = millis();
  drawStretch();
  sweep(500, 1400, 300);
  sweep(1400, 900, 150);
}

void drawStartle() {
  unsigned long t = millis() - extraStart;
  bool blink = (t > 400 && t < 470) || (t > 560 && t < 630);
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  for (int cx : {leftEyeX, rightEyeX}) {
    if (blink) canvas->fillRect(cx - 14, 249, 28, 5, COLOR_IDLE);
    else canvas->fillCircle(cx, 251, t < 700 ? 14 : 14 + (int)(t - 700) / 7, COLOR_IDLE);
  }
  canvas->setRotation(0);
  canvas->flush();
}

// redraws the current one; returns true when it has finished
bool updateExtra(void (*draw)(), unsigned long length) {
  static unsigned long last = 0;
  unsigned long now = millis();
  if (now - extraStart >= length) return true;
  if (now - last >= 40) { last = now; draw(); }
  return false;
}
