#pragma once
#include "display.h"
#include "audio.h"

// x, y are as you see the screen (0,0 = top left)
void dot(int x, int y, int r) { canvas->fillCircle(466 - y, x, r, COLOR_EYE); }

void happyEye(int cx) {
  for (int i = 0; i <= 42; i += 2) {
    dot(cx - i, 200 + i, 9);
    dot(cx + i, 200 + i, 9);
  }
}

int bars[9] = {10, 10, 10, 10, 10, 10, 10, 10, 10};

void drawMusic() {
  canvas->fillScreen(COLOR_BG);
  happyEye(leftEyeX);
  happyEye(rightEyeX);
  for (int i = 0; i < 9; i++) {  // equaliser
    int h = bars[i];
    int x = 85 + i * 34;
    canvas->fillRect(466 - 400, x, h, 24, COLOR_PINK);
  }
  canvas->flush();
}

void updateMusic() {
  static unsigned long last = 0;
  if (millis() - last >= 60) { last = millis(); micBars(bars); drawMusic(); }
}
