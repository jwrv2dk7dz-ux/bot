#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include "config.h"

// CO5300 QSPI pins from your working baseline
#define LCD_CS   12
#define LCD_SCK  38
#define LCD_D0   4
#define LCD_D1   5
#define LCD_D2   6
#define LCD_D3   7
#define LCD_RST  39

Arduino_DataBus *bus    = new Arduino_ESP32QSPI(LCD_CS, LCD_SCK, LCD_D0, LCD_D1, LCD_D2, LCD_D3);
Arduino_GFX     *gfx    = new Arduino_CO5300(bus, LCD_RST, 0, SCREEN_W, SCREEN_H, 2, 0, 0, 0);
Arduino_GFX     *canvas = new Arduino_Canvas(SCREEN_W, SCREEN_H, gfx, 0, 0, 0);

enum AppMode {
  MODE_COMPANION,
  MODE_FOCUS,
  MODE_MUSIC,
  MODE_SLEEP
};

enum FocusPhase {
  FOCUS_PICK,
  FOCUS_RUNNING,
  FOCUS_DONE
};

enum Mood {
  MOOD_IDLE,
  MOOD_HAPPY,
  MOOD_SLEEPY,
  MOOD_CURIOUS
};

enum BlinkState {
  BLINK_IDLE,
  BLINK_CLOSING,
  BLINK_HOLD,
  BLINK_OPENING
};

struct WeatherState {
  bool valid = false;
  float tempC = 0.0f;
  int code = 0;
  bool cloudy = false;
  bool snowing = false;
  bool snowGround = false;
  unsigned long lastFetchMs = 0;
};

AppMode currentMode = MODE_COMPANION;
Mood currentMood = MOOD_IDLE;
BlinkState blinkState = BLINK_IDLE;
WeatherState weather;

bool weatherOverlayEnabled = false;
bool needsRedraw = true;

// Eye geometry
int eyeWidth  = 84;
int eyeHeight = 110;
int eyeRadius = 26;
int leftEyeX  = 155;
int rightEyeX = 311;
int baseEyeY  = 215;
int offsetX = 0;
int offsetY = 0;
int currentEyeHeight = 110;

unsigned long nextBlinkTime = 0;
unsigned long nextLookTime  = 0;
unsigned long blinkStepTime = 0;
const int blinkStepMs = 12;

// Focus state
FocusPhase focusPhase = FOCUS_PICK;
int focusIndex = 0;
unsigned long focusDurationMs = 15UL * 60UL * 1000UL;
unsigned long focusStartMs = 0;

// Button gesture state (active-low with internal pullup)
bool lastBtnRaw = HIGH;
bool btnStable = HIGH;
unsigned long lastBtnEdgeMs = 0;
uint8_t pendingClicks = 0;
unsigned long firstClickMs = 0;

// Servo angle stubs (wire ESP32Servo/LEDC once servos arrive)
int leftServoTarget = 90;
int rightServoTarget = 90;

void setServosForMode(AppMode mode) {
  if (mode == MODE_MUSIC) {
    leftServoTarget = 165;
    rightServoTarget = 15;
  } else if (mode == MODE_SLEEP) {
    leftServoTarget = 90;
    rightServoTarget = 90;
  } else {
    leftServoTarget = 90;
    rightServoTarget = 90;
  }
}

bool isUkSleepyWindow() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10)) return false;
  return (timeinfo.tm_hour >= SLEEPY_START_HOUR && timeinfo.tm_hour < SLEEPY_END_HOUR);
}

void enterMode(AppMode next) {
  currentMode = next;
  setServosForMode(next);
  if (next == MODE_FOCUS) {
    focusPhase = FOCUS_PICK;
  }
  needsRedraw = true;
}

void updateTimeAndWeather(unsigned long now) {
  static bool ntpStarted = false;
  if (WiFi.status() == WL_CONNECTED && !ntpStarted) {
    configTzTime(TZ_EUROPE_LONDON, "pool.ntp.org", "time.nist.gov");
    ntpStarted = true;
  }

  if (WiFi.status() == WL_CONNECTED &&
      (!weather.valid || (now - weather.lastFetchMs >= WEATHER_REFRESH_MS))) {
    weather.lastFetchMs = now;
    HTTPClient http;
    // Open-Meteo endpoint stub: wire LATITUDE/LONGITUDE from secrets.h once added
    http.setTimeout(4000);
    String url = "https://api.open-meteo.com/v1/forecast?latitude=53.408&longitude=-2.149&current=temperature_2m,weather_code&timezone=Europe%2FLondon";
    if (http.begin(url)) {
      if (http.GET() == HTTP_CODE_OK) {
        String body = http.getString();
        int tIdx = body.indexOf("\"temperature_2m\":");
        if (tIdx >= 0) weather.tempC = body.substring(tIdx + 17).toFloat();
        int cIdx = body.indexOf("\"weather_code\":");
        if (cIdx >= 0) weather.code = body.substring(cIdx + 15).toInt();
        weather.snowing    = (weather.code >= 71 && weather.code <= 77) || (weather.code >= 85 && weather.code <= 86);
        weather.snowGround = weather.snowing || (weather.code == 70);
        weather.cloudy     = (weather.code >= 2 && weather.code <= 3) || (weather.code == 45 || weather.code == 48);
        weather.valid      = true;
        needsRedraw        = true;
      }
      http.end();
    }
  }
}

void drawWeatherOverlay(unsigned long now) {
  if (!weatherOverlayEnabled || !weather.valid) return;

  if (weather.cloudy) {
    canvas->fillCircle(95, 72, 26, COLOR_CLOUD);
    canvas->fillCircle(122, 66, 32, COLOR_CLOUD);
    canvas->fillCircle(150, 74, 24, COLOR_CLOUD);
    canvas->fillCircle(330, 76, 26, COLOR_CLOUD);
    canvas->fillCircle(358, 70, 30, COLOR_CLOUD);
  }

  if (weather.snowGround) {
    canvas->fillRect(80, 412, 306, 26, COLOR_SNOW);
  }

  if (weather.snowing) {
    for (int i = 0; i < 24; i++) {
      int sx = 70 + ((i * 37 + (int)(now / 40)) % 326);
      int sy = 50 + ((i * 53 + (int)(now / 18)) % 355);
      canvas->fillCircle(sx, sy, 3, COLOR_SNOW);
    }
  }
}

void drawEyesFrame(int h, int ox, int oy, bool happyChevrons, bool drawGlasses) {
  int leftCenterX  = leftEyeX + ox;
  int rightCenterX = rightEyeX + ox;
  int centerY      = baseEyeY + oy;

  if (happyChevrons) {
    for (int t = 0; t < 8; t++) {
      canvas->drawLine(leftCenterX - 42, centerY + 12 - t, leftCenterX, centerY - 28 - t, COLOR_EYE);
      canvas->drawLine(leftCenterX, centerY - 28 - t, leftCenterX + 42, centerY + 12 - t, COLOR_EYE);
      canvas->drawLine(rightCenterX - 42, centerY + 12 - t, rightCenterX, centerY - 28 - t, COLOR_EYE);
      canvas->drawLine(rightCenterX, centerY - 28 - t, rightCenterX + 42, centerY + 12 - t, COLOR_EYE);
    }
  } else if (h <= 12) {
    int blinkY = centerY - 4;
    // Fixed argument order: (x, y, w, h, r, color)
    canvas->fillRoundRect(leftCenterX - eyeWidth / 2, blinkY, eyeWidth, 8, 4, COLOR_EYE);
    canvas->fillRoundRect(rightCenterX - eyeWidth / 2, blinkY, eyeWidth, 8, 4, COLOR_EYE);
  } else {
    int topY = centerY - h / 2;
    canvas->fillRoundRect(leftCenterX - eyeWidth / 2, topY, eyeWidth, h, eyeRadius, COLOR_EYE);
    canvas->fillRoundRect(rightCenterX - eyeWidth / 2, topY, eyeWidth, h, eyeRadius, COLOR_EYE);
  }

  if (drawGlasses) {
    int gw = 116, gh = 92, gy = centerY - gh / 2;
    canvas->drawRect(leftCenterX - gw / 2, gy, gw, gh, COLOR_GLASSES);
    canvas->drawRect(leftCenterX - gw / 2 + 1, gy + 1, gw - 2, gh - 2, COLOR_GLASSES);
    canvas->drawRect(rightCenterX - gw / 2, gy, gw, gh, COLOR_GLASSES);
    canvas->drawRect(rightCenterX - gw / 2 + 1, gy + 1, gw - 2, gh - 2, COLOR_GLASSES);
    canvas->fillRect(leftCenterX + gw / 2, centerY - 4, rightCenterX - leftCenterX - gw, 8, COLOR_GLASSES);
  }
}

void renderFrame(unsigned long now) {
  canvas->fillScreen(COLOR_BG);

  switch (currentMode) {
    case MODE_COMPANION: {
      int h = eyeHeight;
      int ox = offsetX;
      int oy = offsetY;
      if (currentMood == MOOD_SLEEPY) h = h / 2;
      else if (currentMood == MOOD_HAPPY) h = (int)(h * 1.15f);
      else if (currentMood == MOOD_CURIOUS) { h = (int)(h * 0.9f); ox += 14; }

      int activeH = (blinkState == BLINK_IDLE) ? h : min(h, currentEyeHeight);
      drawEyesFrame(activeH, ox, oy, false, false);
      drawWeatherOverlay(now);
      break;
    }

    case MODE_FOCUS: {
      if (focusPhase == FOCUS_PICK) {
        canvas->setTextColor(COLOR_TEXT);
        canvas->setTextSize(3);
        canvas->setCursor(120, 110);
        canvas->print("FOCUS TIMER");
        for (int i = 0; i < 4; i++) {
          int y = 165 + i * 44;
          if (i == focusIndex) canvas->fillRect(135, y - 4, 196, 36, COLOR_EYE);
          canvas->setTextColor(i == focusIndex ? COLOR_BG : COLOR_TEXT);
          canvas->setCursor(165, y + 4);
          canvas->print(FOCUS_OPTIONS[i]);
          canvas->print(" MIN");
        }
        canvas->fillRoundRect(153, 352, 160, 48, 10, COLOR_GLASSES);
        canvas->setTextColor(COLOR_TEXT);
        canvas->setCursor(195, 365);
        canvas->print("START");
      } else {
        drawEyesFrame(eyeHeight, 0, 0, false, true);
        unsigned long elapsed = min(focusDurationMs, now - focusStartMs);
        float ratio = (focusDurationMs > 0) ? (float)elapsed / (float)focusDurationMs : 1.0f;
        int barW = 300;
        int barX = (SCREEN_W - barW) / 2;
        canvas->fillRect(barX, 370, barW, 22, COLOR_BAR_BG);
        canvas->fillRect(barX, 370, (int)(barW * ratio), 22, COLOR_BAR_FG);
        if (elapsed >= focusDurationMs) focusPhase = FOCUS_DONE;
      }
      break;
    }

    case MODE_MUSIC: {
      drawEyesFrame(eyeHeight, 0, 0, true, false);
      const int bars = 12;
      int startX = 83;
      int gap = 26;
      for (int i = 0; i < bars; i++) {
        int val = 20 + (int)(75.0f * (0.5f + 0.5f * sinf(now * 0.008f + i * 0.7f)));
        canvas->fillRect(startX + i * gap, 415 - val, 18, val, COLOR_EYE);
      }
      break;
    }

    case MODE_SLEEP: {
      drawEyesFrame(6, 0, 0, false, false);
      break;
    }
  }

  canvas->flush();
  needsRedraw = false;
}

void updateBlink(unsigned long now) {
  switch (blinkState) {
    case BLINK_IDLE:
      if (now >= nextBlinkTime) { blinkState = BLINK_CLOSING; blinkStepTime = now; }
      break;
    case BLINK_CLOSING:
      if (now - blinkStepTime >= blinkStepMs) {
        blinkStepTime = now;
        currentEyeHeight -= 20;
        if (currentEyeHeight <= 10) { currentEyeHeight = 10; blinkState = BLINK_HOLD; }
        needsRedraw = true;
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
        needsRedraw = true;
      }
      break;
  }
}

void handleScreenTap(int x, int y, unsigned long now) {
  if (currentMode == MODE_SLEEP) {
    enterMode(MODE_COMPANION);
    return;
  }
  if (currentMode == MODE_COMPANION) {
    weatherOverlayEnabled = !weatherOverlayEnabled;
    needsRedraw = true;
    return;
  }
  if (currentMode == MODE_FOCUS && focusPhase == FOCUS_PICK) {
    if (y >= 345 && y <= 410) {
      focusDurationMs = (unsigned long)FOCUS_OPTIONS[focusIndex] * 60UL * 1000UL;
      focusStartMs = now;
      focusPhase = FOCUS_RUNNING;
      needsRedraw = true;
    } else {
      focusIndex = (focusIndex + 1) % 4;
      needsRedraw = true;
    }
    return;
  }
  enterMode(MODE_COMPANION);
}

void pollButton(unsigned long now) {
  bool raw = digitalRead(PIN_BUTTON);
  if (raw != lastBtnRaw) {
    lastBtnRaw = raw;
    lastBtnEdgeMs = now;
  }
  if ((now - lastBtnEdgeMs) >= DEBOUNCE_MS && raw != btnStable) {
    btnStable = raw;
    if (btnStable == LOW) {
      if (pendingClicks == 0) firstClickMs = now;
      pendingClicks++;
    }
  }

  if (pendingClicks > 0 && (now - firstClickMs) >= DOUBLE_PRESS_WINDOW_MS) {
    if (pendingClicks == 1) {
      enterMode(MODE_FOCUS);
    } else {
      enterMode(currentMode == MODE_MUSIC ? MODE_COMPANION : MODE_MUSIC);
    }
    pendingClicks = 0;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  randomSeed(analogRead(1));

  if (!canvas->begin()) Serial.println("Display init failed!");
  canvas->fillScreen(COLOR_BG);
  canvas->flush();

  nextBlinkTime = millis() + 2500;
  nextLookTime  = millis() + 3500;
  needsRedraw   = true;
}

void loop() {
  unsigned long now = millis();
  pollButton(now);
  updateTimeAndWeather(now);

  if (currentMode == MODE_COMPANION) {
    static unsigned long lastSleepCheck = 0;
    if (now - lastSleepCheck >= 5000) {
      lastSleepCheck = now;
      Mood target = isUkSleepyWindow() ? MOOD_SLEEPY : MOOD_IDLE;
      if (target != currentMood) { currentMood = target; needsRedraw = true; }
    }
    updateBlink(now);
    if (now >= nextLookTime) {
      offsetX = random(-22, 23);
      offsetY = random(-15, 16);
      nextLookTime = now + random(2000, 4500);
      needsRedraw = true;
    }
  } else if (currentMode == MODE_FOCUS && focusPhase == FOCUS_RUNNING) {
    static unsigned long lastFocusTick = 0;
    if (now - lastFocusTick >= 1000) { lastFocusTick = now; needsRedraw = true; }
  } else if (currentMode == MODE_MUSIC) {
    static unsigned long lastEqTick = 0;
    if (now - lastEqTick >= 60) { lastEqTick = now; needsRedraw = true; }
  }

  if (needsRedraw) {
    renderFrame(now);
  }
}
