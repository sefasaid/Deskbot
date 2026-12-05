#include "board.h"
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "config.h"

namespace board {
namespace {

// ---- QMI8658 (register values follow Waveshare's demo driver) ----
constexpr uint8_t REG_WHO_AM_I = 0x00, REG_CTRL1 = 0x02, REG_CTRL2 = 0x03, REG_CTRL7 = 0x08, REG_AX_L = 0x35;
constexpr float ACC_SCALE = 4.0f / 32768.0f;   // ±4 g

bool imuOk_ = false;
float ref_[3] = {0, 0, 1};      // gravity direction when upright (captured at boot)
float g_[3] = {0, 0, 1};        // low-passed gravity
float tilt_ = 0;
float shakeEnergy_ = 0;
uint32_t lastRead_ = 0, tiltSince_ = 0, lastEvent_ = 0;
bool knocked_ = false;

bool wr(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}
bool rd(uint8_t reg, uint8_t* buf, size_t n) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)IMU_ADDR, (int)n) != (int)n) return false;
  for (size_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}
bool readAccel(float a[3]) {
  uint8_t b[6];
  if (!rd(REG_AX_L, b, 6)) return false;
  for (int i = 0; i < 3; i++) a[i] = (int16_t)(b[i * 2] | (b[i * 2 + 1] << 8)) * ACC_SCALE;
  return true;
}
void norm(float v[3]) {
  float m = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  if (m > 1e-3f) for (int i = 0; i < 3; i++) v[i] /= m;
}

// ---- battery ----
float volts_ = 0;
int pct_ = -1;
uint32_t lastBatt_ = 0;

}  // namespace

bool imuBegin() {
  Wire.begin(PIN_IMU_SDA, PIN_IMU_SCL, 400000);
  uint8_t id = 0;
  if (!rd(REG_WHO_AM_I, &id, 1) || id == 0x00 || id == 0xFF) {
    Serial.printf("[imu] QMI8658 not found (id 0x%02x)\n", id);
    return false;
  }
  if (id != 0x05) Serial.printf("[imu] unexpected WHO_AM_I 0x%02x, continuing\n", id);
  wr(REG_CTRL1, 0x40);          // address auto-increment, 2 MHz oscillator on
  wr(REG_CTRL2, 0x16);          // accel ±4 g, ~125 Hz
  wr(REG_CTRL7, 0x01);          // accelerometer on (gyro off: not needed, saves power)
  delay(30);
  float a[3], acc[3] = {0, 0, 0};
  int n = 0;
  for (int i = 0; i < 20; i++, delay(10))
    if (readAccel(a)) { for (int k = 0; k < 3; k++) acc[k] += a[k]; n++; }
  if (!n) return false;
  for (int k = 0; k < 3; k++) ref_[k] = g_[k] = acc[k] / n;
  norm(ref_);
  imuOk_ = true;
  return true;
}

Motion imuUpdate(uint32_t now) {
  if (!imuOk_ || now - lastRead_ < 20) return Motion::None;
  lastRead_ = now;
  float a[3];
  if (!readAccel(a)) return Motion::None;
  float mag = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
  for (int k = 0; k < 3; k++) g_[k] += (a[k] - g_[k]) * 0.08f;
  // shake: how far |a| strays from 1 g, accumulated with decay
  shakeEnergy_ = shakeEnergy_ * 0.9f + fabsf(mag - 1.0f);
  float g[3] = {g_[0], g_[1], g_[2]};
  norm(g);
  float dot = g[0] * ref_[0] + g[1] * ref_[1] + g[2] * ref_[2];
  tilt_ = acosf(fmaxf(-1, fminf(1, dot))) * 57.2958f;

  Motion ev = Motion::None;
  if (now - lastEvent_ > 1500) {
    if (shakeEnergy_ > 4.0f) { ev = Motion::Shaken; shakeEnergy_ = 0; }
    else if (!knocked_ && tilt_ > 60) {
      if (!tiltSince_) tiltSince_ = now;
      if (now - tiltSince_ > 800) { knocked_ = true; ev = Motion::KnockedOver; }
    } else if (knocked_ && tilt_ < 25) { knocked_ = false; ev = Motion::BackUpright; }
    else if (!knocked_ && mag < 0.6f) { ev = Motion::PickedUp; }   // brief free-fall / lift
    if (tilt_ <= 60) tiltSince_ = 0;
  }
  if (ev != Motion::None) lastEvent_ = now;
  return ev;
}

float tiltDeg() { return tilt_; }

void batteryUpdate(uint32_t now) {
#if PIN_BATT_ADC >= 0
  if (lastBatt_ && now - lastBatt_ < 2000) return;
  lastBatt_ = now;
  float v = analogReadMilliVolts(PIN_BATT_ADC) * BATT_DIVIDER / 1000.0f;
  volts_ = volts_ ? volts_ * 0.8f + v * 0.2f : v;
  if (volts_ < 2.5f) { pct_ = -1; return; }   // nothing on BAT (USB only)
  // simple LiPo curve: 3.3 V = 0 %, 4.15 V = 100 %
  float p = (volts_ - 3.3f) / (4.15f - 3.3f) * 100;
  pct_ = p < 0 ? 0 : p > 100 ? 100 : (int)p;
#else
  (void)now;
#endif
}
int batteryPercent() { return pct_; }
float batteryVolts() { return volts_; }

void led(uint8_t r, uint8_t g, uint8_t b) {
#if PIN_RGB_LED >= 0
  static uint32_t last = 0xFFFFFFFF;
  uint32_t c = ((uint32_t)r << 16) | (g << 8) | b;
  if (c == last) return;
  last = c;
  rgbLedWrite(PIN_RGB_LED, r * RGB_LED_BRIGHTNESS / 255, g * RGB_LED_BRIGHTNESS / 255, b * RGB_LED_BRIGHTNESS / 255);
#endif
}

}  // namespace board
