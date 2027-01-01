#pragma once
#include <Arduino_GFX_Library.h>
#include "config.h"

Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCK, LCD_D0, LCD_D1, LCD_D2, LCD_D3);
Arduino_GFX *gfx = new Arduino_CO5300(bus, LCD_RST, 0, 466, 466, 6, 0, 0, 0);
Arduino_GFX *canvas = new Arduino_Canvas(466, 466, gfx, 0, 0, 0);

// Eye geometry
const int eyeWidth  = 84;
const int eyeHeight = 110;
const int eyeRadius = 26;
const int leftEyeX  = 155;
const int rightEyeX = 311;
const int baseEyeY  = 215;

uint16_t eyeColour = COLOR_IDLE;
int offsetX = 0, offsetY = 0;

enum Mood { MOOD_IDLE, MOOD_HAPPY, MOOD_SLEEPY, MOOD_CURIOUS };
Mood currentMood = MOOD_IDLE;

// x/y are deliberately swapped, as in your original: the panel is turned 90 degrees
void drawEyes(int h, int ox, int oy) {
  if (currentMood == MOOD_SLEEPY) h = h / 2;
  else if (currentMood == MOOD_HAPPY) h = (int)(h * 1.15);
  else if (currentMood == MOOD_CURIOUS) { h = (int)(h * 0.9); ox += 14; }

  canvas->fillScreen(COLOR_BG);

  int topY   = baseEyeY - (h / 2) + oy;
  int leftX  = leftEyeX - (eyeWidth / 2) + ox;
  int rightX = rightEyeX - (eyeWidth / 2) + ox;

  if (h <= 12) {
    int blinkY = baseEyeY + oy - 4;
    canvas->fillRoundRect(blinkY, leftX, 8, eyeWidth, 4, eyeColour);
    canvas->fillRoundRect(blinkY, rightX, 8, eyeWidth, 4, eyeColour);
  } else {
    canvas->fillRoundRect(topY, leftX, h, eyeWidth, eyeRadius, eyeColour);
    canvas->fillRoundRect(topY, rightX, h, eyeWidth, eyeRadius, eyeColour);
  }
  canvas->flush();
}
