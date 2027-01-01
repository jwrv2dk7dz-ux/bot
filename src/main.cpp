#include <Arduino.h>
#include <Wire.h>
#include "modes.h"

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("DESKTOP_BOOT");

  if (!canvas->begin()) Serial.println("Display init failed!");

  Wire.begin(I2C_SDA, I2C_SCL);
  touchBegin();
  buttonBegin();
  imuBegin();

  randomSeed(esp_random());
  resetEyes();
  settingsLoad();
  audioBegin();
  chirpStart();
}

void loop() {
  updateModes();
}
