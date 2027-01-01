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
  canvas->fillRoundRect(133, 310, 200, 70, 24, COLOR_EYE);
  label(233, 345, "START", 5, COLOR_BG);
  canvas->setRotation(0);
  canvas->flush();
}

// typing buddy: looks down, taps away at a little keyboard
void drawRunning(unsigned long elapsed, unsigned long total) {
  unsigned long now = millis();
  unsigned long left = (total - elapsed + 999) / 1000;
  char text[8];
  snprintf(text, sizeof(text), "%02lu:%02lu", left / 60, left % 60);

  bool thinking = (now % 7000) > 5800;  // pauses now and then
  bool blink = (now % 4300) < 160;
  int look = thinking ? 0 : (int)((now / 600) % 3) * 8 - 8;
  int step = (now / 180) % 2;

  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  label(233, 90, text, 5, COLOR_DIM);

  for (int cx : {leftEyeX, rightEyeX}) {
    int top = thinking ? 150 : 172;  // glances up while thinking
    if (blink) canvas->fillRoundRect(cx - 42, top + 34, 84, 8, 4, COLOR_EYE);
    else canvas->fillRoundRect(cx - 42 + look, top, 84, 76, 24, COLOR_EYE);
  }

  int lit = thinking ? -1 : (int)((now / 180) * 7 % 13);
  for (int i = 0; i < 13; i++) {  // two rows of keys
    int x = (i < 7) ? 111 + i * 36 : 129 + (i - 7) * 36;
    int y = (i < 7) ? 310 : 340;
    canvas->fillRoundRect(x, y, 30, 24, 6, i == lit ? COLOR_EYE : COLOR_DIM);
  }
  canvas->fillRoundRect(163, 370, 140, 22, 8, COLOR_DIM);  // space bar

  int leftPaw = (!thinking && step) ? 300 : 286;
  int rightPaw = (!thinking && !step) ? 300 : 286;
  canvas->fillCircle(165, leftPaw, 18, COLOR_EYE);
  canvas->fillCircle(301, rightPaw, 18, COLOR_EYE);

  // progress arc along the bottom bezel, fills left to right
  canvas->fillArc(233, 233, 228, 218, 30, 150, COLOR_DIM);
  float done = (float)elapsed / total;
  if (done > 0.005f) canvas->fillArc(233, 233, 228, 218, 150 - 120 * done, 150, COLOR_EYE);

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
    bool got = tapHasPos;
    x = tapX; y = tapY;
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
      chirpDone();
    } else if ((long)(elapsed / 180) != focusShown) {
      focusShown = elapsed / 180;
      drawRunning(elapsed, total);
    }
  }
  return false;
}
