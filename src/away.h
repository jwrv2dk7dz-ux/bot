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
    canvas->fillRoundRect(158, 95, 44, 60, 14, COLOR_IDLE);
    canvas->fillRoundRect(264, 95, 44, 60, 14, COLOR_IDLE);
    centred(250, AWAY_TEXT[awayChoice], 5, 0xFFFF);
    centred(350, "tap when back", 2, COLOR_EYE);
  }
  canvas->setRotation(0);
  canvas->flush();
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
