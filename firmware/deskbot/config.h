// DeskBot firmware configuration — Waveshare ESP32-S3-LCD-1.47B
//   ESP32-S3R8: 2 cores @ 240 MHz, 512 KB SRAM + 8 MB octal PSRAM, 16 MB flash.
//   Pins below come from Waveshare's schematic / demo code for this board.
#pragma once

#define FW_VERSION "1.1.0-s3"

// ---- LCD (on-board ST7789, 172x320) — fixed by the board ----
#define PIN_LCD_MOSI 45
#define PIN_LCD_SCLK 40
#define PIN_LCD_CS   42
#define PIN_LCD_DC   41
#define PIN_LCD_RST  39
#define PIN_LCD_BL   46
#define LCD_OFFSET_X 34
#define LCD_ROTATION 1        // 1 or 3: landscape; flip if the face is upside down in the case
#define LCD_BRIGHTNESS 200    // 0..255

// ---- How to talk ----
//   HANDS_FREE 1 : mic is always streamed to the server; it answers when you say the robot's name
//                  ("DeskBot, ..."), and for a few seconds after each reply without the name.
//   HANDS_FREE 0 : push-to-talk only (hold the button while speaking).
//   The button (if fitted) works in both modes.
#define HANDS_FREE 1

// ---- Buttons ----
#define PIN_BTN_BOOT 0        // on-board BOOT button (also push-to-talk while the case is open)
#define PIN_BTN_EXT  8        // external push-to-talk button to GND (header pin "IO8"); -1 = none (unconnected is fine)

// ---- I2S audio (one shared bus: INMP441 mic + MAX98357A amp) — header pins IO4..IO7 ----
//   BCLK  -> INMP441 SCK  + MAX98357A BCLK
//   WS    -> INMP441 WS   + MAX98357A LRC
//   DOUT  -> MAX98357A DIN
//   DIN   <- INMP441 SD      (INMP441 L/R -> GND = left channel)
#define PIN_I2S_BCLK 4
#define PIN_I2S_WS   5
#define PIN_I2S_DOUT 6
#define PIN_I2S_DIN  7

#define AUDIO_RATE     16000  // Hz, mono 16-bit on the wire
#define MIC_GAIN_SHIFT 14     // INMP441 32-bit slot -> 16-bit (lower = louder)
#define SPEAKER_VOLUME 0.7f   // 0..1
#define MAX_RECORD_MS  20000  // auto-stop push-to-talk

// ---- On-board QMI8658 IMU (accelerometer + gyro) ----
#define PIN_IMU_SDA  48
#define PIN_IMU_SCL  47
#define IMU_ADDR     0x6B
#define IMU_REACTIONS 1       // shake -> dizzy face, knocked over -> asks for help

// ---- On-board battery measurement (BAT pin through 200k/100k divider to GPIO1) ----
#define PIN_BATT_ADC 1
#define BATT_DIVIDER 3.0f

// ---- On-board WS2812 RGB LED (status colour: listening / thinking / talking) ----
#define PIN_RGB_LED  38
#define RGB_LED_BRIGHTNESS 24 // 0..255, keep low (it is inside the case)

// ---- Network ----
#define SETUP_AP_NAME   "DeskBot-Kurulum"
#define DEFAULT_ROBOT_NAME "DeskBot"   // changeable on the setup page; the server listens for it
#define DISCOVERY_PORT  47800   // UDP broadcast to find server.py on the LAN
#define DEFAULT_WS_PORT 8765
#define OTA_HOSTNAME    "deskbot"

// ---- Behaviour ----
#define SLEEPY_AFTER_MS (3UL * 60UL * 1000UL)   // idle -> sleepy face
#define FRAME_MS        25                     // ~40 fps (S3 has the headroom)
