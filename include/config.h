#pragma once
#include <Arduino.h>

// Display geometry (466x466 round CO5300 AMOLED)
static constexpr int SCREEN_W = 466;
static constexpr int SCREEN_H = 466;

// Rear header candidate pins (verify against Rev1.1 schematic before soldering)
static constexpr int PIN_BUTTON       = 16;
static constexpr int PIN_SERVO_LEFT   = 17;
static constexpr int PIN_SERVO_RIGHT  = 18;

// Colours (RGB565)
static constexpr uint16_t COLOR_BG        = 0x0000;
static constexpr uint16_t COLOR_EYE       = 0x5FE8; // Mint green
static constexpr uint16_t COLOR_GLASSES   = 0xF800; // Red square frames
static constexpr uint16_t COLOR_BAR_FG    = 0x07E0;
static constexpr uint16_t COLOR_BAR_BG    = 0x2104;
static constexpr uint16_t COLOR_SNOW      = 0xFFFF;
static constexpr uint16_t COLOR_CLOUD     = 0xBDF7;
static constexpr uint16_t COLOR_TEXT      = 0xFFFF;

// Timezone (UK GMT/BST)
static constexpr const char* TZ_EUROPE_LONDON = "GMT0BST,M3.5.0/1,M10.5.0/2";
static constexpr int SLEEPY_START_HOUR = 16; // 4:00 PM
static constexpr int SLEEPY_END_HOUR   = 24; // Midnight

// Focus options (minutes)
static constexpr int FOCUS_OPTIONS[4] = {15, 30, 45, 60};

// Timing (ms)
static constexpr unsigned long DOUBLE_PRESS_WINDOW_MS = 320;
static constexpr unsigned long DEBOUNCE_MS            = 35;
static constexpr unsigned long WEATHER_REFRESH_MS     = 15UL * 60UL * 1000UL;
