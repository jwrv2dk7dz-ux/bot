#pragma once
#include <Arduino.h>

// Display (CO5300 QSPI)
#define LCD_CS   12
#define LCD_SCK  38
#define LCD_D0   4
#define LCD_D1   5
#define LCD_D2   6
#define LCD_D3   7
#define LCD_RST  39

// I2C (touch + IMU)
#define I2C_SDA  15
#define I2C_SCL  14
#define TP_INT   11
#define TP_RST   40

// Buttons (pressed = connected to GND)
#define BTN_BOOT 0    // on the board
#define BTN_EXT  16   // your push button

// Colours (RGB565)
const uint16_t COLOR_BG  = 0x0000;
const uint16_t COLOR_EYE   = 0x8CDC;  // muted lavender-blue
const uint16_t COLOR_IDLE  = 0x5FE8;  // original green
const uint16_t COLOR_PINK  = 0xFB56;
const uint16_t COLOR_DIM   = 0x4AAD;  // slate, for clock and keyboard
const uint16_t COLOR_SLEEP = 0x3B5F;  // blue

// Tilt tuning (degrees away from the position it booted in)
const float SLEEP_ANGLE   = 55;
const float UPRIGHT_ANGLE = 25;
const unsigned long TILT_HOLD_MS = 500;
const unsigned long REARM_MS     = 1000;
