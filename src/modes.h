#pragma once
#include "animation.h"
#include "inputs.h"
#include "music.h"
#include "focus.h"
#include "settings.h"
#include "dizzy.h"
#include "animations.h"

enum AppMode { MODE_COMPANION, MODE_FOCUS, MODE_MUSIC, MODE_SLEEP, MODE_DIZZY, MODE_SETTINGS, MODE_ANIM };
AppMode currentMode = MODE_COMPANION;
bool weatherOverlay = false;  // drawn in a later stage

void enterMode(AppMode m) {
  AppMode from = currentMode;
  currentMode = m;
  Serial.printf("MODE: %d\n", (int)m);
  eyeColour = (m == MODE_SLEEP) ? COLOR_SLEEP : COLOR_IDLE;
  if (m == MODE_SLEEP) {
    drawSleep();
  } else if (m == MODE_FOCUS) {
    focusBegin();
  } else if (m == MODE_ANIM) {
    animBegin();
  } else if (m == MODE_SETTINGS) {
    drawSettings();
  } else if (m == MODE_DIZZY) {
    drawDizzy();
    chirpDizzy();
    dizzyUntil = millis() + 2500;
  } else if (m == MODE_MUSIC) {
    drawMusic();
  } else {
    resetEyes();
  }
  if (from == MODE_SLEEP && m != MODE_SLEEP) chirpWake();
  else if (m == MODE_COMPANION && from != MODE_COMPANION && from != MODE_ANIM) chirpIdle();
  if (m == MODE_COMPANION) scheduleAnim();
}

void updateModes() {
  int gesture = touchGesture();
  bool tap = gesture == 1;
  if (shaken()) {
    if (currentMode == MODE_COMPANION || currentMode == MODE_ANIM) { enterMode(MODE_DIZZY); return; }
    if (currentMode == MODE_DIZZY) dizzyUntil = millis() + 2500;
  }
  int presses = buttonPresses();
  if (tiltedToSleep() && currentMode != MODE_SLEEP) { enterMode(MODE_SLEEP); return; }

  if (presses == 2 && currentMode != MODE_SLEEP) {
    enterMode(currentMode == MODE_MUSIC ? MODE_COMPANION : MODE_MUSIC);
    return;
  }
  if (presses == 1 && (currentMode == MODE_COMPANION || currentMode == MODE_ANIM)) { enterMode(MODE_FOCUS); return; }

  switch (currentMode) {
    case MODE_COMPANION:
      if (gesture == 2) { enterMode(MODE_SETTINGS); break; }
      if (tap) { weatherOverlay = !weatherOverlay; Serial.printf("WEATHER: %d\n", weatherOverlay); }
      updateCompanion();
      if (!nextAnim) scheduleAnim();
      else if ((long)(millis() - nextAnim) >= 0) enterMode(MODE_ANIM);
      break;
    case MODE_FOCUS:
      if (updateFocus(tap)) enterMode(MODE_COMPANION);
      break;
    case MODE_ANIM:
      if (tap || updateAnim()) enterMode(MODE_COMPANION);
      break;
    case MODE_SLEEP:
      updateSleep();
      if (tap) enterMode(MODE_COMPANION);
      break;
    case MODE_DIZZY:
      updateDizzy();
      if ((long)(millis() - dizzyUntil) >= 0) enterMode(MODE_COMPANION);
      break;
    case MODE_SETTINGS:
      if (gesture == 2 || (tap && tapHasPos && settingsTap(tapY))) enterMode(MODE_COMPANION);
      break;
    case MODE_MUSIC:
      updateMusic();
      if (tap) enterMode(MODE_COMPANION);
      break;
  }
}
