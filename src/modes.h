#pragma once
#include "animation.h"
#include "inputs.h"

enum AppMode { MODE_COMPANION, MODE_FOCUS, MODE_MUSIC, MODE_SLEEP };
AppMode currentMode = MODE_COMPANION;
bool weatherOverlay = false;  // drawn in a later stage

void enterMode(AppMode m) {
  currentMode = m;
  Serial.printf("MODE: %d\n", (int)m);
  if (m == MODE_SLEEP) {
    currentMood = MOOD_IDLE;
    drawEyes(10, 0, 0);  // eyes shut
  } else {
    resetEyes();
  }
}

void updateModes() {
  bool tap = tapped();
  if (tiltedToSleep() && currentMode != MODE_SLEEP) { enterMode(MODE_SLEEP); return; }

  switch (currentMode) {
    case MODE_COMPANION:
      if (tap) { weatherOverlay = !weatherOverlay; Serial.printf("WEATHER: %d\n", weatherOverlay); }
      updateCompanion();
      break;
    case MODE_FOCUS:  // button stage
    case MODE_MUSIC:  // button stage
    case MODE_SLEEP:
      if (tap) enterMode(MODE_COMPANION);
      break;
  }
}
