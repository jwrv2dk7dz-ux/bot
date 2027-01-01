#pragma once
#include "display.h"
#include "audio.h"

unsigned long dizzyUntil = 0;

void drawDizzy() {
  float phase = millis() / 90.0f;
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  for (int side = 0; side < 2; side++) {  // spiral eyes
    int cx = side ? rightEyeX : leftEyeX;
    for (float a = 0; a < 4 * PI; a += 0.2f) {
      float r = 3 + a * 4, t = (side ? -a : a) + (side ? -phase : phase);
      canvas->fillCircle(cx + r * cosf(t), 235 + r * sinf(t), 5, COLOR_IDLE);
    }
  }
  for (int x = 178; x <= 288; x += 3)  // wobbly mouth
    canvas->fillCircle(x, 350 + 9 * sinf(x / 10.0f + phase), 4, COLOR_IDLE);
  canvas->setRotation(0);
  canvas->flush();
}

void updateDizzy() {
  static unsigned long last = 0;
  if (millis() - last >= 60) { last = millis(); drawDizzy(); }
}
