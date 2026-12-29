#include <Arduino.h>
#include <ESP_I2S.h>
#include <math.h>

I2SClass i2s;

const int   I2S_BCLK = 4;
const int   I2S_WS   = 5;
const int   I2S_DIN  = 6;
const float FS       = 16000.0f;

// Goertzel: estimated amplitude of one target frequency in x[0..n-1]
float goertzel(const float* x, int n, float targetHz, float fs) {
  int   k     = (int)roundf(n * targetHz / fs);
  float w     = 2.0f * PI * k / n;
  float coeff = 2.0f * cosf(w);

  float s1 = 0, s2 = 0;
  for (int i = 0; i < n; i++) {
    float s0 = x[i] + coeff * s1 - s2;
    s2 = s1;
    s1 = s0;
  }
  float power = s1 * s1 + s2 * s2 - coeff * s1 * s2;
  if (power < 0) power = 0;
  return sqrtf(power) * 2.0f / n;   // roughly the sine amplitude at that frequency
}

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
  float   x[256];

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
    x[i] = s - avg;                            // sound only, centered on 0
    if (x[i] < mn) mn = x[i];
    if (x[i] > mx) mx = x[i];
  }

  static unsigned long last = 0;
  if (millis() - last >= 250) {
    last = millis();
    float g500 = goertzel(x, n, 500.0f, FS);
    float g800 = goertzel(x, n, 800.0f, FS);
    Serial.printf("p2p %.0f  g500 %.0f  g800 %.0f\n", mx - mn, g500, g800);
  }
}