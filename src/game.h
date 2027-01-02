#pragma once
#include "display.h"
#include "audio.h"
#include "inputs.h"
#include "away.h"      // for centred()
#include "settings.h"  // for prefs (high score)

// Block Hop: tap (or press a button) to jump. Touch the top of the screen to leave.
const uint16_t PEA_PALE = 0x9DE1, PEA_LIGHT = 0x8D61, PEA_MID = 0x3346, PEA_DARK = 0x11C2;
const int GROUND = 330, HERO_X = 110;

enum GameState { G_READY, G_PLAYING, G_OVER };
GameState gameState = G_READY;
int score = 0, best = 0, kind = 0;
float obX = 500, jumpH = 0;
unsigned long jumpStart = 0, overAt = 0;

const char *THEME[5] = {"DESK", "GARDEN", "RETRO", "ROME", "WILDLIFE"};
// three obstacles per theme: width and height of each
const int OB_W[15] = {46, 56, 58,  44, 38, 58,  48, 46, 44,  40, 54, 38,  62, 40, 52};
const int OB_H[15] = {48, 56, 32,  60, 64, 42,  48, 58, 66,  66, 54, 60,  32, 46, 34};
const int RAVEN = 14;  // flies overhead: stay on the ground!

int theme() { return (score / 10) % 5; }

void nextObstacle() {
  kind = theme() * 3 + random(3);
  obX = 470 + random(0, 140);
}

void drawObstacle(int i, int x) {
  int w = OB_W[i], h = OB_H[i], y = GROUND - h;
  Arduino_GFX *c = canvas;
  switch (i) {
    case 0:  // mug
      c->fillCircle(x + 34, y + 24, 14, PEA_DARK); c->fillCircle(x + 34, y + 24, 7, PEA_PALE);
      c->fillRoundRect(x, y + 6, 36, h - 6, 6, PEA_DARK); c->fillRect(x + 6, y + 14, 24, 5, PEA_LIGHT);
      c->fillRect(x + 10, y - 8, 3, 10, PEA_MID); c->fillRect(x + 22, y - 12, 3, 12, PEA_MID); break;
    case 1:  // books
      for (int k = 0; k < 4; k++) {
        c->fillRect(x + (k % 2) * 6, y + k * 14, w - 8, 12, (k % 2) ? PEA_MID : PEA_DARK);
        c->fillRect(x + (k % 2) * 6 + 6, y + k * 14 + 4, 14, 3, PEA_PALE);
      } break;
    case 2:  // stapler
      c->fillRoundRect(x, y + 20, w, 12, 4, PEA_DARK); c->fillTriangle(x, y + 2, x, y + 14, x + w, y + 20, PEA_DARK);
      c->fillRoundRect(x, y, 30, 14, 6, PEA_MID); break;
    case 3:  // plant pot
      c->fillCircle(x + 12, y + 14, 12, PEA_MID); c->fillCircle(x + 30, y + 10, 13, PEA_MID); c->fillCircle(x + 22, y + 2, 10, PEA_DARK);
      c->fillRect(x + 2, y + 28, 40, 9, PEA_DARK); c->fillTriangle(x + 6, y + 37, x + 38, y + 37, x + 32, GROUND, PEA_DARK);
      c->fillTriangle(x + 6, y + 37, x + 12, GROUND, x + 32, GROUND, PEA_DARK); break;
    case 4:  // cactus
      c->fillRoundRect(x + 12, y, 16, h, 8, PEA_DARK); c->fillRoundRect(x, y + 18, 10, 24, 5, PEA_DARK);
      c->fillRect(x + 5, y + 34, 10, 8, PEA_DARK); c->fillRoundRect(x + 28, y + 10, 10, 24, 5, PEA_DARK);
      c->fillRect(x + 25, y + 26, 8, 8, PEA_DARK); break;
    case 5:  // watering can
      c->fillRoundRect(x + 16, y + 10, 30, h - 10, 6, PEA_DARK); c->drawCircle(x + 38, y + 12, 12, PEA_DARK);
      c->fillTriangle(x + 18, y + 20, x + 18, y + 34, x, y + 6, PEA_MID); c->fillRect(x - 4, y + 2, 12, 7, PEA_DARK); break;
    case 6:  // brick block
      c->fillRect(x, y, w, h, PEA_DARK);
      for (int r = 0; r < 3; r++) {
        c->fillRect(x, y + r * 16 + 14, w, 3, PEA_LIGHT);
        c->fillRect(x + ((r % 2) ? 12 : 30), y + r * 16, 3, 15, PEA_LIGHT);
      } break;
    case 7:  // game cartridge
      c->fillRoundRect(x, y, w, h, 5, PEA_DARK); c->fillRect(x + 7, y + 14, w - 14, 28, PEA_LIGHT);
      c->fillRect(x + 12, y + 20, w - 24, 5, PEA_MID); c->fillRect(x + 10, y + 4, w - 20, 3, PEA_MID); break;
    case 8:  // two floating-look blocks
      for (int k = 0; k < 2; k++) {
        c->fillRect(x + k * 4, y + k * 34, 36, 32, PEA_DARK); c->fillRect(x + k * 4 + 6, y + k * 34 + 6, 24, 20, PEA_MID);
        c->fillRect(x + k * 4 + 14, y + k * 34 + 12, 8, 8, PEA_PALE);
      } break;
    case 9:  // Roman column
      c->fillRect(x, y, w, 9, PEA_DARK); c->fillRect(x + 6, y + 9, w - 12, h - 18, PEA_MID);
      for (int k = 12; k < 32; k += 8) c->fillRect(x + k, y + 9, 3, h - 18, PEA_DARK);
      c->fillRect(x, GROUND - 9, w, 9, PEA_DARK); break;
    case 10:  // legion shield
      c->fillRoundRect(x + 4, y, w - 8, h, 10, PEA_DARK); c->drawRoundRect(x + 9, y + 5, w - 18, h - 10, 7, PEA_LIGHT);
      c->fillCircle(x + 27, y + 27, 9, PEA_LIGHT); c->fillRect(x + 25, y + 8, 4, 38, PEA_LIGHT); c->fillRect(x + 12, y + 25, 30, 4, PEA_LIGHT); break;
    case 11:  // amphora
      c->fillEllipse(x + 19, y + 34, 18, 24, PEA_DARK); c->fillRect(x + 13, y, 12, 16, PEA_DARK); c->fillRect(x + 8, y, 22, 5, PEA_DARK);
      c->drawLine(x + 8, y + 4, x + 1, y + 26, PEA_DARK); c->drawLine(x + 30, y + 4, x + 37, y + 26, PEA_DARK);
      c->fillRect(x + 4, y + 30, 30, 4, PEA_LIGHT); c->fillRect(x + 12, GROUND - 4, 14, 4, PEA_DARK); break;
    case 12:  // sleeping fox
      c->fillEllipse(x + 34, GROUND - 13, 26, 13, PEA_DARK); c->fillEllipse(x + 52, GROUND - 8, 12, 7, PEA_LIGHT);
      c->fillCircle(x + 13, GROUND - 13, 12, PEA_DARK); c->fillTriangle(x + 4, GROUND - 20, x + 8, y - 2, x + 14, GROUND - 23, PEA_DARK);
      c->fillTriangle(x + 14, GROUND - 23, x + 21, y - 2, x + 23, GROUND - 19, PEA_DARK);
      c->fillRect(x + 6, GROUND - 13, 9, 2, PEA_PALE);
      c->setTextColor(PEA_MID); c->setTextSize(2); c->setCursor(x + 26, y - 18 - (millis() / 300) % 6); c->print("z"); break;
    case 13: {  // rabbit
      int b = (millis() / 220) % 2 ? 4 : 0;
      c->fillEllipse(x + 22, GROUND - 14 - b, 18, 14, PEA_DARK); c->fillCircle(x + 10, GROUND - 28 - b, 10, PEA_DARK);
      c->fillEllipse(x + 8, GROUND - 44 - b, 4, 13, PEA_DARK); c->fillEllipse(x + 17, GROUND - 43 - b, 4, 12, PEA_DARK);
      c->fillCircle(x + 38, GROUND - 16 - b, 6, PEA_LIGHT); c->fillCircle(x + 7, GROUND - 30 - b, 2, PEA_PALE); break;
    }
    default: {  // raven, up in the air
      int f = (millis() / 150) % 2 ? -18 : 14;
      c->fillEllipse(x + 28, 222, 20, 10, PEA_DARK); c->fillCircle(x + 10, 216, 9, PEA_DARK);
      c->fillTriangle(x + 2, 212, x + 2, 219, x - 9, 219, PEA_MID); c->fillTriangle(x + 44, 222, x + 58, 214, x + 56, 230, PEA_DARK);
      c->fillTriangle(x + 20, 220, x + 40, 220, x + 36, 220 + f, PEA_DARK); c->fillCircle(x + 8, 214, 2, PEA_PALE); break;
    }
  }
}

void drawHero(int lift, bool running) {
  int feet = GROUND - lift;
  int step = running && !lift && (millis() / 120) % 2 ? 6 : 0;
  canvas->fillRect(HERO_X + 7 + step, feet - 10, 10, 10, PEA_DARK);
  canvas->fillRect(HERO_X + 27 - step, feet - 10, 10, 10, PEA_DARK);
  canvas->fillRoundRect(HERO_X, feet - 54, 44, 45, 12, PEA_DARK);     // pod body
  canvas->fillCircle(HERO_X + 22, feet - 35, 15, PEA_MID);            // face
  canvas->fillRect(HERO_X + 14, feet - 40, 6, 10, PEA_PALE);          // eyes
  canvas->fillRect(HERO_X + 25, feet - 40, 6, 10, PEA_PALE);
  canvas->fillRect(HERO_X + 17, feet - 62, 10, 8, PEA_MID);           // button on top
  canvas->fillRoundRect(HERO_X - 7, feet - 34 - (lift ? 10 : 0), 9, 18, 4, PEA_MID);  // arms
  canvas->fillRoundRect(HERO_X + 42, feet - 34 - (lift ? 10 : 0), 9, 18, 4, PEA_MID);
}

void drawGame() {
  canvas->setRotation(1);
  canvas->fillScreen(PEA_PALE);
  for (int i = 0; i < 3; i++) {  // drifting hills
    int x = 560 - (int)((millis() / 25 + i * 210) % 640);
    canvas->fillCircle(x, GROUND + 40, 75, PEA_LIGHT);
  }
  canvas->fillRect(0, GROUND, 466, 136, PEA_MID);
  canvas->fillRect(0, GROUND, 466, 5, PEA_DARK);
  if (gameState != G_READY) drawObstacle(kind, (int)obX);
  drawHero((int)jumpH, gameState == G_PLAYING);

  char text[20];
  centred(40, "EXIT", 3, PEA_DARK);
  snprintf(text, sizeof(text), "%d", score);
  centred(100, text, 6, PEA_DARK);
  if (gameState == G_READY) {
    centred(160, "BLOCK HOP", 5, PEA_DARK);
    centred(385, "tap to start", 2, PEA_PALE);
  } else if (gameState == G_OVER) {
    centred(160, "BONK!", 6, PEA_DARK);
    snprintf(text, sizeof(text), "best %d", best);
    centred(375, text, 3, PEA_PALE);
    centred(410, "tap to retry", 2, PEA_PALE);
  } else {
    centred(140, THEME[theme()], 3, PEA_MID);
  }
  canvas->setRotation(0);
  canvas->flush();
}

// true once for each new touch or button press
bool gamePress(bool &exitWanted) {
  static unsigned long lastIrq = 0;
  static bool wasDown = false;
  bool pressed = false;
  exitWanted = false;
  if (touchFlag) {
    touchFlag = false;
    unsigned long now = millis();
    int x, y;
    bool got = readTouch(x, y);
    if (now - lastIrq > 120) {
      pressed = true;
      if (got && y < 75) exitWanted = true;
    }
    lastIrq = now;
  }
  bool down = digitalRead(BTN_BOOT) == LOW || digitalRead(BTN_EXT) == LOW;
  if (down && !wasDown) pressed = true;
  wasDown = down;
  return pressed;
}

void gameBegin() {
  best = prefs.getInt("hop", 0);
  gameState = G_READY;
  score = 0;
  jumpH = 0;
  jumpStart = 0;
  touchFlag = false;
  drawGame();
}

// returns true when the player leaves
bool updateGame() {
  static unsigned long last = 0;
  bool leave;
  bool press = gamePress(leave);
  if (leave) return true;
  unsigned long now = millis();

  if (press) {
    if (gameState == G_PLAYING) {
      if (!jumpStart) { jumpStart = now; sweep(500, 1100, 40); }
    } else if (gameState == G_READY || now - overAt > 700) {
      gameState = G_PLAYING;
      score = 0;
      jumpStart = 0;
      jumpH = 0;
      nextObstacle();
      last = now;
    }
  }
  if (now - last < 30) return false;
  float dt = min((now - last) / 1000.0f, 0.06f);
  last = now;

  if (gameState == G_PLAYING) {
    if (jumpStart) {
      float p = (millis() - jumpStart) / 800.0f;
      if (p >= 1) { jumpStart = 0; jumpH = 0; }
      else jumpH = 140 * 4 * p * (1 - p);
    }
    obX -= min(200 + score * 5, 360) * dt;  // speeds up as you go
    if (obX + OB_W[kind] < 0) {
      score++;
      if (score % 10 == 0) { sweep(900, 1800, 100); sweep(1200, 2400, 120); }
      nextObstacle();
    }
    // a slightly forgiving collision box
    int top = kind == RAVEN ? 210 : GROUND - OB_H[kind] + 6;
    int bottom = kind == RAVEN ? 234 : GROUND;
    bool sideways = obX + 6 < HERO_X + 40 && obX + OB_W[kind] - 6 > HERO_X + 4;
    if (sideways && GROUND - jumpH - 2 > top && GROUND - jumpH - 58 < bottom) {
      gameState = G_OVER;
      overAt = now;
      if (score > best) prefs.putInt("hop", best = score);
      sweep(600, 150, 250);
    }
  }
  drawGame();
  return false;
}
