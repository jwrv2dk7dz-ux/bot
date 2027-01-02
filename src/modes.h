#pragma once
#include "animation.h"
#include "inputs.h"
#include "music.h"
#include "focus.h"
#include "settings.h"
#include "dizzy.h"
#include "animations.h"
#include "extras.h"
#include "away.h"
#include "tools.h"
#include "game.h"

enum AppMode { MODE_COMPANION, MODE_FOCUS, MODE_MUSIC, MODE_SLEEP, MODE_DIZZY, MODE_SETTINGS, MODE_ANIM, MODE_PET, MODE_STRETCH, MODE_STARTLE, MODE_AWAY, MODE_TOOLS, MODE_GAME };
AppMode currentMode = MODE_COMPANION;
bool weatherOverlay = false;  // drawn in a later stage

unsigned long lastActivity = 0, lastStretch = 0;
const unsigned long DIM_AFTER_MS = 10 * 60000UL;

// idle, or one of the short things he does while idle
bool idleLike() {
  return currentMode == MODE_COMPANION || currentMode == MODE_ANIM || currentMode == MODE_PET ||
         currentMode == MODE_STRETCH || currentMode == MODE_STARTLE;
}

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
  } else if (m == MODE_PET) {
    petBegin();
  } else if (m == MODE_STRETCH) {
    stretchBegin();
  } else if (m == MODE_STARTLE) {
    startleBegin();
  } else if (m == MODE_AWAY) {
    awayChoice = -1;
    drawAway();
  } else if (m == MODE_TOOLS) {
    toolsBegin();
  } else if (m == MODE_GAME) {
    gameBegin();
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
  else if (m == MODE_COMPANION && from != MODE_COMPANION && from != MODE_ANIM &&
           from != MODE_PET && from != MODE_STRETCH && from != MODE_STARTLE) chirpIdle();
  if (from == MODE_SLEEP || from == MODE_AWAY || from == MODE_TOOLS || from == MODE_GAME) lastStretch = millis();
  noiseQuietUntil = millis() + 1500;
  if (m == MODE_COMPANION) scheduleAnim();
}

void updateModes() {
  if (currentMode == MODE_GAME) {  // the game handles touch and buttons itself
    lastActivity = millis();
    applyBrightness(false);
    if (updateGame()) enterMode(MODE_COMPANION);
    return;
  }
  holdEnabled = currentMode == MODE_COMPANION || currentMode == MODE_ANIM || currentMode == MODE_PET;
  int gesture = touchGesture();
  bool tap = gesture == 1;
  if (shaken()) {
    lastActivity = millis();
    if (idleLike()) { enterMode(MODE_DIZZY); return; }
    if (currentMode == MODE_DIZZY) dizzyUntil = millis() + 2500;
  }
  int presses = buttonPresses();
  if (gesture || presses) lastActivity = millis();
  bool lively = currentMode == MODE_ANIM || currentMode == MODE_STRETCH || currentMode == MODE_PET;
  applyBrightness(!lively && millis() - lastActivity > DIM_AFTER_MS);
  if (currentMode != MODE_TOOLS && tiltedToSleep() && currentMode != MODE_SLEEP) { enterMode(MODE_SLEEP); return; }

  if (presses == 2 && currentMode != MODE_SLEEP) {
    enterMode(currentMode == MODE_MUSIC ? MODE_COMPANION : MODE_MUSIC);
    return;
  }
  if (presses == 1 && idleLike()) { enterMode(MODE_FOCUS); return; }

  switch (currentMode) {
    case MODE_GAME: break;  // handled above
    case MODE_COMPANION:
      if (gesture == 2) { enterMode(!swipeVertical ? MODE_SETTINGS : (swipeDown ? MODE_TOOLS : MODE_AWAY)); break; }
      if (gesture == 3) { enterMode(MODE_PET); break; }
      if (STRETCH_MINS[stretchChoice] && millis() - lastStretch >= STRETCH_MINS[stretchChoice] * 60000UL) {
        lastStretch = millis();
        enterMode(MODE_STRETCH);
        break;
      }
      if (startleOn && !fingerHeld && loudNoise()) { enterMode(MODE_STARTLE); break; }
      if (tap) { weatherOverlay = !weatherOverlay; Serial.printf("WEATHER: %d\n", weatherOverlay); }
      updateCompanion();
      if (!nextAnim) scheduleAnim();
      else if ((long)(millis() - nextAnim) >= 0) enterMode(MODE_ANIM);
      break;
    case MODE_FOCUS:
      if (updateFocus(tap)) enterMode(MODE_COMPANION);
      break;
    case MODE_ANIM:
      if (gesture == 3) { enterMode(MODE_PET); break; }
      if (tap || updateAnim()) enterMode(MODE_COMPANION);
      break;
    case MODE_PET:
      if (fingerHeld) {  // keep going while you stroke him
        petUntil = millis() + 1500;
        if (millis() - lastSoundAt > 1200) purr();
        lastActivity = millis();
      }
      updateExtra(drawPet, 0xFFFFFFFFUL);
      if ((long)(millis() - petUntil) >= 0) enterMode(MODE_COMPANION);
      break;
    case MODE_STRETCH:
      if (tap || updateExtra(drawStretch, 8000)) enterMode(MODE_COMPANION);
      break;
    case MODE_STARTLE:
      if (updateExtra(drawStartle, 3500)) enterMode(MODE_COMPANION);
      break;
    case MODE_SLEEP:
      updateSleep();
      if (tap) enterMode(MODE_COMPANION);
      break;
    case MODE_DIZZY:
      updateDizzy();
      if ((long)(millis() - dizzyUntil) >= 0) enterMode(MODE_COMPANION);
      break;
    case MODE_AWAY:
      updateAway();
      if (gesture == 2 || (tap && tapHasPos && awayTap(tapY))) enterMode(MODE_COMPANION);
      break;
    case MODE_TOOLS:
      lastActivity = millis();
      if (tap && tapHasPos && toolsTap(tapY)) { enterMode(MODE_COMPANION); break; }
      if (wantGame) { wantGame = false; enterMode(MODE_GAME); break; }
      updateTools();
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
