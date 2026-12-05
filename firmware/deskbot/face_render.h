// Draws the DeskBot UI into an off-screen sprite (same code on ESP32 and in the PC simulator).
#pragma once
#include <LovyanGFX.hpp>
#include "anim.h"

namespace ui {

constexpr int W = 320, H = 172;   // LCD in landscape

enum class Screen : uint8_t { Boot, WifiConnecting, WifiSetup, ServerSearch, Face, Error };

struct Status {
  bool wifi = false;          // top-left wifi icon
  int8_t rssiBars = 0;        // 0..3
  bool server = false;        // link dot
  int8_t battery = -1;        // 0..100, -1 = unknown (hidden)
  bool charging = false;
};

struct Overlay {
  const char* caption = nullptr;   // subtitle at the bottom (UTF-8), shown one line at a time
  float captionProgress = 0;       // 0..1 (playback progress) selects which line is visible
  bool recording = false;          // red REC pill while push-to-talk held
};

struct SetupInfo {
  const char* apName = "DeskBot-Kurulum";
  const char* url = "http://192.168.4.1";
};

struct RenderOptions {
  bool grid = true;   // fine LCD dot grid over the face
  bool glow = true;   // soft light around every shape
};
extern RenderOptions renderOptions;
extern bool english;   // on-screen texts in English instead of Turkish

void begin(LGFX_Sprite& s);   // loads fonts
void drawBoot(LGFX_Sprite& s, uint32_t t, float progress);
void drawWifiConnecting(LGFX_Sprite& s, uint32_t t, const char* ssid);
void drawWifiSetup(LGFX_Sprite& s, uint32_t t, const SetupInfo& info);
void drawServerSearch(LGFX_Sprite& s, uint32_t t);
void drawError(LGFX_Sprite& s, uint32_t t, const char* title, const char* detail);
void drawFace(LGFX_Sprite& s, const FaceFrame& f, const Overlay& ov);
void drawStatusBar(LGFX_Sprite& s, const Status& st);

}  // namespace ui
