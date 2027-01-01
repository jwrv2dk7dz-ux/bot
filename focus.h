#pragma once
#include <initializer_list>
#include "display.h"
#include "inputs.h"
#include "music.h"  // for happyEye()

enum FocusState { PICKING, RUNNING, DONE };
FocusState focusState = PICKING;
const int focusMins[] = {15, 30, 45, 60};
const char *focusLabels[] = {"15m", "30m", "45m", "1h"};
int focusChoice = 0;
unsigned long focusStartedAt = 0;
long focusShown = -1;
const uint16_t COLOR_RED = 0xF800, COLOR_GREY = 0x4208;

// With rotation 1, x/y below are exactly as you see the screen
void label(int cx, int cy, const char *text, int size, uint16_t colour) {
  canvas->setTextSize(size);
  canvas->setTextColor(colour);
  canvas->setCursor(cx - (int)strlen(text) * 3 * size, cy - 4 * size);
  canvas->print(text);
}

void drawPicker() {
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  label(233, 70, "FOCUS", 4, COLOR_EYE);
  for (int i = 0; i < 4; i++) {
    int cx = (i % 2) ? 303 : 163;
    int cy = (i < 2) ? 150 : 235;
    bool on = i == focusChoice;
    if (on) canvas->fillRoundRect(cx - 60, cy - 35, 120, 70, 16, COLOR_EYE);
    else canvas->drawRoundRect(cx - 60, cy - 35, 120, 70, 16, COLOR_EYE);
    label(cx, cy, focusLabels[i], 4, on ? COLOR_BG : COLOR_EYE);
  }
  canvas->fillRoundRect(133, 310, 200, 70, 24, COLOR_RED);
  label(233, 345, "START", 5, 0xFFFF);
  canvas->setRotation(0);
  canvas->flush();
}

void drawRunning(unsigned long elapsed, unsigned long total) {
  unsigned long left = (total - elapsed + 999) / 1000;
  char text[8];
  snprintf(text, sizeof(text), "%02lu:%02lu", left / 60, left % 60);

  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  label(233, 105, text, 6, COLOR_EYE);
  for (int cx : {leftEyeX, rightEyeX}) {
    canvas->fillRoundRect(cx - 42, 196, 84, 110, 26, COLOR_EYE);
    for (int t = 0; t < 8; t++)  // thick square frame
      canvas->drawRect(cx - 62 + t, 184 + t, 124 - 2 * t, 134 - 2 * t, COLOR_RED);
  }
  canvas->fillRect(217, 235, 32, 8, COLOR_RED);  // bridge
  canvas->drawRect(93, 360, 280, 20, COLOR_EYE);
  canvas->fillRect(93, 360, (int)(280.0f * elapsed / total), 20, COLOR_EYE);
  canvas->setRotation(0);
  canvas->flush();
}

void drawDone() {
  canvas->fillScreen(COLOR_BG);
  happyEye(leftEyeX);
  happyEye(rightEyeX);
  canvas->setRotation(1);
  label(233, 340, "DONE!", 6, COLOR_EYE);
  canvas->setRotation(0);
  canvas->flush();
}

void focusBegin() {
  focusState = PICKING;
  drawPicker();
}

// returns true when it is time to go back to Idle
bool updateFocus(bool tap) {
  if (focusState == PICKING) {
    if (!tap) return false;
    int x, y;
    bool got = readTouch(x, y);
    if (got) Serial.printf("TOUCH %d,%d\n", x, y);
    if (got && y > 290) {
      focusState = RUNNING;
      focusStartedAt = millis();
      focusShown = -1;
    } else {
      int hit = -1;
      if (got && y > 115 && y < 270) hit = (y > 192 ? 2 : 0) + (x > 233 ? 1 : 0);
      focusChoice = hit >= 0 ? hit : (focusChoice + 1) % 4;
      drawPicker();
    }
    return false;
  }

  if (tap) return true;
  if (focusState == RUNNING) {
    unsigned long total = focusMins[focusChoice] * 60000UL;
    unsigned long elapsed = millis() - focusStartedAt;
    if (elapsed >= total) {
      focusState = DONE;
      drawDone();
    } else if ((long)(elapsed / 1000) != focusShown) {
      focusShown = elapsed / 1000;
      drawRunning(elapsed, total);
    }
  }
  return false;
}
