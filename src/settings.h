#pragma once
#include <Preferences.h>
#include "display.h"
#include "audio.h"

bool armsOff = false;  // the servo code will check this
Preferences prefs;

void settingsLoad() {
  prefs.begin("bot", false);
  silentMode = prefs.getBool("silent", false);
  armsOff = prefs.getBool("armsOff", false);
}

void settingRow(int y, const char *text, bool active) {
  if (active) canvas->fillRoundRect(83, y - 38, 300, 76, 24, COLOR_EYE);
  else canvas->drawRoundRect(83, y - 38, 300, 76, 24, COLOR_EYE);
  canvas->setTextSize(4);
  canvas->setTextColor(active ? COLOR_BG : COLOR_EYE);
  canvas->setCursor(233 - (int)strlen(text) * 12, y - 16);
  canvas->print(text);
}

void drawSettings() {
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  settingRow(140, silentMode ? "SILENT: ON" : "SILENT: OFF", silentMode);
  settingRow(235, armsOff ? "ARMS: OFF" : "ARMS: ON", armsOff);
  settingRow(340, "BACK", false);
  canvas->setRotation(0);
  canvas->flush();
}

// returns true when BACK is tapped
bool settingsTap(int y) {
  if (y > 295) return true;
  if (y > 100 && y < 185) prefs.putBool("silent", silentMode = !silentMode);
  else if (y > 192 && y < 280) prefs.putBool("armsOff", armsOff = !armsOff);
  else return false;
  drawSettings();
  return false;
}
