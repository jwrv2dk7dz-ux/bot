#pragma once
#include <Preferences.h>
#include "display.h"
#include "audio.h"

bool armsOff = false;  // the servo code will check this
bool startleOn = true;
int volumeLevel = 1, brightLevel = 2, stretchChoice = 3;
Preferences prefs;

const float VOLUMES[3] = {2000, 6000, 14000};
const uint8_t BRIGHTNESS[3] = {80, 160, 255};
const int STRETCH_MINS[5] = {0, 1, 30, 60, 90};  // 1 minute is for testing

void applyBrightness(bool dim) {
  static int current = -1;
  int value = BRIGHTNESS[brightLevel];
  if (dim) value = max(20, value / 4);
  if (value == current) return;
  current = value;
  ((Arduino_CO5300 *)gfx)->setBrightness(value);
}

void settingsLoad() {
  prefs.begin("bot", false);
  silentMode = prefs.getBool("silent", false);
  armsOff = prefs.getBool("armsOff", false);
  startleOn = prefs.getBool("startle", true);
  volumeLevel = prefs.getInt("volume", 1) % 3;
  brightLevel = prefs.getInt("bright", 2) % 3;
  stretchChoice = prefs.getInt("stretch", 3) % 5;
  chirpVolume = VOLUMES[volumeLevel];
  applyBrightness(false);
}

void settingRow(int i, const char *text) {
  int y = 77 + i * 52;
  canvas->drawRoundRect(93, y - 23, 280, 46, 16, COLOR_EYE);
  canvas->setTextSize(3);
  canvas->setTextColor(COLOR_EYE);
  canvas->setCursor(233 - (int)strlen(text) * 9, y - 12);
  canvas->print(text);
}

void drawSettings() {
  const char *vol[3] = {"VOLUME: LOW", "VOLUME: MID", "VOLUME: HIGH"};
  const char *bri[3] = {"SCREEN: LOW", "SCREEN: MID", "SCREEN: HIGH"};
  const char *str[5] = {"STRETCH: OFF", "STRETCH: 1m", "STRETCH: 30m", "STRETCH: 60m", "STRETCH: 90m"};
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  settingRow(0, silentMode ? "SILENT: ON" : "SILENT: OFF");
  settingRow(1, vol[volumeLevel]);
  settingRow(2, bri[brightLevel]);
  settingRow(3, str[stretchChoice]);
  settingRow(4, startleOn ? "STARTLE: ON" : "STARTLE: OFF");
  settingRow(5, armsOff ? "ARMS: OFF" : "ARMS: ON");
  settingRow(6, "BACK");
  canvas->setRotation(0);
  canvas->flush();
}

// returns true when BACK is tapped
bool settingsTap(int y) {
  int row = (y - 51) / 52;
  if (y < 51 || row > 6) return false;
  if (row == 6) return true;
  if (row == 0) prefs.putBool("silent", silentMode = !silentMode);
  if (row == 1) {
    prefs.putInt("volume", volumeLevel = (volumeLevel + 1) % 3);
    chirpVolume = VOLUMES[volumeLevel];
    sweep(900, 1500, 120);  // hear the new level
  }
  if (row == 2) { prefs.putInt("bright", brightLevel = (brightLevel + 1) % 3); applyBrightness(false); }
  if (row == 3) prefs.putInt("stretch", stretchChoice = (stretchChoice + 1) % 5);
  if (row == 4) prefs.putBool("startle", startleOn = !startleOn);
  if (row == 5) prefs.putBool("armsOff", armsOff = !armsOff);
  drawSettings();
  return false;
}
