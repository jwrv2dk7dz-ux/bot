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
Arduino_GFX *gfx = new Arduino_CO5300(bus, LCD_RST, 0 /* rotation */, 466, 466, 6, 0, 6, 0);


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

const char* moodNames[] = {"IDLE", "HAPPY", "SLEEPY", "CURIOUS"};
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

  // Clear the eye zone
  gfx->fillRect(50, 110, 366, 195, COLOR_BG);

  int topY = baseEyeY - (h / 2) + oy;
  if (h <= 12) {
    gfx->fillRoundRect(leftEyeX - (eyeWidth / 2) + ox, baseEyeY + oy - 4, eyeWidth, 8, 4, COLOR_EYE);
    gfx->fillRoundRect(rightEyeX - (eyeWidth / 2) + ox, baseEyeY + oy - 4, eyeWidth, 8, 4, COLOR_EYE);
  } else {
    gfx->fillRoundRect(leftEyeX - (eyeWidth / 2) + ox, topY, eyeWidth, h, eyeRadius, COLOR_EYE);
    gfx->fillRoundRect(rightEyeX - (eyeWidth / 2) + ox, topY, eyeWidth, h, eyeRadius, COLOR_EYE);
  }
}

  
  int topY = baseEyeY - (h / 2) + oy;
  if (h <= 12) {
    // Closed blink line
    gfx->fillRoundRect(leftEyeX - (eyeWidth / 2) + ox, baseEyeY + oy - 4, eyeWidth, 8, 4, COLOR_EYE);
    gfx->fillRoundRect(rightEyeX - (eyeWidth / 2) + ox, baseEyeY + oy - 4, eyeWidth, 8, 4, COLOR_EYE);
  } else {
    // Open curious eyes
    gfx->fillRoundRect(leftEyeX - (eyeWidth / 2) + ox, topY, eyeWidth, h, eyeRadius, COLOR_EYE);
    gfx->fillRoundRect(rightEyeX - (eyeWidth / 2) + ox, topY, eyeWidth, h, eyeRadius, COLOR_EYE);
  }
}

void blink() {
  for (int h = eyeHeight; h >= 10; h -= 20) {
    drawEyes(h, offsetX, offsetY);
    delay(12);
  }
  delay(60);
  for (int h = 10; h <= eyeHeight; h += 20) {
    drawEyes(h, offsetX, offsetY);
    delay(12);
  }
  drawEyes(eyeHeight, offsetX, offsetY);
}

void setup() {
  Serial.begin(115200);
  Serial.println("DESKTOP_BOOT");
  delay(200);

  if (!gfx->begin()) {
    Serial.println("Display init failed!");
  }
  gfx->fillScreen(COLOR_BG);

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
static unsigned long lastMoodChange = 0;
if (now - lastMoodChange >= 8000) {
  lastMoodChange = now;
  int nextMood = (currentMood + 1) % 4;
  setMood((Mood)nextMood);
}

  if (now >= nextBlinkTime) {
    blink();
    nextBlinkTime = now + random(2500, 6000);
  }

  if (now >= nextLookTime) {
    offsetX = random(-22, 23);
    offsetY = random(-15, 16);
    drawEyes(eyeHeight, offsetX, offsetY);
    nextLookTime = now + random(2000, 4500);
  }
}
