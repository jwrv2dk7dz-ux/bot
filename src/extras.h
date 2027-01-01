#pragma once
#include <initializer_list>
#include "display.h"
#include "audio.h"
#include "inputs.h"

// ---- Startle: raise this if he's too jumpy, lower it if he never reacts ----
const int STARTLE_LEVEL = 2500;
unsigned long noiseQuietUntil = 0;

bool loudNoise() {
  static int16_t buf[512];
  static float background = 300;
  static unsigned long lastStartle = 0, lastReport = 0;
  static int loudestSeen = 0;
  size_t got = i2s.readBytes((char *)buf, sizeof(buf));
  int n = got / 4;
  if (n == 0) return false;
  long mean = 0;
  for (int i = 0; i < 2 * n; i++) mean += buf[i];
  mean /= 2 * n;
  int peak = 0;
  for (int i = 0; i < 2 * n; i++) peak = max(peak, (int)labs(buf[i] - mean));  // both mics
  unsigned long now = millis();
  bool ownSound = now - lastSoundAt < 1500;
  if (!ownSound) loudestSeen = max(loudestSeen, peak);
  if (now - lastReport > 2000) {  // for tuning in the serial monitor
    Serial.printf("MIC peak %d, room %d\n", loudestSeen, (int)background);
    lastReport = now;
    loudestSeen = 0;
  }
  bool loud = peak > STARTLE_LEVEL && peak > background * 4 && !ownSound &&
              (long)(now - noiseQuietUntil) >= 0 && (!lastStartle || now - lastStartle > 10000);
  if (!ownSound) background = background * 0.98f + peak * 0.02f;
  if (loud) { lastStartle = now; Serial.printf("STARTLE: %d\n", peak); }
  return loud;
}

// ---- Drawing (x, y as you see the screen) ----
// a thick, round-ended ^ arch
void arch(int cx, int cy) {
  for (int i = -48; i <= 48; i += 3) {
    float f = i / 48.0f;
    canvas->fillCircle(cx + i, cy - 20 + (int)(34 * f * f), 12, COLOR_IDLE);
  }
}

unsigned long extraStart = 0, petUntil = 0;

// blushy nuzzle: leans towards your finger and snuggles side to side
void drawPet() {
  static float leanX = 0, leanY = 0;
  unsigned long t = millis() - extraStart;
  float wantX = 0, wantY = 0;
  if (fingerHeld && tapHasPos) {
    wantX = constrain((tapX - 233) / 5, -34, 34);
    wantY = constrain((tapY - 233) / 8, -18, 18);
  }
  leanX += (wantX - leanX) * 0.2f;
  leanY += (wantY - leanY) * 0.2f;
  int x = (int)(leanX + 10 * sinf(t / 180.0f));
  int y = (int)(leanY + 4 * sinf(t / 90.0f));
  int blush = min(36, 8 + (int)t / 20);

  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  arch(155 + x, 230 + y);
  arch(311 + x, 230 + y);
  canvas->fillEllipse(130 + x, 297 + y, blush, blush / 2, 0xBA90);  // cheeks
  canvas->fillEllipse(336 + x, 297 + y, blush, blush / 2, 0xBA90);
  for (int i = -20; i <= 20; i += 2) {  // little smile
    float f = i / 20.0f;
    canvas->fillCircle(233 + x + i, 335 + y - (int)(15 * f * f), 5, COLOR_IDLE);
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
