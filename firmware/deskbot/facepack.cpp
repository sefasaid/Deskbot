#include "facepack.h"
#include <ArduinoJson.h>
#include <FFat.h>
#include "anim.h"

namespace facepack {
namespace {
const char* PATH = "/face.json";
constexpr size_t MAX_BYTES = 24 * 1024;
bool fsOk_ = false, active_ = false;
uint32_t color_ = 0;
String name_;

const char* const kKinds[] = {"normal", "heart", "chevron", "closedArc", "closedLine",
                              "caret", "star", "spiral", "cross"};

float num(JsonVariantConst v, float def, float lo, float hi) {
  if (!v.is<float>()) return def;
  float x = v.as<float>();
  return x < lo ? lo : x > hi ? hi : x;
}

EyeKind kind(JsonVariantConst v, EyeKind def) {
  const char* s = v | "";
  for (uint8_t i = 0; i < sizeof(kKinds) / sizeof(kKinds[0]); i++)
    if (!strcmp(s, kKinds[i])) return (EyeKind)i;
  return def;
}

void readEye(JsonVariantConst j, EyeShape& e) {
  if (!j.is<JsonObjectConst>()) return;
  e.w = num(j["w"], e.w, 0, 90);
  e.h = num(j["h"], e.h, 0, 90);
  e.r = (e.w < e.h ? e.w : e.h) / 2;
  e.kind = kind(j["kind"], e.kind);
  e.dy = num(j["dy"], e.dy, -40, 40);
  e.brow = num(j["brow"], e.brow, 0, 1.5f);
  e.lidAngle = num(j["browAngle"], e.lidAngle, -45, 45);
}

bool parseColor(const char* s, uint32_t& out) {
  if (!s || s[0] != '#' || strlen(s) != 7) return false;
  char* end;
  out = strtoul(s + 1, &end, 16);
  return *end == 0;
}

bool load(const char* json, size_t len, String* err) {
  JsonDocument doc;
  if (len > MAX_BYTES) { if (err) *err = "file too large"; return false; }
  DeserializationError e = deserializeJson(doc, json, len);
  if (e) { if (err) *err = String("JSON: ") + e.c_str(); return false; }
  if (strcmp(doc["format"] | "", "deskbot-face") != 0) { if (err) *err = "not a DeskBot face pack"; return false; }
  JsonObjectConst faces = doc["faces"];
  if (faces.isNull()) { if (err) *err = "no faces in the pack"; return false; }
  clearCustomPresets();
  int n = 0;
  for (JsonPairConst kv : faces) {
    Emotion em = emotionFromId(kv.key().c_str());
    if (em == Emotion::Neutral && strcmp(kv.key().c_str(), "neutral") != 0) continue;   // unknown id
    JsonObjectConst f = kv.value();
    FaceParams p = defaultPreset(em);
    JsonArrayConst eyes = f["eyes"];
    if (!eyes.isNull()) { readEye(eyes[0], p.eye[0]); readEye(eyes[1].isNull() ? eyes[0] : eyes[1], p.eye[1]); }
    JsonObjectConst m = f["mouth"];
    if (!m.isNull()) {
      p.mouthW = num(m["w"], p.mouthW, 0, 140);
      p.mouthCurve = num(m["curve"], p.mouthCurve, -1.5f, 1.5f);
      p.mouthOpen = num(m["open"], p.mouthOpen, 0, 1.2f);
      p.mouthRound = num(m["round"], p.mouthRound, 0, 1);
      p.mouthX = num(m["x"], p.mouthX, -50, 50);
      p.mouthTilt = num(m["tilt"], p.mouthTilt, -1, 1);
      p.mouthWave = num(m["wave"], p.mouthWave, 0, 1);
    }
    p.blush = num(f["blush"], p.blush, 0, 1);
    p.sweat = num(f["sweat"], p.sweat, 0, 1);
    p.tears = num(f["tears"], p.tears, 0, 1);
    setCustomPreset(em, p);
    n++;
  }
  uint32_t col = 0;
  color_ = parseColor(doc["color"] | "", col) ? col : 0;
  setFaceColor(color_);
  name_ = (const char*)(doc["name"] | "custom");
  name_ = name_.substring(0, 32);
  active_ = true;
  Serial.printf("[face] pack '%s': %d expressions\n", name_.c_str(), n);
  return true;
}
}  // namespace

bool begin() {
  fsOk_ = FFat.begin(true);   // formats the partition on first use
  if (!fsOk_) { Serial.println("[face] FAT partition not available (check the partition scheme)"); return false; }
  String s = read();
  if (s.length()) load(s.c_str(), s.length(), nullptr);
  return true;
}

bool apply(const char* json, size_t len, String* err) { return load(json, len, err); }

bool save(const char* json, size_t len, String* err) {
  if (!load(json, len, err)) return false;
  if (!fsOk_) { if (err) *err = "no file system: the pack is used until restart"; return true; }
  File f = FFat.open(PATH, FILE_WRITE);
  if (!f) { if (err) *err = "could not write the file"; return false; }
  f.write((const uint8_t*)json, len);
  f.close();
  return true;
}

void reload() {
  clearCustomPresets();
  setFaceColor(0);
  color_ = 0;
  active_ = false;
  name_ = "";
  String s = read();
  if (s.length()) load(s.c_str(), s.length(), nullptr);
}

void reset() {
  clearCustomPresets();
  setFaceColor(0);
  color_ = 0;
  active_ = false;
  name_ = "";
  if (fsOk_ && FFat.exists(PATH)) FFat.remove(PATH);
}

bool active() { return active_; }
uint32_t color() { return color_; }
String name() { return name_; }

String read() {
  if (!fsOk_ || !FFat.exists(PATH)) return "";
  File f = FFat.open(PATH, FILE_READ);
  if (!f) return "";
  String s = f.readString();
  f.close();
  return s;
}
}  // namespace facepack
