#pragma once
#include "display.h"

const char *AWAY_TEXT[4] = {"BACK SOON", "AT LUNCH", "IN A MEETING", "GONE HOME"};
int awayChoice = -1;  // -1 = still choosing

void centred(int y, const char *text, int size, uint16_t c) {
  canvas->setTextSize(size);
  canvas->setTextColor(c);
  canvas->setCursor(233 - (int)strlen(text) * 3 * size, y - 4 * size);
  canvas->print(text);
}

// ---- little looping scenes, drawn above the message ----
void awayEyes(int dx, int y, int h) {
  int r = min(14, h / 2);
  canvas->fillRoundRect(170 + dx, y - h / 2, 44, h, r, COLOR_IDLE);
  canvas->fillRoundRect(252 + dx, y - h / 2, 44, h, r, COLOR_IDLE);
}

void awayScene(unsigned long t) {
  const uint16_t WHITE = 0xFFFF, YELLOW = 0xFE60, BROWN = 0x8A22, BREAD = 0xE5CD, RED = 0xF800, GREEN = 0x2EC6, BLUE = 0x3D9F;
  if (awayChoice == 0) {  // back soon: hourglass and a tapping foot
    unsigned long p = t % 5000;
    float f = min(p / 4400.0f, 1.0f);
    awayEyes(-55, 120, (t % 3700) < 150 ? 8 : 60);
    int cx = 330;
    if (p < 4400) {
      int top = (int)(38 * (1 - f)), bottom = (int)(38 * f);
      canvas->fillTriangle(cx - top, 125 - top, cx + top, 125 - top, cx, 125, YELLOW);
      canvas->fillTriangle(cx - 38, 173, cx + 38, 173, cx, 173 - bottom, YELLOW);
      canvas->drawLine(cx, 125, cx, 172, YELLOW);
      canvas->drawTriangle(cx - 40, 83, cx + 40, 83, cx, 125, WHITE);
      canvas->drawTriangle(cx - 40, 175, cx + 40, 175, cx, 125, WHITE);
      canvas->fillRect(cx - 46, 74, 92, 9, BROWN);
      canvas->fillRect(cx - 46, 175, 92, 9, BROWN);
    } else {  // flip it over
      float a = PI * (p - 4400) / 600.0f;
      int dx = (int)(55 * sinf(a)), dy = (int)(55 * cosf(a));
      canvas->fillTriangle(cx + dx - dy / 2, 129 - dy - dx / 2, cx + dx + dy / 2, 129 - dy + dx / 2, cx, 129, WHITE);
      canvas->fillTriangle(cx - dx - dy / 2, 129 + dy - dx / 2, cx - dx + dy / 2, 129 + dy + dx / 2, cx, 129, WHITE);
    }
    int tap = (t / 300) % 2 ? 12 : 0;
    canvas->fillEllipse(178, 198 - tap, 28, 12, COLOR_IDLE);
  } else if (awayChoice == 1) {  // at lunch: a shrinking sandwich
    int bites = (t / 1200) % 5;
    bool chomp = (t % 1200) < 600 && (t / 150) % 2;
    awayEyes(0, 75, chomp ? 14 : 50);
    if (bites < 4) {
      int w = 150;
      canvas->fillRoundRect(158, 130, w, 18, 8, BREAD);
      canvas->fillRect(154, 148, w + 8, 8, GREEN);
      canvas->fillRect(160, 156, w - 4, 10, RED);
      canvas->fillRect(156, 166, w + 4, 7, YELLOW);
      canvas->fillRoundRect(158, 173, w, 20, 8, BREAD);
      for (int i = 0; i < bites; i++)  // bite marks
        for (int k = 0; k < 3; k++)
          canvas->fillCircle(312 - i * 38 - (k == 1 ? 14 : 0), 138 + k * 24, 22, COLOR_BG);
    }
    for (int i = 0; i < 5; i++) {  // crumbs
      int d = (t / 8 + i * 37) % 60;
      canvas->fillCircle(150 + i * 42, 195 + d / 3, 3, BREAD);
    }
  } else if (awayChoice == 2) {  // in a meeting: nod, doze, jolt
    unsigned long p = t % 9000;
    int y = 105, h = 56;
    if (p < 4000) y += (int)(8 * fabsf(sinf(p / 320.0f)));           // polite nods
    else if (p < 7000) { h = max(6, 56 - (int)(p - 4000) / 45); y += (int)(p - 4000) / 130; }
    else if (p < 7800) { h = 70; y -= 10; }                           // awake!
    awayEyes(-55, y, h);
    canvas->fillTriangle(147, y + 45, 171, y + 45, 159, y + 60, RED);  // tie
    canvas->fillTriangle(159, y + 57, 145, y + 92, 173, y + 92, RED);
    if (p >= 7000 && p < 7800) { canvas->setTextSize(5); canvas->setTextColor(YELLOW); canvas->setCursor(150, 35); canvas->print("!"); }
    canvas->fillRoundRect(270, 70, 110, 100, 8, WHITE);  // the chart
    const int bar[4] = {30, 48, 40, 70};
    for (int i = 0; i < 4; i++) canvas->fillRect(282 + i * 23, 158 - bar[i], 16, bar[i], BLUE);
    canvas->drawLine(325, 170, 305, 205, BROWN);
    canvas->drawLine(325, 170, 345, 205, BROWN);
  } else {  // gone home: nightcap, house, moon and zzz
    int breathe = (int)(4 * sinf(t / 700.0f));
    awayEyes(-25, 145 + breathe, 10);
    canvas->fillTriangle(140, 125 + breathe, 275, 125 + breathe, 228, 52 + breathe, BLUE);  // cap
    canvas->fillTriangle(228, 52 + breathe, 248, 82 + breathe, 300, 92 + breathe, BLUE);
    canvas->fillCircle(302, 96 + breathe, 12, WHITE);
    canvas->fillRoundRect(136, 118 + breathe, 145, 14, 7, WHITE);
    canvas->fillRoundRect(140, 175, 140, 34, 16, COLOR_DIM);  // blanket
    canvas->fillCircle(118, 85, 22, YELLOW);                  // moon
    canvas->fillCircle(128, 78, 20, COLOR_BG);
    canvas->fillRect(335, 165, 52, 40, BROWN);                // house
    canvas->fillTriangle(327, 165, 361, 135, 395, 165, RED);
    canvas->fillRect(354, 178, 14, 14, YELLOW);
    canvas->setTextColor(COLOR_EYE);
    for (int i = 0; i < 3; i++) {
      int p = (t / 35 + i * 33) % 100;
      canvas->setTextSize(2 + p / 34);
      canvas->setCursor(295 + p / 2, 125 - p * 8 / 10);
      canvas->print("z");
    }
  }
}

void drawAway() {
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  if (awayChoice < 0) {
    for (int i = 0; i < 5; i++) {
      int y = 93 + i * 70;
      canvas->drawRoundRect(83, y - 30, 300, 60, 20, COLOR_EYE);
      centred(y, i < 4 ? AWAY_TEXT[i] : "CANCEL", 3, COLOR_EYE);
    }
  } else {
    awayScene(millis());
    centred(285, AWAY_TEXT[awayChoice], 5, 0xFFFF);
    centred(380, "tap when back", 2, COLOR_EYE);
  }
  canvas->setRotation(0);
  canvas->flush();
}

void updateAway() {
  static unsigned long last = 0;
  if (awayChoice >= 0 && millis() - last >= 80) { last = millis(); drawAway(); }
}

// returns true when it is time to go back to Idle
bool awayTap(int y) {
  if (awayChoice >= 0) return true;
  int row = (y - 58) / 70;
  if (y < 58 || row > 4) return false;
  if (row == 4) return true;
  awayChoice = row;
  drawAway();
  return false;
}
