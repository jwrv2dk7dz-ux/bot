#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <driver/i2s.h>
#include <math.h>

// IO16 stays free for your button: the codec clock is on IO42
#define AUDIO_RATE 16000
#define PA_PIN 46
const float CHIRP_VOLUME = 6000;  // up to 32000

void codecWrite(uint8_t addr, const uint8_t pairs[][2], int n) {
  for (int i = 0; i < n; i++) {
    Wire.beginTransmission(addr);
    Wire.write(pairs[i][0]);
    Wire.write(pairs[i][1]);
    if (Wire.endTransmission() != 0) { Serial.printf("Codec 0x%02X not answering\n", addr); return; }
    delay(2);
  }
}

void audioBegin() {
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX);
  cfg.sample_rate = AUDIO_RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8;
  cfg.dma_buf_len = 256;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;
  cfg.fixed_mclk = AUDIO_RATE * 256;
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);

  i2s_pin_config_t pins = {};
  pins.mck_io_num = 42;
  pins.bck_io_num = 9;
  pins.ws_io_num = 45;
  pins.data_out_num = 8;
  pins.data_in_num = 10;
  i2s_set_pin(I2S_NUM_0, &pins);

  // speaker codec (ES8311)
  static const uint8_t spkReset[][2] = {{0x00, 0x1F}};
  codecWrite(0x18, spkReset, 1);
  delay(20);
  static const uint8_t spk[][2] = {
    {0x00,0x00},{0x00,0x80},{0x01,0x3F},{0x02,0x00},{0x03,0x10},{0x04,0x10},{0x05,0x00},
    {0x06,0x03},{0x07,0x00},{0x08,0xFF},{0x09,0x0C},{0x0A,0x0C},{0x0D,0x01},{0x0E,0x02},
    {0x12,0x00},{0x13,0x10},{0x1C,0x6A},{0x37,0x08},{0x32,0xB0}};
  codecWrite(0x18, spk, sizeof(spk) / 2);

  // microphone codec (ES7210), mics 1 and 2
  static const uint8_t mic[][2] = {
    {0x00,0xFF},{0x00,0x41},{0x01,0x3F},{0x09,0x30},{0x0A,0x30},{0x23,0x2A},{0x22,0x0A},
    {0x20,0x0A},{0x21,0x2A},{0x08,0x00},{0x40,0x43},{0x41,0x70},{0x42,0x70},{0x07,0x20},
    {0x02,0xC1},{0x04,0x01},{0x05,0x00},{0x11,0x60},{0x12,0x00},{0x4B,0xFF},{0x4C,0xFF},
    {0x01,0x34},{0x06,0x00},{0x47,0x08},{0x48,0x08},{0x49,0x08},{0x4A,0x08},{0x4B,0x00},
    {0x43,0x1A},{0x44,0x1A},{0x40,0x43},{0x00,0x71},{0x00,0x41}};
  codecWrite(0x40, mic, sizeof(mic) / 2);

  pinMode(PA_PIN, OUTPUT);
  digitalWrite(PA_PIN, HIGH);  // speaker amplifier on
}

// a short swooping beep from one pitch to another
void sweep(float from, float to, int ms) {
  int16_t buf[256];
  int total = AUDIO_RATE * ms / 1000;
  float phase = 0;
  for (int done = 0; done < total;) {
    int n = min(128, total - done);
    for (int i = 0; i < n; i++, done++) {
      float t = (float)done / total;
      phase += 2 * PI * (from + (to - from) * t) / AUDIO_RATE;
      int16_t s = sinf(phase) * CHIRP_VOLUME * sinf(PI * t);  // soft edges
      buf[2 * i] = buf[2 * i + 1] = s;
    }
    size_t written;
    i2s_write(I2S_NUM_0, buf, n * 4, &written, portMAX_DELAY);
  }
}

void chirpStart() { sweep(600, 1200, 90); sweep(900, 1800, 90); sweep(1500, 2400, 120); }
void chirpWake()  { sweep(500, 900, 120); sweep(1100, 2000, 100); }
void chirpDone()  { for (int i = 0; i < 3; i++) { sweep(1400, 2200, 100); sweep(2200, 1600, 100); sweep(0, 0, 90); } }

// fills nine bar heights (10 to 110) from what the mics hear, low to high pitch
void micBars(int *bars) {
  static int16_t buf[1024];
  static float loudest = 400;
  const float freqs[9] = {100, 180, 300, 500, 800, 1300, 2100, 3400, 5500};
  size_t got = 0;
  for (int i = 0; i < 8; i++) {  // skip to recent sound
    i2s_read(I2S_NUM_0, buf, sizeof(buf), &got, 0);
    if (got < sizeof(buf)) break;
  }
  i2s_read(I2S_NUM_0, buf, sizeof(buf), &got, pdMS_TO_TICKS(50));
  int n = got / 4;
  if (n == 0) return;

  float amp[9], top = 0;
  for (int b = 0; b < 9; b++) {  // Goertzel filter per bar
    float k = 2 * cosf(2 * PI * freqs[b] / AUDIO_RATE), s1 = 0, s2 = 0;
    for (int i = 0; i < n; i++) {
      float s = buf[2 * i] + k * s1 - s2;
      s2 = s1; s1 = s;
    }
    amp[b] = 2 * sqrtf(fabsf(s1 * s1 + s2 * s2 - k * s1 * s2)) / n;
    top = max(top, amp[b]);
  }
  loudest = max(max(top, loudest * 0.97f), 400.0f);  // auto volume
  for (int b = 0; b < 9; b++) {
    int h = 10 + (int)(100 * sqrtf(amp[b] / loudest));
    bars[b] = max(h, bars[b] - 10);  // fall gently
  }
}
