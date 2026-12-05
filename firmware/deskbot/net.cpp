#include "net.h"
#include "root_ca.h"
#include "config.h"
#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsClient.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "config.h"

namespace net {
namespace {

Settings s_;
WebServer* web_ = nullptr;
DNSServer* dns_ = nullptr;
WiFiUDP udp_;
bool udpOpen_ = false;
uint32_t lastProbe_ = 0;
WebSocketsClient ws_;
bool wsUp_ = false, wsStarted_ = false;
TextHandler onText_;
BinHandler onBin_;

String htmlEscape(const String& in) {
  String o;
  for (char c : in) {
    if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '&') o += "&amp;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

const char PAGE_HEAD[] PROGMEM = R"HTML(<!doctype html><html lang="tr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>DeskBot Kurulum</title>
<style>body{font-family:system-ui,sans-serif;background:#0b0f14;color:#e8f4ff;margin:0;padding:24px}
.c{max-width:420px;margin:auto}h1{color:#40d0ff;font-size:26px}label{display:block;margin:14px 0 6px;color:#8fa3b8}
select,input{width:100%;box-sizing:border-box;padding:12px;border-radius:10px;border:1px solid #2a3440;background:#141b24;color:#fff;font-size:16px}
button{margin-top:20px;width:100%;padding:14px;border:0;border-radius:12px;background:#40d0ff;color:#002;font-size:17px;font-weight:700}
small{color:#8fa3b8}</style></head><body><div class="c"><h1>🤖 DeskBot Kurulum</h1>)HTML";

void handleRoot() {
  int n = WiFi.scanNetworks();
  String h = FPSTR(PAGE_HEAD);
  h += F("<form method='POST' action='/save'><label>Robotun adı <small>(seslenince bu adı dinler)</small></label>");
  h += "<input name='name' maxlength='20' placeholder='" DEFAULT_ROBOT_NAME "' value='" + htmlEscape(s_.name) + "'>";
  h += F("<small>Günlük konuşmada az geçen, en az iki heceli bir ad seç.</small><label>Wi-Fi ağı</label><select name='ssid'>");
  for (int i = 0; i < n; i++) {
    String ss = htmlEscape(WiFi.SSID(i));
    if (!ss.length()) continue;
    h += "<option" + String(ss == s_.ssid ? " selected" : "") + ">" + ss + "</option>";
  }
  h += F("</select><label>veya ağ adını yaz</label><input name='ssid2' placeholder='(isteğe bağlı)'>"
         "<label>Şifre</label><input name='pass' type='password'>"
         "<label>Sunucu adresi <small>(boş = otomatik bul)</small></label>");
  h += "<input name='host' placeholder='ör. 192.168.1.20 ya da 1-2-3-4.sslip.io' value='" + htmlEscape(s_.host) + "'>";
  h += F("<label>Port</label><input name='port' inputmode='numeric' value='");
  h += String(s_.port ? s_.port : DEFAULT_WS_PORT);
  h += F("'><small>443 = şifreli bağlantı (bulut sunucusu)</small><label>Erişim anahtarı <small>(sunucudaki DESKBOT_TOKEN)</small></label>"
         "<input name='token' type='password' autocomplete='off' placeholder='");
  h += s_.token.length() ? F("(kayıtlı, değiştirmek için yaz)") : F("(boş = anahtarsız)");
  h += F("'><button>Kaydet ve bağlan</button></form></div></body></html>");
  web_->send(200, "text/html; charset=utf-8", h);
}

void handleSave() {
  String ssid = web_->arg("ssid2");
  ssid.trim();
  if (!ssid.length()) ssid = web_->arg("ssid");
  s_.ssid = ssid;
  s_.pass = web_->arg("pass");
  s_.host = web_->arg("host");
  s_.host.trim();
  s_.port = web_->arg("port").toInt();
  if (!s_.port) s_.port = DEFAULT_WS_PORT;
  String nm = web_->arg("name");
  nm.trim();
  nm.replace("\"", ""); nm.replace("\\", ""); nm.replace("'", ""); nm.replace("<", ""); nm.replace(">", "");
  s_.name = nm.length() ? nm.substring(0, 20) : String(DEFAULT_ROBOT_NAME);
  String tok = web_->arg("token");
  tok.trim();
  if (tok.length()) s_.token = tok;          // empty field keeps the saved token
  save();
  String h = FPSTR(PAGE_HEAD);
  h += F("<p>Kaydedildi. DeskBot yeniden başlıyor ve <b>");
  h += htmlEscape(s_.ssid);
  h += F("</b> ağına bağlanacak. Bu sayfayı kapatabilirsin.</p></div></body></html>");
  web_->send(200, "text/html; charset=utf-8", h);
  delay(1200);
  ESP.restart();
}

void wsEvent(WStype_t type, uint8_t* payload, size_t len) {
  switch (type) {
    case WStype_CONNECTED: {
      wsUp_ = true;
      String hello = "{\"type\":\"hello\",\"device\":\"deskbot\",\"fw\":\"" FW_VERSION "\",\"name\":\"" + s_.name + "\"}";
      ws_.sendTXT(hello.c_str(), hello.length());   // tells the server which name to listen for
      break;
    }
    case WStype_DISCONNECTED: wsUp_ = false; break;
    case WStype_TEXT: if (onText_) onText_((const char*)payload, len); break;
    case WStype_BIN: if (onBin_) onBin_(payload, len); break;
    default: break;
  }
}

}  // namespace

Settings& settings() { return s_; }

void load() {
  Preferences p;
  p.begin("deskbot", true);
  s_.ssid = p.getString("ssid", "");
  s_.pass = p.getString("pass", "");
  s_.host = p.getString("host", "");
  s_.port = p.getUShort("port", DEFAULT_WS_PORT);
  s_.token = p.getString("token", "");
  s_.name = p.getString("name", DEFAULT_ROBOT_NAME);
  p.end();
}

void save() {
  Preferences p;
  p.begin("deskbot", false);
  p.putString("ssid", s_.ssid);
  p.putString("pass", s_.pass);
  p.putString("host", s_.host);
  p.putUShort("port", s_.port);
  p.putString("token", s_.token);
  p.putString("name", s_.name);
  p.end();
}

void clearWifi() {
  s_.ssid = "";
  s_.pass = "";
  save();
}

void startPortal() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(SETUP_AP_NAME);
  dns_ = new DNSServer();
  dns_->start(53, "*", WiFi.softAPIP());
  web_ = new WebServer(80);
  web_->on("/", handleRoot);
  web_->on("/save", HTTP_POST, handleSave);
  web_->onNotFound([] {   // captive portal: send every unknown URL to the form
    web_->sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
    web_->send(302, "text/plain", "");
  });
  web_->begin();
}

void portalLoop() {
  if (!web_) return;
  dns_->processNextRequest();
  web_->handleClient();
}

bool portalRunning() { return web_ != nullptr; }

bool discover() {
  if (!udpOpen_) { udp_.begin(DISCOVERY_PORT + 1); udpOpen_ = true; }
  if (millis() - lastProbe_ > 1500) {
    lastProbe_ = millis();
    udp_.beginPacket(IPAddress(255, 255, 255, 255), DISCOVERY_PORT);
    udp_.print("DESKBOT_DISCOVER");
    udp_.endPacket();
  }
  int n = udp_.parsePacket();
  if (n > 0) {
    char buf[64] = {0};
    udp_.read(buf, sizeof(buf) - 1);
    if (strncmp(buf, "DESKBOT_SERVER ", 15) == 0) {
      s_.host = udp_.remoteIP().toString();
      s_.port = atoi(buf + 15);
      if (!s_.port) s_.port = DEFAULT_WS_PORT;
      return true;
    }
  }
  return false;
}

void wsBegin(const String& host, uint16_t port, TextHandler onText, BinHandler onBin) {
  onText_ = onText;
  onBin_ = onBin;
  static String hostKeep, authHeader;   // the library keeps pointers: keep the strings alive
  hostKeep = host;
  if (port == 443) ws_.beginSslWithCA(hostKeep.c_str(), port, "/", LE_ROOT_CA);
  else ws_.begin(hostKeep.c_str(), port, "/");
  if (s_.token.length()) {
    authHeader = "Authorization: Bearer " + s_.token;
    ws_.setExtraHeaders(authHeader.c_str());
  }
  ws_.onEvent(wsEvent);
  ws_.setReconnectInterval(2000);
  ws_.enableHeartbeat(15000, 5000, 2);
  wsStarted_ = true;
}

void wsLoop() { if (wsStarted_) ws_.loop(); }
bool wsConnected() { return wsUp_; }
void wsSendText(const String& s) { if (wsUp_) ws_.sendTXT(s.c_str(), s.length()); }
void wsSendBin(const uint8_t* d, size_t n) { if (wsUp_) ws_.sendBIN(d, n); }
void wsStop() { if (wsStarted_) ws_.disconnect(); wsStarted_ = false; wsUp_ = false; }

}  // namespace net
