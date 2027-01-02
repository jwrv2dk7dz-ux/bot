#pragma once
#include "display.h"
#include "audio.h"

// x, y are as you see the screen (0,0 = top left)
void dot(int x, int y, int r, uint16_t c) { canvas->fillCircle(466 - y, x, r, c); }

void happyEye(int cx, uint16_t c = COLOR_EYE, int dy = 0) {
  for (int i = 0; i <= 42; i += 2) {
    dot(cx - i, 200 + dy + i, 9, c);
    dot(cx + i, 200 + dy + i, 9, c);
  }
}

int bars[9] = {10, 10, 10, 10, 10, 10, 10, 10, 10};

const uint16_t RAINBOW[9] = {0xF800, 0xFC00, 0xFFE0, 0x87E0, 0x07E0,
                             0x07FF, 0x041F, 0x781F, 0xF81F};

// jumps and sways when the bass kicks
float bounce = 0;
int sway = 1;

void feelTheBeat() {
  static float usual = 30;
  static unsigned long lastBeat = 0;
  float bass = (bars[0] + bars[1] + bars[2]) / 3.0f;
  if (bass > usual * 1.2f + 8 && millis() - lastBeat > 250) {
    lastBeat = millis();
    bounce = 1;
    sway = -sway;
  }
  usual = usual * 0.9f + bass * 0.1f;
}

void drawMusic() {
  canvas->fillScreen(COLOR_BG);
  int dx = (int)(sway * 26 * bounce), dy = (int)(-34 * bounce);
  happyEye(leftEyeX + dx, COLOR_PINK, dy + sway * (int)(12 * bounce));
  happyEye(rightEyeX + dx, COLOR_PINK, dy - sway * (int)(12 * bounce));
  bounce *= 0.7f;
  for (int i = 0; i < 9; i++) {  // equaliser
    int h = bars[i];
    int x = 85 + i * 34;
    canvas->fillRect(466 - 400, x, h, 24, RAINBOW[i]);
  }
  canvas->flush();
}

void updateMusic() {
  static unsigned long last = 0;
  if (millis() - last >= 60) { last = millis(); micBars(bars); feelTheBeat(); drawMusic(); }
}
