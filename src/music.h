#pragma once
#include "display.h"

// x, y are as you see the screen (0,0 = top left)
void dot(int x, int y, int r) { canvas->fillCircle(466 - y, x, r, COLOR_EYE); }

void happyEye(int cx) {
  for (int i = 0; i <= 42; i += 2) {
    dot(cx - i, 200 + i, 9);
    dot(cx + i, 200 + i, 9);
  }
}

const uint16_t RAINBOW[9] = {0xF800, 0xFC00, 0xFFE0, 0x87E0, 0x07E0,
                             0x07FF, 0x041F, 0x781F, 0xF81F};

void drawMusic() {
  canvas->fillScreen(COLOR_BG);
  happyEye(leftEyeX);
  happyEye(rightEyeX);
  for (int i = 0; i < 9; i++) {  // equaliser
    int h = random(20, 100);
    int x = 85 + i * 34;
    canvas->fillRect(466 - 400, x, h, 24, RAINBOW[i]);
  }
  canvas->flush();
}

void updateMusic() {
  static unsigned long last = 0;
  if (millis() - last >= 90) { last = millis(); drawMusic(); }
}
