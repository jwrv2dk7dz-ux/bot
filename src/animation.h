#pragma once
#include "display.h"

enum BlinkState { BLINK_IDLE, BLINK_CLOSING, BLINK_HOLD, BLINK_OPENING };
BlinkState blinkState = BLINK_IDLE;
unsigned long blinkStepTime = 0, nextBlinkTime = 0, nextLookTime = 0, lastMoodChange = 0;
int currentEyeHeight = eyeHeight;
const unsigned long blinkStepMs = 12;

void resetEyes() {
  unsigned long now = millis();
  blinkState = BLINK_IDLE;
  currentMood = MOOD_IDLE;
  currentEyeHeight = eyeHeight;
  offsetX = offsetY = 0;
  nextBlinkTime = now + 2500;
  nextLookTime = now + 3500;
  lastMoodChange = now;
  drawEyes(eyeHeight, 0, 0);
}

void updateBlink() {
  unsigned long now = millis();
  switch (blinkState) {
    case BLINK_IDLE:
      if (now >= nextBlinkTime) { blinkState = BLINK_CLOSING; blinkStepTime = now; }
      break;
    case BLINK_CLOSING:
      if (now - blinkStepTime >= blinkStepMs) {
        blinkStepTime = now;
        currentEyeHeight -= 20;
        if (currentEyeHeight <= 10) { currentEyeHeight = 10; blinkState = BLINK_HOLD; }
        drawEyes(currentEyeHeight, offsetX, offsetY);
      }
      break;
    case BLINK_HOLD:
      if (now - blinkStepTime >= 60) { blinkState = BLINK_OPENING; blinkStepTime = now; }
      break;
    case BLINK_OPENING:
      if (now - blinkStepTime >= blinkStepMs) {
        blinkStepTime = now;
        currentEyeHeight += 20;
        if (currentEyeHeight >= eyeHeight) {
          currentEyeHeight = eyeHeight;
          blinkState = BLINK_IDLE;
          nextBlinkTime = now + random(2500, 6000);
        }
        drawEyes(currentEyeHeight, offsetX, offsetY);
      }
      break;
  }
}

void updateCompanion() {
  unsigned long now = millis();
  if (now - lastMoodChange >= 8000) {
    lastMoodChange = now;
    currentMood = (Mood)((currentMood + 1) % 4);
    drawEyes(currentEyeHeight, offsetX, offsetY);
  }
  updateBlink();
  if (now >= nextLookTime) {
    offsetX = random(-22, 23);
    offsetY = random(-15, 16);
    drawEyes(currentEyeHeight, offsetX, offsetY);
    nextLookTime = now + random(2000, 4500);
  }
}
