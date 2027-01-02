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

// headphone head-bop: nods on a steady rhythm, louder bass = bigger moves
float groove = 0.5f;          // 0.5 (quiet) to 1.4 (thumping)
float headTilt = 0, headNod = 0;
const float BEAT_MS = 500;    // 120 beats a minute

// a dot on his head, which tips around a point near his chin
void headDot(float x, float y, int r, uint16_t c) {
  float dx = x - 233, dy = y - 270;
  canvas->fillCircle(233 + dx * cosf(headTilt) - dy * sinf(headTilt),
                     270 + dx * sinf(headTilt) + dy * cosf(headTilt) + headNod, r, c);
}

void musicNote(int x, int y, uint16_t c) {
  canvas->fillEllipse(x, y, 11, 8, c);
  canvas->fillRect(x + 8, y - 40, 4, 40, c);
  canvas->fillTriangle(x + 11, y - 40, x + 27, y - 24, x + 11, y - 30, c);
}

void drawMusic() {
  float bass = (bars[0] + bars[1] + bars[2]) / 3.0f;
  groove = groove * 0.7f + constrain(bass / 60.0f, 0.5f, 1.4f) * 0.3f;
  float beat = millis() / BEAT_MS;
  headNod = 24 * groove * fabsf(sinf(PI * beat));
  headTilt = 0.17f * groove * sinf(PI * beat / 2);

  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  for (int i = 0; i < 9; i++)  // equaliser
    canvas->fillRect(85 + i * 34, 405 - bars[i], 24, bars[i], RAINBOW[i]);

  for (int d = 180; d <= 360; d += 3) {  // headphone band
    float r = d * PI / 180;
    headDot(233 + 148 * cosf(r), 190 + 135 * sinf(r), 5, COLOR_DIM);
  }
  for (int side = -1; side <= 1; side += 2) {
    for (int y = 172; y <= 232; y += 6) headDot(233 + side * 148, y, 23, COLOR_PINK);  // ear cups
    for (int i = -36; i <= 36; i += 3) {  // happy eyes
      float f = i / 36.0f;
      headDot(233 + side * 63 + i, 180 + 32 * f * f, 10, COLOR_PINK);
    }
  }
  for (int i = -22; i <= 22; i += 2) {  // smile
    float f = i / 22.0f;
    headDot(233 + i, 265 - 16 * f * f, 4, COLOR_PINK);
  }

  const uint16_t NOTE[3] = {0x07FF, 0xFFE0, 0x87E0};
  for (int i = 0; i < 3; i++) {  // floating notes
    int p = (millis() / 14 + i * 47) % 140;
    int x = (i == 0 ? 75 : (i == 1 ? 375 : 320)) + (int)(12 * sinf(p / 15.0f));
    musicNote(x, 175 - p, NOTE[i]);
  }
  canvas->setRotation(0);
  canvas->flush();
}

void updateMusic() {
  static unsigned long last = 0;
  if (millis() - last >= 40) { last = millis(); micBars(bars); drawMusic(); }
}
