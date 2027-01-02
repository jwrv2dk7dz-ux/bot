#pragma once
#include <initializer_list>
#include "display.h"
#include "audio.h"
#include "inputs.h"
#include "away.h"  // for centred()

enum Tool { TOOL_MENU, TOOL_SOUND, TOOL_PITCH, TOOL_LEVEL };
Tool tool = TOOL_MENU;
float pitchHz = 0, heardHz = 0;
unsigned long singUntil = 0;

// fills out[] with the newest 1024 samples from one mic; returns loudness (RMS)
float listen(int16_t *out) {
  static int16_t buf[2048];
  for (int part = 0; part < 4; part++) {
    if (touchFlag) return -1;  // a finger: deal with that first
    if (i2s.readBytes((char *)buf + part * 1024, 1024) < 1024) return -1;
  }
  long mean = 0;
  for (int i = 0; i < 1024; i++) mean += buf[2 * i];
  mean /= 1024;
  float sum = 0;
  for (int i = 0; i < 1024; i++) {
    out[i] = buf[2 * i] - mean;
    sum += (float)out[i] * out[i];
  }
  return sqrtf(sum / 1024);
}

// YIN pitch detection, about 65 Hz to 2000 Hz; 0 = no clear note
float findPitch(const int16_t *s) {
  const int MIN_LAG = 8, MAX_LAG = 250, LEN = 1024 - MAX_LAG;
  static float d[MAX_LAG + 1];
  float running = 0;
  d[0] = 1;
  for (int lag = 1; lag <= MAX_LAG; lag++) {
    float sum = 0;
    for (int i = 0; i < LEN; i++) {
      float diff = s[i] - s[i + lag];
      sum += diff * diff;
    }
    running += sum;
    d[lag] = running > 0 ? sum * lag / running : 1;
  }
  for (int lag = MIN_LAG; lag < MAX_LAG; lag++) {
    if (d[lag] > 0.15f) continue;
    while (lag + 1 < MAX_LAG && d[lag + 1] < d[lag]) lag++;
    float a = d[lag - 1], b = d[lag], c = d[lag + 1];
    float curve = a - 2 * b + c;
    float shift = curve != 0 ? 0.5f * (a - c) / curve : 0;
    return AUDIO_RATE / (lag + shift);
  }
  return 0;
}

void drawMenu() {
  canvas->fillScreen(COLOR_BG);
  const char *names[4] = {"SOUND METER", "PITCH", "SPIRIT LEVEL", "BACK"};
  centred(65, "TOOLS", 4, COLOR_EYE);
  for (int i = 0; i < 4; i++) {
    int y = 140 + i * 75;
    canvas->drawRoundRect(83, y - 30, 300, 60, 20, COLOR_EYE);
    centred(y, names[i], 3, COLOR_EYE);
  }
}

void drawSound() {
  static int16_t s[1024];
  static float level = 0, peak = 0;
  static unsigned long peakAt = 0;
  float rms = listen(s);
  if (rms >= 0) {
    // a relative 0-100 scale, not calibrated decibels
    float now = constrain((20 * log10f(rms + 1) - 30) * 100 / 55, 0.0f, 100.0f);
    level = now > level ? now : level * 0.8f + now * 0.2f;
  }
  if (level >= peak || millis() - peakAt > 3000) { peak = level; peakAt = millis(); }
  uint16_t c = level < 40 ? COLOR_IDLE : (level < 70 ? 0xFE60 : 0xF800);
  canvas->fillScreen(COLOR_BG);
  canvas->fillArc(233, 233, 225, 200, 150, 390, COLOR_DIM);
  if (level > 1) canvas->fillArc(233, 233, 225, 200, 150, 150 + 2.4f * level, c);
  float r = (150 + 2.4f * peak) * PI / 180;
  canvas->fillCircle(233 + 185 * cosf(r), 233 + 185 * sinf(r), 7, 0xFFFF);
  int h = level < 70 ? 60 : 14;  // he winces when it is loud
  canvas->fillRoundRect(170, 130 - h / 2, 42, h, 7, COLOR_IDLE);
  canvas->fillRoundRect(254, 130 - h / 2, 42, h, 7, COLOR_IDLE);
  char text[8];
  snprintf(text, sizeof(text), "%d", (int)level);
  centred(240, text, 10, c);
  centred(320, level < 40 ? "QUIET" : (level < 70 ? "CHATTY" : "LOUD!"), 4, c);
  centred(395, "tap to go back", 2, COLOR_DIM);
}

void drawPitch() {
  static int16_t s[1024];
  static unsigned long heardAt = 0;
  float rms = listen(s);
  bool ownSound = millis() - lastSoundAt < 700;
  if (rms > 120 && !ownSound) {
    float f = findPitch(s);
    if (f > 0) { heardHz = f; heardAt = millis(); }
  }
  pitchHz = (millis() - heardAt < 10000) ? heardHz : 0;  // hold the last note

  canvas->fillScreen(COLOR_BG);
  centred(60, "PITCH", 3, COLOR_EYE);
  if (pitchHz > 0) {
    const char *notes[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    float midi = 69 + 12 * log2f(pitchHz / 440.0f);
    int nearest = (int)lroundf(midi);
    int cents = (int)lroundf((midi - nearest) * 100);
    uint16_t c = abs(cents) <= 8 ? COLOR_IDLE : 0xFE60;  // green = in tune
    char text[16];
    snprintf(text, sizeof(text), "%s%d", notes[nearest % 12], nearest / 12 - 1);
    centred(150, text, 11, c);
    snprintf(text, sizeof(text), "%.1f Hz", pitchHz);
    centred(230, text, 4, 0xFFFF);
    canvas->fillRect(93, 278, 280, 4, COLOR_DIM);
    canvas->fillRect(231, 262, 4, 36, COLOR_DIM);
    canvas->fillCircle(233 + cents * 14 / 5, 280, 12, c);
    canvas->fillRoundRect(143, 320, 180, 56, 20, COLOR_EYE);
    bool singing = (long)(millis() - singUntil) < 0;
    centred(348, silentMode ? "MUTED" : (singing ? "LA LA!" : "SING IT"), 3, COLOR_BG);
  } else {
    centred(200, "hum, whistle", 3, COLOR_DIM);
    centred(240, "or play a note", 3, COLOR_DIM);
  }
  centred(410, "tap to go back", 2, COLOR_DIM);
}

void drawLevel() {
  static float bx = 0, by = 0, angle = 0;
  float x, y, z;
  if (imuOk && readGravity(x, y, z)) {
    // the bubble floats towards whichever side is higher
    bx = bx * 0.7f + constrain(-x * 600, -170.0f, 170.0f) * 0.3f;
    by = by * 0.7f + constrain(-y * 600, -170.0f, 170.0f) * 0.3f;
    angle = acosf(constrain(fabsf(z), 0.0f, 1.0f)) * 180 / PI;
  }
  bool flat = angle < 1.5f;
  uint16_t c = flat ? COLOR_IDLE : COLOR_EYE;
  canvas->fillScreen(COLOR_BG);
  canvas->drawCircle(233, 233, 44, COLOR_DIM);
  canvas->drawCircle(233, 233, 110, COLOR_DIM);
  canvas->drawCircle(233, 233, 200, COLOR_DIM);
  canvas->fillCircle(233 + bx, 233 + by, 36, c);
  canvas->fillCircle(233 + bx - 12, 233 + by - 12, 8, 0xFFFF);
  char text[12];
  snprintf(text, sizeof(text), "%.1f deg", angle);
  centred(370, flat ? "LEVEL!" : text, 4, c);
}

void drawTool() {
  canvas->setRotation(1);
  if (tool == TOOL_MENU) drawMenu();
  else if (tool == TOOL_SOUND) drawSound();
  else if (tool == TOOL_PITCH) drawPitch();
  else drawLevel();
  canvas->setRotation(0);
  canvas->flush();
}

void toolsBegin() {
  tool = TOOL_MENU;
  drawTool();
}

void updateTools() {
  static unsigned long last = 0;
  if (tool != TOOL_MENU && !touchFlag && millis() - last >= 60) { last = millis(); drawTool(); }
}

// returns true when it is time to go back to Idle
bool toolsTap(int y) {
  if (tool == TOOL_MENU) {
    int row = (y - 103) / 75;
    if (y < 103 || row > 3) return false;
    if (row == 3) return true;
    tool = (Tool)(row + 1);
    heardHz = 0;
  } else if (tool == TOOL_PITCH && pitchHz > 0 && y > 310 && y < 390) {
    // same note, moved up whole octaves so the little speaker can manage it
    float f = pitchHz;
    while (f < 500) f *= 2;
    singUntil = millis() + 900;
    drawTool();
    Serial.printf("SING: %.0f Hz\n", f);
    sweep(f, f, 800);
    return false;
  } else {
    if (tool == TOOL_LEVEL) tiltArmed = false;  // don't doze off while still lying flat
    tool = TOOL_MENU;
  }
  drawTool();
  return false;
}
