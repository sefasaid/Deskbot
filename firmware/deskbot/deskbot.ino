// DeskBot — ESP32-S3 (Waveshare ESP32-S3-LCD-1.47B) desk robot firmware
//   Board : Waveshare ESP32-S3-LCD-1.47B (Arduino core esp32 >= 3.x, "ESP32S3 Dev Module",
//           PSRAM: OPI, Flash: 16MB, Partition: 16M Flash (3MB APP/9.9MB FATFS), USB CDC On Boot: Enabled)
//   Talks to server.py over WebSocket: mic audio up (push-to-talk, or always-on when HANDS_FREE),
//   Claude's reply (text + emotion + voice) down.
//
// States: BOOT -> (SETUP portal) -> WIFI -> FIND_SERVER -> IDLE <-> LISTENING -> THINKING -> SPEAKING -> IDLE
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <WiFi.h>
#include "anim.h"
#include "audio.h"
#include "board.h"
#include "config.h"
#include "display.h"
#include "face_render.h"
#include "facepack.h"
#include "net.h"

static LGFX lcd;
static LGFX_Sprite canvas(&lcd);
static FaceAnimator face(esp_random());

enum class St { Boot, Setup, Wifi, FindServer, Idle, Listening, Thinking, Speaking, Error };
static St st = St::Boot;
static uint32_t stSince = 0, lastActivity = 0, lastFrame = 0, recStart = 0, lastBufReport = 0;
static String caption, errTitle, errDetail;
static ui::Status status;

// Reply audio arrives sentence by sentence; remember where each sentence starts in the audio stream
// so the subtitle shows the sentence that is actually being played (not the one being downloaded).
struct Seg { uint32_t start, bytes; String text; };
static Seg segs[12];
static int segCount = 0;
static uint32_t lastAudioRx = 0;
static bool audioOk = false, lowBattWarned = false;
// hands-free: mic streamed while idle; server says "heard" / "ignored" / "thinking"
static bool hfOn = false, hfHeard = false, hfFollowup = false, hfAddressed = false;

using net::L;

static void applySettings() {   // after boot and whenever the settings page saves
  const net::Settings& s = net::settings();
  lcd.setBrightness(s.brightness);
  audio::setVolume(s.volume / 100.0f);
  ui::renderOptions.grid = s.lcdGrid;
  ui::renderOptions.glow = s.glow;
  ui::english = s.lang == "en";
  animOptions.idleTricks = s.idleTricks;
  animOptions.motion = s.motion;
  setFaceColor(s.faceColor ? s.faceColor : facepack::color());
}

static void go(St s) {
  st = s;
  stSince = millis();
}

// ------------------------------------------------------------ hands-free mic stream
static void hfStop() {
  if (!hfOn) return;
  hfOn = hfHeard = hfAddressed = false;
  audio::stopRecording();
  if (net::wsConnected()) net::wsSendText("{\"type\":\"listen\",\"on\":false}");
}

static void hfPump() {   // call while Idle
  if (!net::settings().handsFree) { hfStop(); return; }
  if (!audioOk || !net::wsConnected()) { hfOn = hfHeard = false; return; }
  if (!hfOn) {
    hfOn = true;
    audio::startRecording();
    net::wsSendText(hfFollowup ? "{\"type\":\"listen\",\"on\":true,\"followup\":true}"
                               : "{\"type\":\"listen\",\"on\":true}");
    hfFollowup = false;
  }
  static uint8_t buf[1280];
  size_t n;
  while ((n = audio::readMic(buf, sizeof(buf))) > 0) net::wsSendBin(buf, n);
}

// ------------------------------------------------------------ buttons
static bool buttonDown() {
  bool d = digitalRead(PIN_BTN_BOOT) == LOW;
#if PIN_BTN_EXT >= 0
  d = d || digitalRead(PIN_BTN_EXT) == LOW;
#endif
  return d;
}

// ------------------------------------------------------------ server messages
static void onServerText(const char* json, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, json, len)) return;
  const char* type = doc["type"] | "";
  lastActivity = millis();

  if (!strcmp(type, "heard")) {            // hands-free: someone started talking
    if (st == St::Idle) { hfHeard = true; hfAddressed = false; face.setEmotion(Emotion::Listening); }
  } else if (!strcmp(type, "addressed")) {  // early check: our name was said, keep talking
    if (st == St::Idle) { hfHeard = hfAddressed = true; face.setEmotion(Emotion::Listening); }
  } else if (!strcmp(type, "ignored")) {    // ... but not to us
    hfHeard = hfAddressed = false;
    if (st == St::Idle && face.emotion() == Emotion::Listening) face.setEmotion(Emotion::Neutral);
  } else if (!strcmp(type, "thinking")) {   // ... and it was for us
    hfStop();
    caption = "";
    face.setEmotion(Emotion::Thinking);
    go(St::Thinking);
  } else if (!strcmp(type, "transcript")) {
    caption = (const char*)(doc["text"] | "");
  } else if (!strcmp(type, "emotion")) {
    face.setEmotion(emotionFromId(doc["emotion"] | "neutral"), doc["hold_ms"] | 0);
  } else if (!strcmp(type, "audio_start")) {
    hfStop();                                 // never listen to our own voice
    audio::playBegin(doc["bytes"] | 0);
    segCount = 0;
    lastAudioRx = millis();
    go(St::Speaking);
  } else if (!strcmp(type, "seg")) {
    if (segCount == (int)(sizeof(segs) / sizeof(segs[0]))) {   // keep the newest; drop the oldest
      for (int i = 1; i < segCount; i++) segs[i - 1] = segs[i];
      segCount--;
    }
    segs[segCount++] = Seg{audio::writtenBytes(), (uint32_t)(doc["bytes"] | 0), String((const char*)(doc["text"] | ""))};
  } else if (!strcmp(type, "audio_end")) {
    audio::playEnd();
  } else if (!strcmp(type, "error")) {
    caption = (const char*)(doc["text"] | L("Bir sorun oldu.", "Something went wrong."));
    face.setEmotion(Emotion::Confused, 4000);
    if (st == St::Thinking) go(St::Idle);
  }
}

static void onServerBin(const uint8_t* d, size_t n) {
  lastAudioRx = millis();
  size_t ok = audio::playWrite(d, n);
  if (ok < n) Serial.printf("[audio] overflow, dropped %u bytes\n", (unsigned)(n - ok));
}

static void sendBufferReport() {   // flow control: tell the server how much room we have
  JsonDocument doc;
  doc["type"] = "buf";
  doc["free"] = (uint32_t)audio::playFree();
  String s;
  serializeJson(doc, s);
  net::wsSendText(s);
}

// ------------------------------------------------------------ wifi
static void startWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(OTA_HOSTNAME);
  WiFi.begin(net::settings().ssid.c_str(), net::settings().pass.c_str());
  go(St::Wifi);
}

static int rssiBars() {
  int r = WiFi.RSSI();
  return r > -60 ? 3 : r > -72 ? 2 : r > -85 ? 1 : 0;
}

static void startOta() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.onStart([] { audio::playStop(); caption = L("Güncelleniyor…", "Updating…"); });
  ArduinoOTA.begin();
}

// ------------------------------------------------------------ setup
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
#if PIN_BTN_EXT >= 0
  pinMode(PIN_BTN_EXT, INPUT_PULLUP);
#endif
  lcd.init();
  lcd.setRotation(LCD_ROTATION);
  lcd.setBrightness(LCD_BRIGHTNESS);
  lcd.fillScreen(TFT_BLACK);
  canvas.setColorDepth(16);
  if (!canvas.createSprite(ui::W, ui::H)) {
    lcd.drawString("sprite alloc failed", 10, 10);
    for (;;) delay(1000);
  }
  ui::begin(canvas);
  for (int i = 0; i <= 10; i++) {
    ui::drawBoot(canvas, millis(), i / 10.0f);
    canvas.pushSprite(0, 0);
    delay(40);
  }

  if (!board::imuBegin()) Serial.println("[imu] disabled");
  audioOk = audio::begin();
  if (!audioOk) Serial.println("[audio] I2S init failed");
  net::load();
  facepack::begin();
  applySettings();
  net::setHooks({applySettings, [](const char* id, uint32_t hold) {
                   face.setEmotion(emotionFromId(id), hold);
                   lastActivity = millis();
                 }});

  // hold the button during boot for 3 s -> forget Wi-Fi
  uint32_t t0 = millis();
  while (buttonDown() && millis() - t0 < 3000) delay(10);
  if (buttonDown()) {
    net::clearWifi();
    audio::beep(660, 120);
  }

  if (net::settings().ssid.length()) startWifi();
  else { net::startPortal(); go(St::Setup); }
  lastActivity = millis();
  Serial.printf("DeskBot %s, free heap %u, free PSRAM %u\n", FW_VERSION, (unsigned)ESP.getFreeHeap(),
                (unsigned)ESP.getFreePsram());
}

// ------------------------------------------------------------ loop
void loop() {
  const uint32_t now = millis();
  static bool wasDown = false;
  const bool down = buttonDown();
  const bool pressed = down && !wasDown, released = !down && wasDown;
  wasDown = down;

  switch (st) {
    case St::Setup:
      net::portalLoop();
      break;

    case St::Wifi:
      if (WiFi.status() == WL_CONNECTED) {
        startOta();
        net::startWebUi();   // settings page: http://deskbot.local
        go(St::FindServer);
      } else if (now - stSince > 20000) {   // wrong password / out of range -> portal
        WiFi.disconnect();
        net::startPortal();
        go(St::Setup);
      }
      break;

    case St::FindServer: {
      bool fixed = net::settings().host.length() > 0;
      if (fixed || net::discover()) {
        net::wsBegin(net::settings().host, net::settings().port, onServerText, onServerBin);
        go(St::Idle);
        face.setEmotion(Emotion::Happy, 1500);
      }
      break;
    }

    case St::Idle:
      if (pressed && net::wsConnected()) {
        hfStop();
        audio::playStop();
        audio::beep(880, 60);
        audio::startRecording();
        net::wsSendText("{\"type\":\"start\",\"rate\":16000}");
        caption = "";
        recStart = now;
        face.setEmotion(Emotion::Listening);
        go(St::Listening);
      } else if (pressed) {
        face.setEmotion(Emotion::Confused, 1500);
      } else if (now - lastActivity > SLEEPY_AFTER_MS && face.emotion() == Emotion::Neutral) {
        face.setEmotion(Emotion::Sleepy);
      }
      if (now - lastActivity > 8000 && caption.length() && !audio::isPlaying()) caption = "";
      if (st == St::Idle) hfPump();
      break;

    case St::Listening: {
      static uint8_t buf[1280];
      size_t n;
      while ((n = audio::readMic(buf, sizeof(buf))) > 0) net::wsSendBin(buf, n);
      if (released || now - recStart > MAX_RECORD_MS || !net::wsConnected()) {
        audio::stopRecording();
        while ((n = audio::readMic(buf, sizeof(buf))) > 0) net::wsSendBin(buf, n);
        if (now - recStart < 300) {             // accidental tap
          net::wsSendText("{\"type\":\"cancel\"}");
          face.setEmotion(Emotion::Neutral);
          go(St::Idle);
        } else {
          net::wsSendText("{\"type\":\"end\"}");
          audio::beep(660, 50);
          face.setEmotion(Emotion::Thinking);
          go(St::Thinking);
        }
        lastActivity = now;
      }
      break;
    }

    case St::Thinking:
      if (now - stSince > 45000) {
        caption = L("Cevap gelmedi, tekrar dener misin?", "No answer came, can you try again?");
        face.setEmotion(Emotion::Confused, 3000);
        go(St::Idle);
      }
      break;

    case St::Speaking:
      if (now - lastBufReport > 100) { lastBufReport = now; sendBufferReport(); }
      if (pressed) {                            // interrupt: start a new question
        audio::playStop();
        net::wsSendText("{\"type\":\"interrupt\"}");
        go(St::Idle);
        wasDown = false;                        // treat as a fresh press next loop
      } else if (!audio::isPlaying()) {
        lastActivity = now;
        hfFollowup = true;                      // reply finished: next sentence needs no name
        go(St::Idle);
      } else if (now - lastAudioRx > 15000) {   // server went away mid-reply
        audio::playStop();
        go(St::Idle);
      }
      break;

    case St::Boot:
    case St::Error:
      break;
  }

  net::wsLoop();
  net::webLoop();
  if (WiFi.status() == WL_CONNECTED) ArduinoOTA.handle();

  // ---------------- body: motion reactions, battery, status LED ----------------
  board::Motion mv = board::imuUpdate(now);
  if (net::settings().imuReactions && mv != board::Motion::None && st == St::Idle) {
    lastActivity = now;
    switch (mv) {
      case board::Motion::Shaken:      face.setEmotion(Emotion::Dizzy, 2500); caption = L("Başım döndü!", "I'm so dizzy!"); break;
      case board::Motion::KnockedOver: face.setEmotion(Emotion::Dead); caption = L("Düştüm… beni kaldırır mısın?", "I fell over… can you pick me up?"); break;
      case board::Motion::BackUpright: face.setEmotion(Emotion::Happy, 2000); caption = L("Teşekkürler!", "Thank you!"); break;
      case board::Motion::PickedUp:    face.setEmotion(Emotion::Excited, 1500); break;
      default: break;
    }
  }
  board::batteryUpdate(now);
  int batt = board::batteryPercent();
  if (batt >= 0 && batt < 10 && !lowBattWarned && st == St::Idle) {
    lowBattWarned = true;
    face.setEmotion(Emotion::Sleepy, 4000);
    caption = L("Pilim azaldı, beni şarj eder misin?", "My battery is low, can you charge me?");
    lastActivity = now;
  } else if (batt > 20) {
    lowBattWarned = false;
  }
  switch (st) {
    case St::Listening: board::led(255, 0, 0); break;
    case St::Idle:      if (hfAddressed) board::led(0, 255, 0); else if (hfHeard) board::led(255, 0, 0); else board::led(0, 0, 0); break;
    case St::Thinking:  board::led(0, 90, 255); break;
    case St::Speaking:  board::led(0, 255, 90); break;
    case St::Setup:     board::led(160, 0, 255); break;
    case St::Wifi:
    case St::FindServer: board::led((now / 400) % 2 ? 255 : 0, (now / 400) % 2 ? 160 : 0, 0); break;
    default:            board::led(0, 0, 0); break;
  }

  // ---------------- render ----------------
  if (now - lastFrame < FRAME_MS) return;
  lastFrame = now;
  status.wifi = WiFi.status() == WL_CONNECTED;
  status.rssiBars = status.wifi ? rssiBars() : 0;
  status.server = net::wsConnected();
  status.battery = batt;

  switch (st) {
    case St::Setup: ui::drawWifiSetup(canvas, now, ui::SetupInfo{}); break;
    case St::Wifi: ui::drawWifiConnecting(canvas, now, net::settings().ssid.c_str()); break;
    case St::FindServer: ui::drawServerSearch(canvas, now); break;
    case St::Error: ui::drawError(canvas, now, errTitle.c_str(), errDetail.c_str()); break;
    default: {
      if (st == St::Idle && !net::wsConnected() && now - stSince > 5000) {
        ui::drawError(canvas, now, L("Sunucuya ulaşılamadı", "Can't reach the server"),
                      L("server.py açık mı? Ayarlar: deskbot.local", "Is server.py running? Settings: deskbot.local"));
        break;
      }
      face.setMicLevel(audio::micLevel());
      face.setTalkLevel(audio::talkLevel());
      face.update(now);
      ui::Overlay ov;
      ov.recording = st == St::Listening || hfHeard;
      ov.caption = caption.length() ? caption.c_str() : nullptr;
      ov.captionProgress = 0;
      if (st == St::Speaking && segCount) {   // subtitle = sentence being played right now
        uint32_t played = audio::playedBytes();
        int cur = 0;
        for (int i = 0; i < segCount; i++)
          if (segs[i].start <= played) cur = i;
        if (segs[cur].start <= played) {
          caption = segs[cur].text;
          ov.caption = caption.c_str();
          uint32_t b = segs[cur].bytes ? segs[cur].bytes : 1;
          ov.captionProgress = (float)(played - segs[cur].start) / b;
        }
      }
      ui::drawFace(canvas, face.frame(), ov);
      ui::drawStatusBar(canvas, status);
    }
  }
  canvas.pushSprite(0, 0);
}
