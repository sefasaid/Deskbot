// Wi-Fi credentials, setup portal (captive page), server discovery and the WebSocket link.
#pragma once
#include <Arduino.h>
#include <functional>

namespace net {

struct Settings {
  String ssid, pass;
  String host;        // empty = auto-discover with UDP broadcast
  uint16_t port = 0;  // 443 = encrypted (wss://, Let's Encrypt certificate checked)
  String token;       // shared secret, must match DESKBOT_TOKEN on the server
  String name;        // robot name = the word it listens for ("DeskBot", "Pamuk", ...)
};

Settings& settings();
void load();
void save();
void clearWifi();

// --- setup portal (access point + captive web page) ---
void startPortal();
void portalLoop();
bool portalRunning();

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

}  // namespace net
