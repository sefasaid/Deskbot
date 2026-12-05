// On-board extras of the ESP32-S3-LCD-1.47B: QMI8658 IMU, battery voltage, WS2812 status LED.
#pragma once
#include <stdint.h>

namespace board {

enum class Motion : uint8_t { None, Shaken, KnockedOver, BackUpright, PickedUp };

bool imuBegin();              // false if the IMU did not answer
Motion imuUpdate(uint32_t nowMs);   // call every loop; returns an event once
float tiltDeg();              // angle from the "upright" pose captured at boot

void batteryUpdate(uint32_t nowMs);
int  batteryPercent();        // -1 = no battery reading
float batteryVolts();

void led(uint8_t r, uint8_t g, uint8_t b);   // scaled by RGB_LED_BRIGHTNESS

}  // namespace board
