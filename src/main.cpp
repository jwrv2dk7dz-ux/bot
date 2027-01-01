#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// Standard Waveshare ESP32-S3-Touch-AMOLED-1.75 (CO5300 QSPI) pins
#define LCD_CS   12
#define LCD_SCK  38
#define LCD_D0   4
#define LCD_D1   5
#define LCD_D2   6
#define LCD_D3   7
#define LCD_RST  39

Arduino_DataBus *bus = new Arduino_ESP32QSPI(
  LCD_CS, LCD_SCK, LCD_D0, LCD_D1, LCD_D2, LCD_D3
);
Arduino_GFX *gfx = new Arduino_CO5300(bus, LCD_RST, 0 /* rotation */, 466, 466, 2, 0, 0, 0);
Arduino_GFX *canvas = new Arduino_Canvas(466, 466, gfx, 0, 0, 0);


// Colours (RGB565)
const uint16_t COLOR_BG  = 0x0000; // Pure AMOLED black
const uint16_t COLOR_EYE = 0x5FE8; // Soft bright mint/green like your sketch

// Eye geometry
int eyeWidth  = 84;
int eyeHeight = 110;
int eyeRadius = 26;
int leftEyeX  = 155;
int rightEyeX = 311;
int baseEyeY  = 215;

int offsetX = 0;
int offsetY = 0;
unsigned long nextBlinkTime = 0;
unsigned long nextLookTime  = 0;
enum Mood {
  MOOD_IDLE,
  MOOD_HAPPY,
  MOOD_SLEEPY,
  MOOD_CURIOUS
};
Mood currentMood = MOOD_IDLE;

enum AppMode {
  MODE_COMPANION,
  MODE_FOCUS,
  MODE_STATUS
};

AppMode currentMode = MODE_COMPANION;

enum BlinkState {
  BLINK_IDLE,
  BLINK_CLOSING,
  BLINK_HOLD,
  BLINK_OPENING
};

BlinkState blinkState = BLINK_IDLE;
unsigned long blinkStepTime = 0;
int currentEyeHeight = 110; // matches eyeHeight (line 26)
const int blinkStepMs = 12;

const char* moodNames[] = {"IDLE", "HAPPY", "SLEEPY", "CURIOUS"};
void drawEyes(int h, int ox, int oy);
void updateBlink();
void setMood(Mood m) {
  currentMood = m;
  Serial.print("MOOD: ");
  Serial.println(moodNames[m]);
  drawEyes(eyeHeight, offsetX, offsetY);
}

void drawEyes(int h, int ox, int oy) {
  if (currentMood == MOOD_SLEEPY) h = h / 2;
  else if (currentMood == MOOD_HAPPY) h = (int)(h * 1.15);
  else if (currentMood == MOOD_CURIOUS) {
    h = (int)(h * 0.9);
    ox += 14;
  }

    canvas->fillScreen(COLOR_BG);

  int topY = baseEyeY - (h / 2) + oy;
  int leftX = leftEyeX - (eyeWidth / 2) + ox;
  int rightX = rightEyeX - (eyeWidth / 2) + ox;

  if (h <= 12) {
    int blinkY = baseEyeY + oy - 4;
    canvas->fillRoundRect(blinkY, leftX, 8, eyeWidth, 4, COLOR_EYE);
    canvas->fillRoundRect(blinkY, rightX, 8, eyeWidth, 4, COLOR_EYE);
  } else {
    canvas->fillRoundRect(topY, leftX, h, eyeWidth, eyeRadius, COLOR_EYE);
    canvas->fillRoundRect(topY, rightX, h, eyeWidth, eyeRadius, COLOR_EYE);
  }

  canvas->flush();

}


void updateBlink() {
  unsigned long now = millis();

  switch (blinkState) {
    case BLINK_IDLE:
      if (now >= nextBlinkTime) {
        blinkState = BLINK_CLOSING;
        blinkStepTime = now;
      }
      break;

    case BLINK_CLOSING:
      if (now - blinkStepTime >= blinkStepMs) {
        blinkStepTime = now;
        currentEyeHeight -= 20;
        if (currentEyeHeight <= 10) {
          currentEyeHeight = 10;
          blinkState = BLINK_HOLD;
        }
        drawEyes(currentEyeHeight, offsetX, offsetY);
      }
      break;

    case BLINK_HOLD:
      if (now - blinkStepTime >= 60) {
        blinkState = BLINK_OPENING;
        blinkStepTime = now;
      }
      break;

    case BLINK_OPENING:
      if (now - blinkStepTime >= blinkStepMs) {
        blinkStepTime = now;
        currentEyeHeight += 20;
        if (currentEyeHeight >= eyeHeight) {
          currentEyeHeight = eyeHeight;
          blinkState = BLINK_IDLE;
          nextBlinkTime = now + random(2500, 6000);
          drawEyes(eyeHeight, offsetX, offsetY);
          break;
        }
        drawEyes(currentEyeHeight, offsetX, offsetY);
      }
      break;
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("DESKTOP_BOOT");
  delay(200);

    if (!canvas->begin()) {
    Serial.println("Display init failed!");
  }
  canvas->fillScreen(COLOR_BG);
  canvas->flush();


  drawEyes(eyeHeight, 0, 0);
  randomSeed(analogRead(1));
  nextBlinkTime = millis() + 2500;
  nextLookTime  = millis() + 3500;
}

void loop() {
  unsigned long now = millis();
  static unsigned long lastPing = 0;
if (now - lastPing >= 2000) {
  lastPing = now;
  Serial.println("ALIVE");
}


  switch (currentMode) {
    case MODE_COMPANION: {
      static unsigned long lastMoodChange = 0;
      if (now - lastMoodChange >= 8000) {
        lastMoodChange = now;
        int nextMood = (currentMood + 1) % 4;
        setMood((Mood)nextMood);
      }
      updateBlink();
      break;
    }
    case MODE_FOCUS:
    case MODE_STATUS:
      break;
  }
  

  if (now >= nextLookTime) {
    offsetX = random(-22, 23);
    offsetY = random(-15, 16);
    drawEyes(eyeHeight, offsetX, offsetY);
    nextLookTime = now + random(2000, 4500);
  }
}
