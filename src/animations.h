#pragma once
#include "display.h"
#include "audio.h"

// TRUE = one every 20 seconds, in order, so you can see them all.
// FALSE = a random one every 10 to 20 minutes.
const bool TEST_ANIMATIONS = true;

const int ANIM_COUNT = 11;
enum Anim { A_BUTTERFLY, A_SNEEZE, A_WINK, A_HEARTS, A_SUSPICIOUS, A_COFFEE,
            A_DERPY, A_PONG, A_ANTS, A_BOOK, A_PLANT };
const unsigned long ANIM_MS[ANIM_COUNT] = {7000, 3200, 2200, 3500, 4500, 7000, 3500, 7000, 8000, 7000, 7000};

const int EY = 251;  // eye height on screen, same as idle
const uint16_t C_RED = 0xF800, C_PINK = 0xFB56, C_WHITE = 0xFFFF, C_BROWN = 0x8A22,
               C_YELLOW = 0xFE60, C_LEAF = 0x2EC6, C_BLUE = 0x3D9F, C_ORANGE = 0xFC00;

int animNow = 0, animLast = -1, animStep = -1;
unsigned long animStart = 0, nextAnim = 0;

void scheduleAnim() {
  nextAnim = millis() + (TEST_ANIMATIONS ? 20000UL : (unsigned long)random(10, 21) * 60000UL);
}

// one eye, centred on x, y
void eye(int x, int y, int w = 84, int h = 110, uint16_t c = COLOR_IDLE) {
  int r = min(26, min(w, h) / 2);
  canvas->fillRoundRect(x - w / 2, y - h / 2, w, h, r, c);
}
void eyes(int dx = 0, int dy = 0, int h = 110) {
  eye(leftEyeX + dx, EY + dy, 84, h);
  eye(rightEyeX + dx, EY + dy, 84, h);
}
void heart(int x, int y, int s, uint16_t c) {
  canvas->fillCircle(x - s / 2, y, s / 2 + 2, c);
  canvas->fillCircle(x + s / 2, y, s / 2 + 2, c);
  canvas->fillTriangle(x - s - 1, y + s / 5, x + s + 1, y + s / 5, x, y + s * 5 / 4, c);
}
// play a sound once when an animation reaches a new step
bool newStep(int s) {
  if (s == animStep) return false;
  animStep = s;
  return true;
}

void drawAnim(unsigned long t) {
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  switch (animNow) {
    case A_BUTTERFLY: {
      int bx = -30 + (int)(t * 530 / ANIM_MS[A_BUTTERFLY]);
      int by = 130 + (int)(40 * sinf(t / 300.0f));
      int w = 8 + (int)(16 * fabsf(sinf(t / 90.0f)));  // flapping
      eyes(constrain((bx - 233) / 7, -30, 30), -14, 100);
      canvas->fillEllipse(bx - w, by - 10, w, 18, C_ORANGE);
      canvas->fillEllipse(bx + w, by - 10, w, 18, C_ORANGE);
      canvas->fillEllipse(bx - w * 2 / 3, by + 12, w * 2 / 3, 11, C_YELLOW);
      canvas->fillEllipse(bx + w * 2 / 3, by + 12, w * 2 / 3, 11, C_YELLOW);
      canvas->fillRoundRect(bx - 3, by - 20, 6, 42, 3, C_WHITE);
      break;
    }
    case A_SNEEZE:
      if (t < 1600) {  // ah... ah...
        int k = (t / 400) % 2;
        eyes(0, -(int)t / 80, 100 - (int)t / 30 - k * 10);
        canvas->fillCircle(233, 360, 8 + t / 100, COLOR_IDLE);
      } else if (t < 2300) {  // CHOO
        if (newStep(1)) { sweep(900, 2600, 90); sweep(1800, 300, 200); }
        int j = (t / 60) % 2 ? 8 : -8;
        eyes(j, 22, 12);
        for (int i = 0; i < 10; i++)
          canvas->fillCircle(233 + random(-120, 121), 360 + random(-30, 60), random(3, 8), C_BLUE);
      } else {
        eyes(0, 0, (t / 200) % 2 ? 110 : 20);
      }
      break;
    case A_WINK:
      eye(leftEyeX, EY);
      if (t > 600 && t < 1500) {
        if (newStep(1)) { sweep(1400, 2400, 80); }
        eye(rightEyeX, EY, 84, 12);
        canvas->fillArc(233, 320, 60, 50, 50, 130, COLOR_IDLE);  // smile
      } else eye(rightEyeX, EY);
      break;
    case A_HEARTS: {
      if (newStep(0)) { sweep(700, 1100, 120); sweep(1100, 1600, 160); }
      int s = 38 + (int)(8 * sinf(t / 120.0f));
      heart(leftEyeX, EY - 20, s, C_PINK);
      heart(rightEyeX, EY - 20, s, C_PINK);
      for (int i = 0; i < 3; i++)
        heart(110 + i * 120, 140 - (int)((t / 20 + i * 40) % 90), 10, C_RED);
      break;
    }
    case A_SUSPICIOUS: {
      int look = t < 900 ? 0 : (((t - 900) / 900) % 2 ? 34 : -34);
      eyes(look, 0, 34);
      canvas->fillRect(leftEyeX + look - 46, EY - 40, 92, 12, COLOR_IDLE);   // brows
      canvas->fillRect(rightEyeX + look - 46, EY - 40, 92, 12, COLOR_IDLE);
      break;
    }
    case A_COFFEE: {
      bool sip = (t > 2000 && t < 3400) || (t > 4600 && t < 6000);
      int cy = sip ? 325 : 370;
      if (sip) eyes(0, -20, 12);
      else eyes(0, -40, 90);
      canvas->fillCircle(285, cy + 20, 28, C_WHITE);  // handle
      canvas->fillCircle(285, cy + 20, 15, COLOR_BG);
      canvas->fillRoundRect(188, cy - 15, 90, 75, 16, C_WHITE);
      canvas->fillRect(196, cy - 12, 74, 10, C_BROWN);
      if (!sip)
        for (int i = 0; i < 3; i++)  // steam
          for (int y = 0; y < 40; y += 4)
            canvas->fillCircle(208 + i * 26 + (int)(6 * sinf((y + t / 12.0f) / 9.0f)), cy - 25 - y, 3, COLOR_DIM);
      break;
    }
    case A_DERPY: {
      int out = t < 700 ? (int)t * 55 / 700 : (t > 2800 ? (int)(3500 - t) * 55 / 700 : 55);
      int wob = (int)(10 * sinf(t / 150.0f));
      eye(leftEyeX - out, EY - out / 3 + wob, 84, 110);
      eye(rightEyeX + out, EY + out / 3 - wob, 70, 76);
      if (out > 30) {  // tongue out
        canvas->fillRoundRect(213, 355, 40, 50, 20, C_PINK);
        canvas->fillRoundRect(188, 352, 90, 10, 5, COLOR_IDLE);
      }
      break;
    }
    case A_PONG: {  // the eyes are the paddles
      int phase = t % 1600;
      int bx = phase < 800 ? 110 + phase * 246 / 800 : 356 - (phase - 800) * 246 / 800;
      int by = 233 + (int)(110 * sinf(t / 430.0f));
      eye(80, 233 + (by - 233) * 8 / 10, 24, 100);
      eye(386, 233 + (by - 233) * 8 / 10, 24, 100);
      for (int y = 80; y < 390; y += 30) canvas->fillRect(231, y, 4, 16, COLOR_DIM);
      canvas->fillCircle(bx, by, 14, C_WHITE);
      if (newStep(t / 800) && t > 500) sweep(1800, 1800, 30);
      break;
    }
    case A_ANTS: {
      int lead = -20 + (int)(t * 660 / ANIM_MS[A_ANTS]);
      eyes(constrain((lead - 90 - 233) / 7, -30, 30), 10, 90);
      for (int i = 0; i < 5; i++) {
        int x = lead - i * 45, y = 370 + ((t / 120 + i) % 2 ? 3 : 0);
        int leg = (t / 120 + i) % 2 ? 7 : -7;
        canvas->fillCircle(x - 12, y, 8, C_ORANGE);
        canvas->fillCircle(x, y, 6, C_ORANGE);
        canvas->fillCircle(x + 11, y - 3, 7, C_ORANGE);
        for (int l = -1; l <= 1; l++) canvas->drawLine(x + l * 5, y, x + l * 9 + leg, y + 15, C_ORANGE);
        canvas->drawLine(x + 13, y - 8, x + 20, y - 17, C_ORANGE);  // antenna
      }
      break;
    }
    case A_BOOK: {
      int page = t % 1400;
      eyes(page < 1100 ? -18 + page * 36 / 1100 : 0, -45, 80);
      canvas->fillRoundRect(103, 300, 260, 110, 12, C_BROWN);  // cover
      canvas->fillRect(113, 308, 118, 92, C_WHITE);
      canvas->fillRect(235, 308, 118, 92, C_WHITE);
      for (int y = 320; y < 390; y += 16) {
        canvas->fillRect(125, y, 94, 5, COLOR_DIM);
        canvas->fillRect(247, y, 94, 5, COLOR_DIM);
      }
      if (page > 1100) {  // page turning
        int edge = 353 - (page - 1100) * 240 / 300;
        canvas->fillTriangle(233, 306, edge, 285, 233, 398, C_WHITE);
        canvas->drawLine(233, 306, edge, 285, COLOR_DIM);
        canvas->drawLine(edge, 285, 233, 398, COLOR_DIM);
      }
      break;
    }
    case A_PLANT: {
      bool pouring = t > 1200 && t < 4800;
      int grow = constrain(((int)t - 1500) / 70, 0, 50);
      eyes(t < 5000 ? 20 : 0, -55, t < 5000 ? 80 : 14);  // happy when done
      int top = 355 - 20 - grow;
      canvas->fillRect(296, top, 6, 360 - top, C_LEAF);
      canvas->fillEllipse(282, top + 18, 18, 9, C_LEAF);
      canvas->fillEllipse(316, top + 8, 18, 9, C_LEAF);
      if (t > 4800) {  // flower
        for (int i = 0; i < 6; i++) canvas->fillCircle(299 + 15 * cosf(i), top + 15 * sinf(i), 10, C_PINK);
        canvas->fillCircle(299, top, 9, C_YELLOW);
      }
      canvas->fillRoundRect(268, 355, 62, 55, 10, C_BROWN);
      canvas->fillRect(260, 352, 78, 12, C_BROWN);
      if (t < 5000) {  // watering can
        canvas->fillRoundRect(150, 270, 70, 55, 10, C_BLUE);
        canvas->drawLine(215, 300, 262, 272, C_BLUE);
        canvas->fillTriangle(210, 290, 268, 268, 218, 310, C_BLUE);
        canvas->fillArc(165, 275, 34, 27, 150, 300, C_BLUE);  // handle
      }
      if (pouring)
        for (int i = 0; i < 6; i++) {
          int d = (t / 8 + i * 13) % 70;
          canvas->fillCircle(268 + d / 3, 272 + d, 4, C_BLUE);
        }
      break;
    }
  }
  canvas->setRotation(0);
  canvas->flush();
}

void animBegin() {
  if (TEST_ANIMATIONS) animNow = (animLast + 1) % ANIM_COUNT;
  else do { animNow = random(ANIM_COUNT); } while (animNow == animLast);
  animLast = animNow;
  animStep = -1;
  animStart = millis();
  Serial.printf("ANIM: %d\n", animNow);
  drawAnim(0);
}

// returns true when finished
bool updateAnim() {
  static unsigned long last = 0;
  unsigned long now = millis(), t = now - animStart;
  if (t >= ANIM_MS[animNow]) return true;
  if (now - last >= 50) { last = now; drawAnim(t); }
  return false;
}

// closed blue eyes, with yawns and floating Zzz
void drawSleep() {
  unsigned long t = millis();
  unsigned long cycle = t % 12000;
  bool yawn = cycle > 9500;
  canvas->setRotation(1);
  canvas->fillScreen(COLOR_BG);
  eye(leftEyeX, EY, 84, 12, COLOR_SLEEP);
  eye(rightEyeX, EY, 84, 12, COLOR_SLEEP);
  if (yawn) {
    int r = (int)(36 * sinf(PI * (cycle - 9500) / 2500.0f));
    canvas->fillEllipse(233, 340, r * 3 / 4 + 4, r + 4, COLOR_SLEEP);
  }
  canvas->setTextColor(COLOR_SLEEP);
  for (int i = 0; i < 3; i++) {
    int p = (t / 30 + i * 33) % 100;
    canvas->setTextSize(2 + p / 25);
    canvas->setCursor(290 + p * 6 / 10, 200 - p * 12 / 10);
    canvas->print("z");
  }
  canvas->setRotation(0);
  canvas->flush();
}

void updateSleep() {
  static unsigned long last = 0;
  if (millis() - last >= 60) { last = millis(); drawSleep(); }
}
