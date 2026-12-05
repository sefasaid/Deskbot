// Wi-Fi credentials, settings web page (setup portal + http://deskbot.local), server discovery and
// the WebSocket link.
#pragma once
#include <Arduino.h>
#include <functional>

namespace net {

struct Settings {
  // connection
  String ssid, pass;
  String host;        // empty = auto-discover with UDP broadcast
  uint16_t port = 0;  // 443 = encrypted (wss://, Let's Encrypt certificate checked)
  String token;       // shared secret, must match DESKBOT_TOKEN on the server
  // robot
  String name;        // robot name = the word it listens for ("DeskBot", "Pamuk", ...)
  String lang;        // "tr" | "en": speech recognition, Claude's language, voice and on-screen texts
  String voice;       // edge-tts voice name, empty = the server's default for the language
  String apiKey;      // the owner's Claude API key; sent to the server in the hello, never shown again
  String adminPass;   // optional password for the settings page (user "deskbot")
  uint8_t volume = 70;       // 0..100
  uint8_t brightness = 200;  // 0..255
  bool handsFree = true;     // always listening for the robot's name
  bool imuReactions = true;  // shake -> dizzy, knocked over -> asks for help
  // face
  uint32_t faceColor = 0;    // 0xRRGGBB, 0 = the face pack's / built-in colour
  bool lcdGrid = true, glow = true, idleTricks = true, motion = true;
};

Settings& settings();
void load();
void save();
void clearWifi();   // also forgets the settings-page password

// Called by the web page: apply new settings (brightness, volume, face options), show an emotion.
struct Hooks {
  std::function<void()> applied;
  std::function<void(const char* emotionId, uint32_t holdMs)> showEmotion;
};
void setHooks(const Hooks& h);

// --- setup portal (access point + captive web page) ---
void startPortal();
void portalLoop();
bool portalRunning();

// --- settings page on the home network: http://deskbot.local or http://<robot IP> ---
void startWebUi();
void webLoop();

// --- server discovery ---
// call repeatedly; returns true once a server answered (fills host/port in settings())
bool discover();

// --- WebSocket ---
using TextHandler = std::function<void(const char* json, size_t len)>;
using BinHandler = std::function<void(const uint8_t* data, size_t len)>;
void wsBegin(const String& host, uint16_t port, TextHandler onText, BinHandler onBin);
void wsLoop();
bool wsConnected();
void wsSendText(const String& s);
void wsSendBin(const uint8_t* d, size_t n);
void wsStop();
void sendHello();   // (re)sends name, language, voice and API key, e.g. after they changed

// on-screen texts in the robot's language
inline const char* L(const char* tr, const char* en) { return settings().lang == "en" ? en : tr; }

}  // namespace net
