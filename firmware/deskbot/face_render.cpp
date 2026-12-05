#include "face_render.h"
#include <math.h>
#include <string.h>
#include "fonts_tr.h"

namespace ui {
namespace {

constexpr uint32_t BG = 0x000000;
constexpr uint32_t DIM = 0x2A3440;
constexpr uint32_t TXT = 0xE8F4FF;
constexpr uint32_t SUB = 0x8FA3B8;
constexpr uint32_t ACCENT = 0x40D0FF;
constexpr uint32_t PINK = 0xFF5C9A;
constexpr uint32_t REDC = 0xFF4D4D;
constexpr uint32_t WHITE = 0xFFFFFF, YELLOW = 0xFFD84D, GREEN = 0x3DDC84, PANEL = 0x0B141E;
// NOTE: LovyanGFX reads a plain int literal as RGB565 - always pass these uint32_t constants.

constexpr int EYE_Y = 66, EYE_DX = 62, MOUTH_Y = 120;

const uint8_t* const kFonts[] = {font_tr_14, font_tr_18, font_tr_26, font_tr_40};
int curFont = -1;
enum F { F14, F18, F26, F40 };

void font(LGFX_Sprite& s, int f) {
  if (f == curFont) return;
  s.loadFont(kFonts[f]);
  curFont = f;
}

uint32_t scale(uint32_t c, float k) {
  if (k < 0) k = 0;
  if (k > 1) k = 1;
  uint32_t r = ((c >> 16) & 0xFF) * k, g = ((c >> 8) & 0xFF) * k, b = (c & 0xFF) * k;
  return (r << 16) | (g << 8) | b;
}

// filled quad (two triangles)
void quad(LGFX_Sprite& s, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c) {
  s.fillTriangle(x0, y0, x1, y1, x2, y2, c);
  s.fillTriangle(x0, y0, x2, y2, x3, y3, c);
}

void heart(LGFX_Sprite& s, float cx, float cy, float size, uint32_t c) {
  float r = size * 0.29f;
  s.fillSmoothCircle(cx - r * 0.95f, cy - size * 0.12f, r, c);
  s.fillSmoothCircle(cx + r * 0.95f, cy - size * 0.12f, r, c);
  s.fillTriangle(cx - size * 0.54f, cy - size * 0.02f, cx + size * 0.54f, cy - size * 0.02f, cx, cy + size * 0.48f, c);
}

void drawEye(LGFX_Sprite& s, const EyeShape& e, float cx, float cy, bool leftEye, uint32_t col, uint32_t t) {
  cy += e.dy;
  const float w = e.w, h = e.h;
  switch (e.kind) {
    case EyeKind::Heart: {
      float pulse = 1 + 0.07f * sinf(t * 0.012f);
      heart(s, cx, cy, w * pulse, col);
      return;
    }
    case EyeKind::Chevron: {  // >  <  (laughing)
      float dir = leftEye ? 1 : -1, hw = w * 0.36f, hh = h * 0.42f, th = 6;
      s.drawWideLine(cx - dir * hw, cy - hh, cx + dir * hw, cy, th, col);
      s.drawWideLine(cx + dir * hw, cy, cx - dir * hw, cy + hh, th, col);
      return;
    }
    case EyeKind::ClosedArc: {  // ^ (wink / happy closed)
      float hw = w * 0.42f, hh = h * 0.30f;
      const int N = 10;
      float px = 0, py = 0;
      for (int i = 0; i <= N; i++) {
        float u = -1 + 2.0f * i / N;
        float x = cx + u * hw, y = cy + hh * (u * u) - hh * 0.5f;
        if (i) s.drawWideLine(px, py, x, y, 5.5f, col);
        px = x; py = y;
      }
      return;
    }
    case EyeKind::ClosedLine:
      s.drawWideLine(cx - w * 0.4f, cy, cx + w * 0.4f, cy, 5, col);
      return;
    case EyeKind::Normal: break;
  }

  float r = e.r;
  if (r > h / 2) r = h / 2;
  if (r > w / 2) r = w / 2;
  const float x0 = cx - w / 2, y0 = cy - h / 2;
  s.fillSmoothRoundRect(x0, y0, w, h, r, col);


  // eyelid: everything above a (possibly tilted) line is erased
  float lidLow = y0;   // lowest point of the eyelid line
  if (e.lid > 0.01f || fabsf(e.lidAngle) > 0.5f) {
    float base = y0 + e.lid * h;
    // + angle: inner corner (towards face centre) lower; - angle: inner corner higher
    float slope = tanf(e.lidAngle * 3.14159f / 180.0f) * w * 0.5f;
    float yInner = base + slope, yOuter = base;
    float yl = leftEye ? yOuter : yInner;
    float yr = leftEye ? yInner : yOuter;
    lidLow = yl > yr ? yl : yr;
    const float m = 6;
    quad(s, x0 - m, y0 - 40, x0 + w + m, y0 - 40, x0 + w + m, yr, x0 - m, yl, BG);
  }
  // squint (happy): cut the bottom with an ellipse -> upward-curved lower edge
  if (e.squint > 0.01f) {
    float ry = h * 0.55f;
    float top = y0 + h * (1 - e.squint);   // where the cut reaches at the centre
    s.fillEllipse(cx, top + ry, w * 0.78f, ry, BG);
  }
  // small highlight gives the eye depth; only where the eye is still visible
  const float hr = w * 0.11f;
  float hy = y0 + h * 0.26f;
  if (hy < lidLow + hr + 3) hy = lidLow + hr + 3;
  if (h > 24 && hy + hr < y0 + h * (1 - e.squint * 1.2f) - 3)
    s.fillSmoothCircle(cx + w * 0.18f, hy, hr, scale(WHITE, 0.85f));
}

void drawMouth(LGFX_Sprite& s, const FaceFrame& f, float cx, float cy, uint32_t col) {
  const FaceParams& p = f.p;
  cx += p.mouthX;
  if (f.emo == Emotion::Listening && f.talk < 0.05f) {  // sound bars instead of a mouth
    const int N = 7;
    for (int i = 0; i < N; i++) {
      float ph = f.t * 0.018f + i * 1.3f;
      float lvl = 0.25f + f.mic * (0.55f + 0.45f * sinf(ph)) * (1 - fabsf(i - 3.0f) * 0.12f);
      float bh = 4 + lvl * 28;
      float x = cx + (i - 3) * 10;
      s.fillSmoothRoundRect(x - 3, cy - bh / 2, 6, bh, 3, col);
    }
    return;
  }
  if (p.mouthW < 2) return;
  if (p.mouthRound > 0.5f) {  // "o"
    float rx = p.mouthW * 0.5f, ry = rx * (0.7f + p.mouthOpen * 0.6f);
    s.fillEllipse(cx, cy, rx, ry, col);
    if (rx > 7) s.fillEllipse(cx, cy + 1, rx - 4, ry - 4, scale(col, 0.25f));
    return;
  }
  const float hw = p.mouthW / 2;
  const float curve = p.mouthCurve * 9;        // corner lift in px
  const float open = p.mouthOpen * 20;         // opening in px at the centre
  const int N = 14;
  float ux[N + 1], uy[N + 1], ly[N + 1];
  for (int i = 0; i <= N; i++) {
    float u = -1 + 2.0f * i / N;
    ux[i] = cx + u * hw;
    float bow = 1 - u * u;
    uy[i] = cy - curve * (u * u) + curve * 0.4f;            // corners up when smiling
    ly[i] = uy[i] + open * bow * (curve >= 0 ? 1.0f : 0.6f);
    if (curve >= 0) uy[i] -= open * bow * 0.12f;
  }
  if (open > 2.5f) {
    for (int i = 0; i < N; i++)
      quad(s, ux[i], uy[i], ux[i + 1], uy[i + 1], ux[i + 1], ly[i + 1], ux[i], ly[i], col);
    // tongue / inner shade
    if (open > 8) {
      uint32_t in = scale(col, 0.18f);
      for (int i = 2; i < N - 2; i++)
        quad(s, ux[i], uy[i] + 3.5f, ux[i + 1], uy[i + 1] + 3.5f, ux[i + 1], ly[i + 1] - 3, ux[i], ly[i] - 3, in);
      s.fillEllipse(cx, ly[N / 2] - open * 0.22f, hw * 0.42f, open * 0.18f, scale(PINK, 0.8f));
    }
  }
  for (int i = 0; i < N; i++) s.drawWideLine(ux[i], uy[i], ux[i + 1], uy[i + 1], 3, col);
  if (open > 2.5f)
    for (int i = 0; i < N; i++) s.drawWideLine(ux[i], ly[i], ux[i + 1], ly[i + 1], 2.5f, col);
}

void drawExtras(LGFX_Sprite& s, const FaceFrame& f, float ox, float oy) {
  const uint32_t t = f.t;
  switch (f.emo) {
    case Emotion::Thinking: {  // three dots bubbling up-right
      for (int i = 0; i < 3; i++) {
        float ph = fmodf(t / 900.0f + i * 0.33f, 1.0f);
        float a = sinf(ph * 3.14159f);
        s.fillSmoothCircle(258 + i * 15 + ox * 0.3f, 34 - i * 7 + oy, 3 + i * 1.5f, scale(ACCENT, 0.3f + 0.7f * a));
      }
      break;
    }
    case Emotion::Sleepy: {    // floating Z's
      font(s, F18);
      s.setTextDatum(textdatum_t::middle_center);
      for (int i = 0; i < 3; i++) {
        float ph = fmodf(t / 2600.0f + i / 3.0f, 1.0f);
        s.setTextColor(scale(SUB, 1 - ph));
        s.drawString(i == 1 ? "z" : "Z", 248 + ph * 30 + i * 4, 50 - ph * 36);
      }
      break;
    }
    case Emotion::Love: {      // little hearts rising
      for (int i = 0; i < 3; i++) {
        float ph = fmodf(t / 2200.0f + i / 3.0f, 1.0f);
        float x = (i == 1 ? 40 : 280) + sinf(ph * 6 + i) * 6, y = 120 - ph * 90;
        heart(s, x, y, 12 + i * 2, scale(PINK, 1 - ph));
      }
      break;
    }
    case Emotion::Confused: {
      font(s, F26);
      s.setTextDatum(textdatum_t::middle_center);
      s.setTextColor(scale(ACCENT, 0.9f));
      s.drawString("?", 262 + sinf(t * 0.005f) * 3, 30 + oy);
      break;
    }
    case Emotion::Angry: {     // small anger mark
      float k = 0.6f + 0.4f * sinf(t * 0.01f);
      uint32_t c = scale(REDC, k);
      float x = 262, y = 26;
      s.drawWideLine(x - 8, y - 3, x - 3, y - 3, 2, c); s.drawWideLine(x - 3, y - 3, x - 3, y - 8, 2, c);
      s.drawWideLine(x + 3, y - 8, x + 3, y - 3, 2, c); s.drawWideLine(x + 3, y - 3, x + 8, y - 3, 2, c);
      s.drawWideLine(x - 8, y + 3, x - 3, y + 3, 2, c); s.drawWideLine(x - 3, y + 3, x - 3, y + 8, 2, c);
      s.drawWideLine(x + 3, y + 8, x + 3, y + 3, 2, c); s.drawWideLine(x + 3, y + 3, x + 8, y + 3, 2, c);
      break;
    }
    case Emotion::Surprised: {
      if (f.sinceChange < 900) {
        float k = 1 - f.sinceChange / 900.0f;
        font(s, F26);
        s.setTextDatum(textdatum_t::middle_center);
        s.setTextColor(scale(YELLOW, k));
        s.drawString("!", 268, 30);
      }
      break;
    }
    default: break;
  }
}

void spinner(LGFX_Sprite& s, int cx, int cy, int r, uint32_t t, uint32_t col) {
  for (int i = 0; i < 8; i++) {
    float a = i * 3.14159f / 4;
    float k = fmodf(i / 8.0f - t / 1000.0f + 8, 1.0f);
    s.fillSmoothCircle(cx + cosf(a) * r, cy + sinf(a) * r, 3.2f, scale(col, 0.15f + 0.85f * k));
  }
}

void wifiIcon(LGFX_Sprite& s, int x, int y, int bars, uint32_t on, uint32_t off) {
  // x,y = bottom centre
  s.fillSmoothCircle(x, y - 1, 1.8f, bars > 0 ? on : off);
  for (int i = 1; i <= 3; i++) {
    int r0 = 2 + i * 3, r1 = r0 + 2;
    s.fillArc(x, y, r0, r1, 225, 315, bars >= i ? on : off);
  }
}

// word-wrap UTF-8 text into lines that fit maxW with the current font
int wrapLines(LGFX_Sprite& s, const char* text, int maxW, char out[][128], int maxLines) {
  int ln = 0;
  out[0][0] = 0;
  const char* p = text;
  char word[96];
  while (*p) {
    int n = 0;
    while (*p == ' ') p++;
    while (*p && *p != ' ' && n < (int)sizeof(word) - 1) word[n++] = *p++;
    word[n] = 0;
    if (!n) break;
    char trial[230];
    snprintf(trial, sizeof(trial), "%s%s%s", out[ln], out[ln][0] ? " " : "", word);
    if ((s.textWidth(trial) <= maxW || !out[ln][0]) && strlen(trial) < 127) {
      strcpy(out[ln], trial);
    } else {
      if (ln + 1 >= maxLines) break;
      ln++;
      snprintf(out[ln], 128, "%s", word);
    }
  }
  return out[0][0] ? ln + 1 : 0;
}

void drawWrapped(LGFX_Sprite& s, const char* text, int cx, int y, int maxW, uint32_t col) {
  char lines[3][128];
  int n = wrapLines(s, text, maxW, lines, 3);
  s.setTextDatum(textdatum_t::middle_center);
  s.setTextColor(col);
  int lh = s.fontHeight() + 1;
  for (int i = 0; i < n; i++) s.drawString(lines[i], cx, y - (n - 1 - i) * lh);
}

}  // namespace

void begin(LGFX_Sprite& s) {
  curFont = -1;
  font(s, F18);
}

void drawStatusBar(LGFX_Sprite& s, const Status& st) {
  wifiIcon(s, 14, 15, st.wifi ? st.rssiBars : 0, st.wifi ? scale(ACCENT, 0.8f) : REDC, DIM);
  s.fillSmoothCircle(30, 10, 2.5f, st.server ? GREEN : scale(REDC, 0.8f));
  if (st.battery >= 0) {
    int x = W - 30, y = 5, w = 22, h = 11;
    uint32_t c = st.battery < 15 ? REDC : scale(TXT, 0.7f);
    s.drawRoundRect(x, y, w, h, 3, c);
    s.fillRect(x + w, y + 3, 2, h - 6, c);
    int fw = (w - 4) * st.battery / 100;
    s.fillRect(x + 2, y + 2, fw, h - 4, st.charging ? GREEN : c);
  }
}

void drawFace(LGFX_Sprite& s, const FaceFrame& f, const Overlay& ov) {
  s.fillScreen(BG);
  const FaceParams& p = f.p;
  const float lift = (ov.caption && ov.caption[0]) ? -8 : 0;
  const float ox = f.lookX, oy = f.lookY + f.breath + lift;
  const uint32_t col = p.eyeColor;

  drawEye(s, p.eye[0], W / 2 - EYE_DX + ox, EYE_Y + oy, true, col, f.t);
  drawEye(s, p.eye[1], W / 2 + EYE_DX + ox, EYE_Y + oy, false, col, f.t);
  if (p.blush > 0.02f) {
    uint32_t b = scale(PINK, 0.45f * p.blush);
    s.fillEllipse(W / 2 - EYE_DX - 16 + ox * 0.5f, EYE_Y + 44 + oy, 17, 7, b);
    s.fillEllipse(W / 2 + EYE_DX + 16 + ox * 0.5f, EYE_Y + 44 + oy, 17, 7, b);
  }
  drawMouth(s, f, W / 2 + ox * 0.5f, MOUTH_Y + oy * 0.6f, col);
  drawExtras(s, f, ox, oy);

  if (ov.recording) {
    int x = W / 2 - 26, y = 4;
    s.fillSmoothRoundRect(x, y, 52, 18, 9, scale(REDC, 0.9f));
    float k = 0.5f + 0.5f * sinf(f.t * 0.012f);
    s.fillSmoothCircle(x + 11, y + 9, 4, scale(WHITE, 0.5f + 0.5f * k));
    font(s, F14);
    s.setTextDatum(textdatum_t::middle_left);
    s.setTextColor(WHITE);
    s.drawString("REC", x + 19, y + 9);
  }
  if (ov.caption && ov.caption[0]) {
    font(s, F18);
    static char lines[12][128];
    int n = wrapLines(s, ov.caption, W - 24, lines, 12);
    if (n > 0) {
      float pr = ov.captionProgress < 0 ? 0 : ov.captionProgress > 0.999f ? 0.999f : ov.captionProgress;
      int idx = (int)(pr * n);
      const int bh = 26;
      for (int y = H - bh - 6; y < H; y++) {   // soft fade into the black panel
        float k = (y - (H - bh - 6)) / 6.0f;
        if (k > 1) k = 1;
        s.drawFastHLine(0, y, W, scale(PANEL, k));
      }
      s.setTextDatum(textdatum_t::middle_center);
      s.setTextColor(TXT);
      s.drawString(lines[idx], W / 2, H - 14);
      if (n > 1)   // page dots
        for (int i = 0; i < n; i++) s.fillSmoothCircle(W - 12 - (n - 1 - i) * 7, H - bh - 1, 2, i == idx ? ACCENT : DIM);
    }
  }
}

void drawBoot(LGFX_Sprite& s, uint32_t t, float progress) {
  s.fillScreen(BG);
  // logo: two eyes + smile
  float blink = (t % 2600) < 140 ? 0.15f : 1.0f;
  s.fillSmoothRoundRect(W / 2 - 46, 44 + 24 * (1 - blink), 30, 48 * blink, 12 * blink, ACCENT);
  s.fillSmoothRoundRect(W / 2 + 16, 44 + 24 * (1 - blink), 30, 48 * blink, 12 * blink, ACCENT);
  font(s, F26);
  s.setTextDatum(textdatum_t::middle_center);
  s.setTextColor(TXT);
  s.drawString("DeskBot", W / 2, 120);
  int bw = 140, bx = W / 2 - bw / 2, by = 146;
  s.fillSmoothRoundRect(bx, by, bw, 6, 3, DIM);
  if (progress > 0) s.fillSmoothRoundRect(bx, by, 6 + (bw - 6) * progress, 6, 3, ACCENT);
}

void drawWifiConnecting(LGFX_Sprite& s, uint32_t t, const char* ssid) {
  s.fillScreen(BG);
  int bars = (t / 350) % 4;
  // big animated wifi symbol
  int cx = W / 2, cy = 82;
  s.fillSmoothCircle(cx, cy - 2, 5, ACCENT);
  for (int i = 1; i <= 3; i++) {
    int r0 = 6 + i * 11, r1 = r0 + 6;
    s.fillArc(cx, cy, r0, r1, 225, 315, bars >= i ? ACCENT : DIM);
  }
  font(s, F18);
  s.setTextDatum(textdatum_t::middle_center);
  s.setTextColor(TXT);
  s.drawString("Wi-Fi'ye bağlanıyor…", W / 2, 116);
  font(s, F14);
  s.setTextColor(SUB);
  s.drawString(ssid ? ssid : "", W / 2, 140);
}

void drawWifiSetup(LGFX_Sprite& s, uint32_t t, const SetupInfo& info) {
  s.fillScreen(BG);
  // QR code to join the setup access point (standard WIFI: URI, open network)
  char qr[96];
  snprintf(qr, sizeof(qr), "WIFI:T:nopass;S:%s;;", info.apName);
  s.fillSmoothRoundRect(10, 14, 144, 144, 10, WHITE);
  s.qrcode(qr, 16, 20, 132, 3);
  int x = 168;
  font(s, F18);
  s.setTextDatum(textdatum_t::top_left);
  s.setTextColor(ACCENT);
  s.drawString("Kurulum", x, 16);
  font(s, F14);
  s.setTextColor(TXT);
  s.drawString("1. Kodu okut veya", x, 46);
  s.drawString("   bu ağa bağlan:", x, 64);
  s.setTextColor(YELLOW);
  s.drawString(info.apName, x + 8, 84);
  s.setTextColor(TXT);
  s.drawString("2. Açılan sayfada", x, 108);
  s.drawString("   Wi-Fi'ni seç.", x, 126);
  s.setTextColor(SUB);
  s.drawString(info.url, x, 148);
  (void)t;
}

void drawServerSearch(LGFX_Sprite& s, uint32_t t) {
  s.fillScreen(BG);
  spinner(s, W / 2, 68, 22, t, ACCENT);
  font(s, F18);
  s.setTextDatum(textdatum_t::middle_center);
  s.setTextColor(TXT);
  s.drawString("Sunucu aranıyor…", W / 2, 116);
  font(s, F14);
  s.setTextColor(SUB);
  s.drawString("Mac'te server.py çalışıyor mu?", W / 2, 140);
}

void drawError(LGFX_Sprite& s, uint32_t t, const char* title, const char* detail) {
  s.fillScreen(BG);
  float k = 0.75f + 0.25f * sinf(t * 0.004f);
  // X_X face
  for (int side = -1; side <= 1; side += 2) {
    int cx = W / 2 + side * 50, cy = 56;
    s.drawWideLine(cx - 14, cy - 14, cx + 14, cy + 14, 4.5f, scale(REDC, k));
    s.drawWideLine(cx - 14, cy + 14, cx + 14, cy - 14, 4.5f, scale(REDC, k));
  }
  font(s, F18);
  s.setTextDatum(textdatum_t::middle_center);
  s.setTextColor(TXT);
  s.drawString(title ? title : "Hata", W / 2, 106);
  font(s, F14);
  drawWrapped(s, detail ? detail : "", W / 2, 140, W - 30, SUB);
}

}  // namespace ui
