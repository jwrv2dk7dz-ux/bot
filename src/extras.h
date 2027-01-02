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

// leap, duck out of sight, then peek to check it's safe
void drawStartle() {
  unsigned long t = millis() - extraStart;
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);

  if (t < 800) {  // leap!
    int jump = (int)(60 * sinf(PI * min((int)t, 600) / 600.0f));
    int shake = (t / 50) % 2 ? 5 : -5;
    for (int cx : {leftEyeX, rightEyeX})
      canvas->fillRoundRect(cx - 37 + shake, 180 - jump, 74, 130, 26, COLOR_IDLE);
    canvas->fillEllipse(233 + shake, 360 - jump, 24, 32, COLOR_IDLE);
    canvas->setTextColor(0xFE60);
    canvas->setTextSize(8);
    canvas->setCursor(365, 100); canvas->print("!");
    canvas->setTextSize(5);
    canvas->setCursor(70, 120); canvas->print("!");
  } else {
    int top;        // top of his eyes; the ledge is at 390
    int look = 0;
    if (t < 1050) top = 180 + (int)(t - 800);           // drop
    else if (t < 1600) top = 470;                       // hiding
    else if (t < 2000) top = 430 - (int)(t - 1600) / 5; // creep up
    else if (t < 3100) {                                // look left, right
      top = 350;
      look = t < 2350 ? -24 : (t < 2750 ? 24 : 0);
    } else top = 350 - (int)(t - 3100) * 154 / 400;     // all clear
    for (int cx : {leftEyeX, rightEyeX})
      canvas->fillRoundRect(cx - 37 + look, top, 74, 110, 22, COLOR_IDLE);
    if (t < 3100) {
      canvas->fillRect(0, 390, 466, 76, COLOR_BG);  // behind the ledge
      canvas->fillRect(40, 390, 386, 7, COLOR_DIM);
      if (t > 1600) {  // little hands gripping it
        canvas->fillEllipse(90, 392, 28, 15, COLOR_IDLE);
        canvas->fillEllipse(376, 392, 28, 15, COLOR_IDLE);
      }
      if (t > 1200 && t < 2750) {
        canvas->setTextColor(0xFE60);
        canvas->setTextSize(7);
        canvas->setCursor(215, 190); canvas->print("?");
      }
    }
  }
  canvas->setRotation(0);
  canvas->flush();
}

void startleBegin() {
  extraStart = millis();
  drawStartle();
  sweep(900, 2800, 120);  // eep!
}

// redraws the current one; returns true when it has finished
bool updateExtra(void (*draw)(), unsigned long length) {
  static unsigned long last = 0;
  unsigned long now = millis();
  if (now - extraStart >= length) return true;
  if (now - last >= 40) { last = now; draw(); }
  return false;
}
