#include <Arduino.h>
#include <ESP_I2S.h>

I2SClass i2s;

const int I2S_BCLK = 4;
const int I2S_WS   = 5;
const int I2S_DIN  = 6;

void setup() {
  Serial.begin(115200);
  delay(2000);

  i2s.setPins(I2S_BCLK, I2S_WS, -1, I2S_DIN);
  if (!i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
                 I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println("Failed to initialize I2S!");
    while (1) delay(100);
  }
  Serial.println("I2S started");
}

void loop() {
  int32_t buf[256];
  size_t got = i2s.readBytes((char*)buf, sizeof(buf));
  int n = got / sizeof(int32_t);
  if (n == 0) {
    Serial.println("no data from I2S");
    delay(250);
    return;
  }

  static float avg = 0;
  static bool primed = false;

  float mn = 1e9f, mx = -1e9f;
  for (int i = 0; i < n; i++) {
    float s = buf[i] >> 14;
    if (!primed) { avg = s; primed = true; }   // start at first sample, not 0
    avg += (s - avg) / 256.0f;                 // slow-moving DC estimate
    float x = s - avg;                         // sound only, centered on 0
    if (x < mn) mn = x;
    if (x > mx) mx = x;
  }

  static unsigned long last = 0;
  if (millis() - last >= 250) {
    last = millis();
    Serial.printf("dc %.0f  min %.0f  max %.0f  p2p %.0f\n",
                  avg, mn, mx, mx - mn);
  }
}