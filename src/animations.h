#pragma once
#include "display.h"
#include "audio.h"

// TRUE = one every 20 seconds, in order, so you can see them all.
// FALSE = a random one every 10 to 20 minutes.
const bool TEST_ANIMATIONS = true;
const int TEST_FIRST = 11;  // test mode loops from this one (0 = all of them)

const int ANIM_COUNT = 21;
enum Anim { A_BUTTERFLY, A_SNEEZE, A_WINK, A_HEARTS, A_SUSPICIOUS, A_COFFEE,
            A_DERPY, A_PONG, A_ANTS, A_BOOK, A_PLANT,
            A_BRICK, A_SCEPTIC, A_SIEGE, A_HELMET, A_CAT,
            A_FISHING, A_UFO, A_RAIN, A_BUBBLE, A_BALLOON };
const unsigned long ANIM_MS[ANIM_COUNT] = {7000, 3200, 2200, 3500, 4500, 7000, 3500, 7000, 8000, 7000, 7000,
                                           5500, 3500, 5000, 5000, 6000,
                                           8000, 7000, 8000, 6000, 7000};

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
    case A_BRICK: {  // one eye drops off, and gets winched back
      int drop = 390 - EY, y = EY;
      if (t >= 800 && t < 1300) { float f = (t - 800) / 500.0f; y = EY + (int)(drop * f * f); }
      else if (t >= 1300 && t < 1800) y = 390 - (int)(55 * sinf(PI * (t - 1300) / 500.0f));
      else if (t >= 1800 && t < 2200) y = 390 - (int)(22 * sinf(PI * (t - 1800) / 400.0f));
      else if (t >= 2200 && t < 3200) y = 390;
      else if (t >= 3200 && t < 5000) y = 390 - (int)(drop * (t - 3200) / 1800.0f) + ((t / 150) % 2 ? 4 : 0);
      if (t >= 1300 && newStep(1)) sweep(220, 90, 90);  // thunk
      eye(leftEyeX, EY, 84, (t > 1400 && t < 3200) ? 70 : 110);  // the other one stares
      if (t >= 2600 && t < 5000) canvas->drawLine(rightEyeX, 0, rightEyeX, y - 55, C_WHITE);  // tether
      eye(rightEyeX, y);
      break;
    }
    case A_SCEPTIC: {
      int k = min((int)t / 4, 100);
      eye(leftEyeX, EY + 10, 84, 110 - k * 7 / 10);
      eye(rightEyeX, EY, 84, 100);
      canvas->fillRect(leftEyeX - 46, EY - 30, 92, 12, COLOR_IDLE);                 // flat, low brow
      for (int i = 0; i < 12; i++)                                                  // raised brow
        canvas->drawLine(rightEyeX - 46, EY - 66 + i, rightEyeX + 46, EY - 66 - k * 3 / 10 + i, COLOR_IDLE);
      canvas->fillRoundRect(200, 358, 70, 9, 4, COLOR_IDLE);                        // flat mouth
      break;
    }
    case A_SIEGE: {
      int px = min(110, -60 + (int)t / 6);  // trebuchet rolls in
      int py = 345;
      float swing = constrain(((int)t - 1300) / 300.0f, 0.0f, 1.0f);
      float a = 2.6f + swing * 2.2f;  // throwing arm angle
      int tipX = px + (int)(70 * cosf(a)), tipY = py + (int)(70 * sinf(a));
      int backX = px - (int)(30 * cosf(a)), backY = py - (int)(30 * sinf(a));
      canvas->drawLine(px, py, px - 30, 400, C_WHITE);
      canvas->drawLine(px, py, px + 30, 400, C_WHITE);
      canvas->drawLine(px - 40, 400, px + 40, 400, C_WHITE);
      canvas->drawLine(backX, backY, tipX, tipY, C_BROWN);
      canvas->drawLine(backX, backY + 1, tipX, tipY + 1, C_BROWN);
      canvas->fillRect(backX - 12, backY + (int)(swing * 10), 24, 22, COLOR_DIM);   // counterweight
      int look = -30;
      if (t < 1600) canvas->fillCircle(tipX, tipY, 11, C_YELLOW);
      else if (t < 3600) {
        float f = (t - 1600) / 2000.0f;
        int bx = 110 + (int)(310 * f), by = (int)(260 * (1 - f) * (1 - f) + 2 * 10 * (1 - f) * f + 150 * f * f);
        canvas->fillCircle(bx, by, 18, C_ORANGE);
        canvas->fillCircle(bx, by, 11, C_YELLOW);
        look = -30 + (int)(60 * f);
      } else {
        look = 30;
        if (newStep(1)) sweep(300, 110, 140);  // bonk
        if (t < 4300)
          for (int i = 0; i < 8; i++) {
            float d = 10 + (t - 3600) / 14.0f;
            canvas->fillCircle(420 + d * cosf(i * PI / 4), 150 + d * sinf(i * PI / 4), 5, C_YELLOW);
          }
      }
      eyes(t < 1300 ? -30 : look, t > 1600 && t < 3600 ? -22 : 0, 90);
      break;
    }
    case A_HELMET: {
      int y = 0;  // how far above its resting place
      if (t < 700) y = 180 - (int)t * 180 / 700;
      else if (t > 4200) y = (int)(t - 4200) * 240 / 500;
      bool serious = t > 700 && t < 4200;
      eyes(0, serious ? 10 : 0, serious ? 60 : 110);
      if (serious) {  // square them off
        canvas->fillRect(leftEyeX - 42, EY - 20, 84, 60, COLOR_IDLE);
        canvas->fillRect(rightEyeX - 42, EY - 20, 84, 60, COLOR_IDLE);
      }
      canvas->fillArc(233, 150 - y, 125, 70, 200, 340, C_RED);  // plume
      for (int d = 208; d < 340; d += 12) {
        float r = d * PI / 180;
        canvas->drawLine(233 + 72 * cosf(r), 150 - y + 72 * sinf(r), 233 + 122 * cosf(r), 150 - y + 122 * sinf(r), C_BROWN);
      }
      canvas->fillArc(233, 170 - y, 100, 78, 205, 335, C_YELLOW);  // gold band
      canvas->fillRoundRect(133, 130 - y, 200, 16, 8, C_YELLOW);
      break;
    }
    case A_CAT: {
      if (t > 1200 && newStep(1)) { sweep(700, 1300, 180); sweep(1300, 650, 300); }  // mew
      bool blink = (t > 3000 && t < 3250) || (t > 4600 && t < 4850);
      for (int side = -1; side <= 1; side += 2) {
        int cx = side < 0 ? leftEyeX : rightEyeX;
        int twitch = (side > 0 && t > 3800 && t < 4100) ? 12 : 0;
        canvas->fillTriangle(233 + side * 165, 170, 233 + side * (125 + twitch), 55, 233 + side * 55, 115, COLOR_IDLE);  // ears
        canvas->fillTriangle(233 + side * 145, 145, 233 + side * (122 + twitch), 85, 233 + side * 82, 118, C_PINK);
        if (blink) eye(cx, EY, 84, 10);
        else {
          canvas->fillEllipse(cx, EY, 42, 48, COLOR_IDLE);
          canvas->fillEllipse(cx, EY, 9, 38, COLOR_BG);  // slit pupils
        }
        for (int i = -1; i <= 1; i++)  // whiskers
          canvas->drawLine(233 + side * 75, 340 + i * 12, 233 + side * 190, 335 + i * 30, C_WHITE);
        canvas->fillArc(233 + side * 22, 342, 24, 18, 20, 160, C_WHITE);  // mouth
      }
      canvas->fillTriangle(215, 318, 251, 318, 233, 340, C_PINK);  // nose
      break;
    }
    case A_FISHING: {
      bool caught = t > 4200;
      int hy = t < 1200 ? 300 + (int)t * 100 / 1200 : 400;
      if (t > 3600 && !caught) hy += (t / 100) % 2 ? 10 : 0;  // a bite!
      if (caught) hy = max(345, 400 - (int)(t - 4200) / 12);
      eyes(0, caught && t > 5500 ? 0 : 15, caught && t > 5500 ? 34 : 90);  // unimpressed
      canvas->drawLine(40, 330, 230, 150, C_BROWN);  // rod
      canvas->drawLine(40, 331, 230, 151, C_BROWN);
      canvas->drawLine(230, 150, 233, hy, C_WHITE);  // line
      for (int x = 90; x < 380; x += 4)              // water
        canvas->fillCircle(x, 390 + (int)(5 * sinf(x / 18.0f + t / 200.0f)), 2, C_BLUE);
      if (caught) {  // an old boot
        if (newStep(1)) sweep(500, 200, 200);
        canvas->fillRoundRect(215, hy, 34, 55, 8, C_BROWN);
        canvas->fillRoundRect(215, hy + 35, 62, 24, 10, C_BROWN);
        canvas->fillRect(215, hy + 55, 62, 6, COLOR_DIM);
      }
      break;
    }
    case A_UFO: {
      int ux = t < 1500 ? -80 + (int)t * 391 / 1500 : (t > 5500 ? 311 + (int)(t - 5500) / 3 : 311);
      bool beam = t > 1800 && t < 5000;
      int lift = 0;
      if (t > 2300 && t < 3800) lift = (t - 2300) / 20;
      else if (t >= 3800 && t < 4500) lift = 75 - (int)(t - 3800) * 75 / 700;
      if (beam) {
        canvas->fillTriangle(ux, 95, ux - 70, 320, ux + 70, 320, COLOR_DIM);
        if (newStep(t / 300)) sweep(900 + (t / 300 % 2) * 500, 1400, 60);
      }
      eye(leftEyeX, EY, 84, beam ? 60 : 110);
      eye(rightEyeX + (lift ? (int)(6 * sinf(t / 60.0f)) : 0), EY - lift);
      canvas->fillEllipse(ux, 72, 34, 26, C_BLUE);   // dome
      canvas->fillEllipse(ux, 92, 72, 20, C_WHITE);  // saucer
      for (int i = -2; i <= 2; i++)
        canvas->fillCircle(ux + i * 28, 94, 5, (t / 150 + i) % 2 ? C_RED : C_YELLOW);
      break;
    }
    case A_RAIN: {
      int cx = t < 1500 ? -60 + (int)t * 293 / 1500 : 233;
      bool brolly = t > 3800;
      eyes(constrain((cx - 233) / 7, -30, 30), brolly ? 20 : -5, brolly ? (t > 5000 ? 14 : 90) : 70);
      if (t > 1500)
        for (int i = 0; i < 14; i++) {
          int x = 135 + i * 15, y = 105 + (t / 3 + i * 67) % 300;
          if (!brolly || y < 145) canvas->fillRoundRect(x, y, 5, 14, 2, C_BLUE);
        }
      canvas->fillCircle(cx - 45, 85, 30, COLOR_DIM);
      canvas->fillCircle(cx, 68, 42, COLOR_DIM);
      canvas->fillCircle(cx + 45, 85, 30, COLOR_DIM);
      canvas->fillRoundRect(cx - 75, 80, 150, 35, 17, COLOR_DIM);
      if (brolly) {
        canvas->fillArc(233, 195, 120, 0, 180, 360, C_RED);
        canvas->fillRect(230, 195, 7, 170, C_BROWN);
        canvas->fillArc(218, 365, 19, 12, 0, 180, C_BROWN);  // handle
      }
      break;
    }
    case A_BUBBLE: {
      if (t < 3500) {
        float f = t / 3500.0f;
        int bx = 400 - (int)(167 * f) + (int)(35 * sinf(t / 300.0f) * (1 - f));
        int by = 70 + (int)(240 * f);
        eyes(constrain((bx - 233) / 6, -28, 28), constrain((by - EY) / 6, -20, 12), 100);
        canvas->fillCircle(bx, by, 28, C_BLUE);
        canvas->fillCircle(bx, by, 24, COLOR_BG);
        canvas->fillCircle(bx - 9, by - 10, 6, C_WHITE);
      } else if (t < 4300) {  // it lands, he goes cross-eyed
        eye(leftEyeX + 30, EY + 8, 70, 90);
        eye(rightEyeX - 30, EY + 8, 70, 90);
        canvas->fillCircle(233, 320, 28, C_BLUE);
        canvas->fillCircle(233, 320, 24, COLOR_BG);
      } else {
        if (newStep(1)) sweep(2600, 900, 50);  // pop
        eyes(0, 0, t < 5000 ? 12 : ((t / 150) % 2 ? 110 : 30));
        if (t < 4700)
          for (int i = 0; i < 8; i++) {
            float d = 30 + (t - 4300) / 8.0f;
            canvas->fillCircle(233 + d * cosf(i * PI / 4), 320 + d * sinf(i * PI / 4), 5, C_BLUE);
          }
      }
      break;
    }
    case A_BALLOON: {
      if (t < 4200) {  // puff, puff
        int puff = (t / 700) % 2;
        int r = 18 + t / 70;
        if (newStep(t / 700) && puff) sweep(300, 500 + t / 8, 90);
        eyes(0, -55, puff ? 20 : 80);
        canvas->fillCircle(233, 325 + r / 3, r, C_RED);
        canvas->fillCircle(233 - r / 3, 325, r / 6, C_PINK);
      } else if (t < 5800) {  // it gets away
        if (newStep(100)) sweep(1800, 400, 250);
        float f = (t - 4200) / 1600.0f;
        int bx = 233 + (int)(170 * sinf(f * 17)), by = 320 - (int)(260 * f) + (int)(50 * cosf(f * 23));
        int r = 65 - (int)(50 * f);
        eyes(constrain((bx - 233) / 6, -28, 28), constrain((by - EY) / 8, -25, 15), 110);
        canvas->fillCircle(bx, by, r, C_RED);
        canvas->drawLine(bx, by + r, bx - 12, by + r + 30, C_WHITE);
      } else eyes(0, 0, 45);
      break;
    }
  }
  canvas->setRotation(0);
  canvas->flush();
}

void animBegin() {
  if (TEST_ANIMATIONS) animNow = (animLast < TEST_FIRST || animLast >= ANIM_COUNT - 1) ? TEST_FIRST : animLast + 1;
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
