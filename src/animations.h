#pragma once
#include "display.h"
#include "audio.h"

// TRUE = one every 20 seconds, in order, so you can see them all.
// FALSE = a random one every 10 to 20 minutes.
const bool TEST_ANIMATIONS = true;
const int TEST_LIST[] = {14, 21, 22, 23};  // test mode loops through these (counting from 0)

const int ANIM_COUNT = 24;
enum Anim { A_BUTTERFLY, A_SNEEZE, A_WINK, A_HEARTS, A_SUSPICIOUS, A_COFFEE,
            A_DERPY, A_PONG, A_ANTS, A_BOOK, A_PLANT,
            A_BRICK, A_SCEPTIC, A_SIEGE, A_HELMET, A_CAT,
            A_FISHING, A_UFO, A_RAIN, A_BUBBLE, A_BALLOON,
            A_ART, A_GAME, A_MIST };
const unsigned long ANIM_MS[ANIM_COUNT] = {7000, 3200, 2200, 3500, 4500, 7000, 3500, 7000, 8000, 7000, 7000,
                                           5500, 3500, 5000, 7000, 6000,
                                           8000, 7000, 8000, 6000, 7000,
                                           8000, 9000, 7000};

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
      int y = 0;  // helmet offset: negative is higher up
      if (t < 600) { float f = t / 600.0f; y = -320 + (int)(320 * f * f); }
      else if (t < 900) y = -(int)(28 * sinf(PI * (t - 600) / 300.0f));  // bounce
      else if (t >= 4000 && t < 4400) y = (int)(t - 4000) * 85 / 400;    // slips down
      else if (t >= 4400 && t < 5000) y = 85;
      else if (t >= 5000 && t < 6000) y = 55;                            // peeps out
      else if (t >= 6000) y = 55 - (int)(t - 6000) * 400 / 500;          // pops off
      if (t >= 600 && newStep(1)) { sweep(2600, 900, 60); sweep(1900, 1700, 90); }  // clank
      if (t >= 2900 && t < 4000 && newStep(2)) {  // war horn
        sweep(392, 392, 160); sweep(523, 523, 160); sweep(659, 659, 320);
      }

      // stern eyes, drawn first so the helmet can cover them
      int look = (t > 1300 && t < 2000) ? -10 : ((t >= 2000 && t < 2700) ? 10 : 0);
      bool stern = t > 900 && t < 4400;
      for (int side = -1; side <= 1; side += 2) {
        int cx = 233 + side * 45 + look;
        canvas->fillRect(cx - 30, 240, 60, 52, COLOR_IDLE);
        int inner = cx - side * 30, outer = cx + side * 30;
        if (stern) canvas->fillTriangle(outer, 240, inner, 240, inner, 256, COLOR_BG);
      }
      canvas->fillRoundRect(208, 341, 50, 8, 4, COLOR_IDLE);  // mouth

      const uint16_t GOLD = 0xEDC7, SHADE = 0x9BA4, DARKRED = 0x88A2;
      for (int i = 0; i <= 48; i++) {  // bristly crest
        float r = (198 + i * 3) * PI / 180;
        uint16_t c = (i % 2) ? C_RED : DARKRED;
        canvas->fillTriangle(233 + 108 * cosf(r - 0.04f), 205 + y + 108 * sinf(r - 0.04f),
                             233 + 108 * cosf(r + 0.04f), 205 + y + 108 * sinf(r + 0.04f),
                             233 + 182 * cosf(r), 205 + y + 172 * sinf(r), c);
        canvas->drawLine(233 + 108 * cosf(r), 205 + y + 108 * sinf(r),
                         233 + 182 * cosf(r), 205 + y + 172 * sinf(r), c);
      }
      canvas->fillArc(233, 205 + y, 122, 104, 198, 342, GOLD);  // crest holder
      canvas->fillArc(233, 198 + y, 108, 0, 180, 360, GOLD);    // dome
      canvas->fillRoundRect(108, 186 + y, 250, 28, 8, GOLD);    // brow band
      canvas->drawRoundRect(108, 186 + y, 250, 28, 8, SHADE);
      for (int x = 128; x <= 338; x += 30) canvas->fillCircle(x, 200 + y, 5, SHADE);
      for (int side = -1; side <= 1; side += 2) {  // cheek guards
        auto px = [side](int d) { return 233 + side * d; };
        canvas->fillTriangle(px(125), 212 + y, px(82), 212 + y, px(88), 245 + y, GOLD);
        canvas->fillTriangle(px(125), 212 + y, px(88), 245 + y, px(108), 265 + y, GOLD);
        canvas->fillTriangle(px(125), 212 + y, px(108), 265 + y, px(145), 300 + y, GOLD);
        canvas->fillTriangle(px(108), 265 + y, px(145), 300 + y, px(122), 350 + y, GOLD);
        canvas->fillTriangle(px(108), 265 + y, px(122), 350 + y, px(92), 340 + y, GOLD);
      }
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
    case A_ART: {  // big curly hair, and a happy little mountain
      bool done = t > 6200;
      const uint16_t HAIR = 0x8A22, CURL = 0xAB45, SKY = 0x6DBF, ROCK = 0x6B6D, TREE = 0x1B84;
      for (int i = 0; i <= 14; i++) {  // the hairdo
        float r = (160 + i * 220 / 14.0f) * PI / 180;
        int x = 233 + 145 * cosf(r), y = 190 + 130 * sinf(r);
        canvas->fillCircle(x, y, 46, HAIR);
        canvas->drawCircle(x - 8, y - 8, 20, CURL);
        canvas->drawCircle(x + 14, y + 10, 13, CURL);
      }
      for (int i = 0; i < 5; i++) {
        canvas->fillCircle(133 + i * 50, 112, 40, HAIR);
        canvas->drawCircle(133 + i * 50, 106, 19, CURL);
      }

      int bx = 233, by = 300;  // where the brush is
      uint16_t paint = SKY;
      canvas->fillRoundRect(118, 258, 230, 160, 8, C_BROWN);  // frame
      canvas->fillRect(128, 268, 210, 140, C_WHITE);
      int sky = min((int)t * 210 / 1500, 210);
      canvas->fillRect(128, 268, sky, 140, SKY);
      if (t < 1500) { bx = 128 + sky; by = 300 + (int)(25 * sinf(t / 80.0f)); }
      if (t > 1500) {  // mountain rises
        int h = min((int)(t - 1500) / 14, 95);
        canvas->fillTriangle(138, 380, 228, 380 - h, 318, 380, ROCK);
        canvas->fillTriangle(232, 380, 292, 380 - h * 2 / 3, 338, 380, COLOR_DIM);
        bx = 228; by = 380 - h; paint = ROCK;
      }
      if (t > 3000) {  // snowy peak
        canvas->fillTriangle(228, 285, 204, 310, 252, 310, C_WHITE);
        canvas->fillTriangle(204, 310, 216, 322, 228, 310, C_WHITE);
        canvas->fillTriangle(228, 310, 240, 322, 252, 310, C_WHITE);
        bx = 228 + (int)(18 * sinf(t / 90.0f)); by = 305; paint = C_WHITE;
      }
      if (t > 3700) {  // lake
        int w = min((int)(t - 3700) * 210 / 700, 210);
        canvas->fillRect(128, 378, w, 30, C_BLUE);
        if (t < 4400) { bx = 128 + w; by = 392; paint = C_BLUE; }
      }
      const int treeX[5] = {146, 168, 292, 314, 190};
      for (int i = 0; i < 5; i++) {  // happy little trees
        if (t < 4400UL + i * 350) break;
        int x = treeX[i], base = (i == 4) ? 392 : 384;
        for (int k = 0; k < 3; k++)
          canvas->fillTriangle(x - 13 + k * 2, base - k * 11, x, base - 22 - k * 11, x + 13 - k * 2, base - k * 11, TREE);
        bx = x; by = base - 25; paint = TREE;
      }
      if (done) eyes(0, -50, 14);  // proud
      else eyes(constrain((bx - 233) / 5, -22, 22), -45, 80);
      if (!done) {  // brush
        for (int k = 0; k < 3; k++) canvas->drawLine(bx + k, by, bx + 55 + k, by + 45, C_YELLOW);
        canvas->fillCircle(bx, by, 9, paint);
      } else if (newStep(1)) { sweep(900, 1500, 90); sweep(1500, 2000, 120); }
      break;
    }
    case A_GAME: {  // a pea-green handheld-style platform game, his eyes are the hero
      const uint16_t DARK = 0x11C2, MID = 0x3346, LIGHT = 0x8D61, PALE = 0x9DE1;
      canvas->fillScreen(PALE);
      int scroll = t / 8;
      for (int i = 0; i < 4; i++) {  // hills
        int x = 600 - (int)((scroll / 2 + i * 170) % 680);
        canvas->fillCircle(x, 370, 60, LIGHT);
      }
      canvas->fillRect(0, 340, 466, 126, MID);
      for (int x = -(scroll % 32); x < 466; x += 32) canvas->drawRect(x, 340, 32, 32, DARK);
      int cycle = t % 1800;
      int bx = 520 - cycle * 400 / 1200;  // block heading for him at x = 120
      bool last = t > 7000;
      int jump = (cycle > 850 && cycle < 1550) ? (int)(110 * sinf(PI * (cycle - 850) / 700.0f)) : 0;
      if (last) jump = 0;
      else {
        canvas->fillRect(bx, 300, 40, 40, DARK);
        canvas->fillRect(bx + 8, 308, 24, 24, MID);
        if (jump && newStep(t / 1800)) sweep(500, 1300, 90);
        int coin = 520 - ((cycle + 400) % 1800) * 400 / 1200;
        canvas->fillRect(coin, 185, 20, 28, DARK);
        canvas->fillRect(coin + 6, 191, 8, 16, LIGHT);
      }
      int hy = 300 - jump;  // two square eyes on little feet
      canvas->fillRect(88, hy - 30, 28, 58, DARK);
      canvas->fillRect(128, hy - 30, 28, 58, DARK);
      int step = (t / 150) % 2 ? 8 : 0;
      canvas->fillRect(86 + step, hy + 30, 26, 10, DARK);
      canvas->fillRect(132 - step, hy + 30, 26, 10, DARK);
      canvas->setTextColor(DARK);
      canvas->setTextSize(4);
      if (last) {
        if (newStep(100)) { sweep(1000, 1000, 90); sweep(1500, 1500, 90); sweep(2000, 2000, 180); }
        canvas->setCursor(233 - 6 * 12, 130);
        canvas->print("YOU WIN!");
      } else {
        canvas->setCursor(170, 80);
        canvas->print("x");
        canvas->print((int)min(t / 1800, 9UL));
      }
      break;
    }
    case A_MIST: {  // a sad split-leaf plant perks up after a misting
      float perk = constrain(((int)t - 3000) / 1500.0f, 0.0f, 1.0f);
      bool spraying = t > 1500 && t < 3600 && (t / 350) % 2;
      eyes(perk < 1 ? 30 : 0, -55, perk < 1 ? 70 : 14);
      int droop = (int)(55 * (1 - perk));
      const int lx[3] = {252, 318, 382}, ly[3] = {300, 262, 300};
      for (int i = 0; i < 3; i++) {
        int x = lx[i], y = ly[i] + droop;
        canvas->drawLine(318, 360, x, y, C_LEAF);
        canvas->drawLine(319, 360, x + 1, y, C_LEAF);
        canvas->fillEllipse(x, y, 30, 24, C_LEAF);
        for (int k = -1; k <= 1; k += 2)  // the splits in the leaf
          canvas->fillTriangle(x + k * 32, y - 10, x + k * 32, y + 6, x + k * 8, y + 1, COLOR_BG);
        canvas->drawLine(x, y - 18, x, y + 18, COLOR_BG);
      }
      canvas->fillRoundRect(282, 355, 72, 60, 10, C_BROWN);
      canvas->fillRect(274, 352, 88, 12, C_BROWN);
      if (t < 4200) {  // spray bottle
        canvas->fillRoundRect(90, 290, 50, 75, 12, C_BLUE);
        canvas->fillRect(103, 270, 24, 22, C_WHITE);
        canvas->fillRect(103, 262, 48, 14, C_WHITE);
      }
      if (spraying) {
        if (newStep(t / 700)) sweep(3000, 2200, 60);
        for (int i = 0; i < 18; i++) {
          int d = random(20, 140);
          canvas->fillCircle(155 + d, 268 + random(-d / 3, d / 3 + 1), 3, C_BLUE);
        }
      }
      if (t > 4600)
        for (int i = 0; i < 4; i++) {
          int x = 235 + i * 55, y = 215 + (i % 2) * 20;
          if ((t / 250 + i) % 2) {
            canvas->fillRect(x - 10, y - 1, 21, 3, C_YELLOW);
            canvas->fillRect(x - 1, y - 10, 3, 21, C_YELLOW);
          }
        }
      break;
    }
  }
  canvas->setRotation(0);
  canvas->flush();
}

void animBegin() {
  static int testStep = 0;
  if (TEST_ANIMATIONS) animNow = TEST_LIST[testStep++ % 4];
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
