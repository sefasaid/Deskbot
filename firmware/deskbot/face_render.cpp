#include "face_render.h"
#include <math.h>
#include <string.h>
#include "fonts_tr.h"

#ifndef FACE_LCD_GRID
#define FACE_LCD_GRID 1   // default: fine dot grid over the face, like a real LCD seen up close
#endif

namespace ui {
RenderOptions renderOptions{FACE_LCD_GRID != 0, true};
bool english = false;
namespace {
const char* L(const char* tr, const char* en) { return english ? en : tr; }
}
namespace {

constexpr uint32_t BG = 0x000000;
constexpr uint32_t DIM = 0x2A3440;
constexpr uint32_t TXT = 0xE8F4FF;
constexpr uint32_t SUB = 0x8FA3B8;
constexpr uint32_t ACCENT = 0xBFE0F5;
constexpr uint32_t PINK = 0xFF5C9A;
constexpr uint32_t REDC = 0xFF4D4D;
constexpr uint32_t WHITE = 0xFFFFFF, YELLOW = 0xFFD84D, GREEN = 0x3DDC84, PANEL = 0x0B141E;
// NOTE: LovyanGFX reads a plain int literal as RGB565 - always pass these uint32_t constants.

constexpr int EYE_Y = 68, EYE_DX = 70, MOUTH_Y = 116;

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

// ---- the face: monochrome LCD look -------------------------------------------------
// Every feature is drawn three times: two dim, grown copies (the glow) and the core.
// g = how much the shape grows (px), c = colour of this pass.

void eyeShape(LGFX_Sprite& s, const EyeShape& e, float cx, float cy, bool leftEye, float k, float g,
              uint32_t c, uint32_t t) {
  cy += e.dy * k;
  const float w = e.w * k, h = e.h * k, th = 7 * k + 2 * g;   // stroke width of line eyes
  switch (e.kind) {
    case EyeKind::Heart:
      heart(s, cx, cy, w * (1 + 0.06f * sinf(t * 0.012f)) + 2 * g, c);
      return;
    case EyeKind::Caret: {     // ^
      float hw = w * 0.45f, hh = h * 0.45f;
      s.drawWideLine(cx - hw, cy + hh, cx, cy - hh, th, c);
      s.drawWideLine(cx, cy - hh, cx + hw, cy + hh, th, c);
      return;
    }
    case EyeKind::Chevron: {   // >  <
      float dir = leftEye ? 1 : -1, hw = w * 0.36f, hh = h * 0.42f;
      s.drawWideLine(cx - dir * hw, cy - hh, cx + dir * hw, cy, th, c);
      s.drawWideLine(cx + dir * hw, cy, cx - dir * hw, cy + hh, th, c);
      return;
    }
    case EyeKind::ClosedArc: {   // a lower arc, like a content closed eye
      float hw = w * 0.45f, hh = h * 0.5f, px = 0, py = 0;
      for (int i = 0; i <= 10; i++) {
        float u = -1 + i / 5.0f, x = cx + u * hw, y = cy + hh * (1 - u * u) - hh * 0.5f;
        if (i) s.drawWideLine(px, py, x, y, th, c);
        px = x; py = y;
      }
      return;
    }
    case EyeKind::ClosedLine:
      s.drawWideLine(cx - w * 0.45f, cy, cx + w * 0.45f, cy, th, c);
      return;
    case EyeKind::Star: {      // 5-point star, gently pulsing
      float ro = (w / 2) * (1 + 0.08f * sinf(t * 0.015f)) + g * 1.4f, ri = ro * 0.45f;
      float rot = -1.5708f + sinf(t * 0.004f) * 0.15f;
      for (int i = 0; i < 5; i++) {
        float a0 = rot + i * 1.2566f, a1 = a0 + 0.6283f, a2 = a0 - 0.6283f;
        s.fillTriangle(cx + cosf(a0) * ro, cy + sinf(a0) * ro, cx + cosf(a1) * ri, cy + sinf(a1) * ri,
                       cx + cosf(a2) * ri, cy + sinf(a2) * ri, c);
      }
      s.fillCircle(cx, cy, ri + 1, c);
      return;
    }
    case EyeKind::Spiral: {    // turning spiral
      float rot = t * 0.009f * (leftEye ? 1 : -1), px = cx, py = cy;
      const int N = 40;
      for (int i = 1; i <= N; i++) {
        float u = i / (float)N, a = rot + u * 13.8f, r = (0.12f + 0.88f * u) * w * 0.55f;
        float x = cx + cosf(a) * r, y = cy + sinf(a) * r;
        s.drawWideLine(px, py, x, y, 3.2f * k + g, c);
        px = x; py = y;
      }
      return;
    }
    case EyeKind::Cross: {     // X
      float hw = w * 0.38f;
      s.drawWideLine(cx - hw, cy - hw, cx + hw, cy + hw, th, c);
      s.drawWideLine(cx - hw, cy + hw, cx + hw, cy - hw, th, c);
      return;
    }
    case EyeKind::Normal: break;
  }
  // dot (or bar, when squeezed by a blink)
  float ww = w + 2 * g, hh = h + 2 * g, r = (ww < hh ? ww : hh) / 2;
  s.fillSmoothRoundRect(cx - ww / 2, cy - hh / 2, ww, hh, r, c);
}

void brow(LGFX_Sprite& s, const EyeShape& e, float cx, float cy, bool leftEye, float k, float g, uint32_t c) {
  if (e.brow < 0.05f) return;
  // + angle: inner end (towards the face centre) lower = angry; - angle: inner end higher = sad
  const float len = 40 * k * e.brow, y = cy + e.dy * k - e.h * k / 2 - 13 * k;
  const float dy = tanf(e.lidAngle * 3.14159f / 180) * len / 2;
  const float inner = leftEye ? 1 : -1;
  s.drawWideLine(cx - inner * len / 2, y - dy, cx + inner * len / 2, y + dy, 6 * k + 2 * g, c);
}

// fills a band between two curves sampled at N+1 points (strips of quads)
void band(LGFX_Sprite& s, const float* x, const float* y0, const float* y1, int n, uint32_t c) {
  for (int i = 0; i < n; i++) quad(s, x[i], y0[i], x[i + 1], y0[i + 1], x[i + 1], y1[i + 1], x[i], y1[i], c);
}

void mouthShape(LGFX_Sprite& s, const FaceFrame& f, float cx, float cy, float k, float g, uint32_t c) {
  const FaceParams& p = f.p;
  cx += p.mouthX * k;
  if (f.emo == Emotion::Listening && f.talk < 0.05f) {   // level bars instead of a mouth
    for (int i = 0; i < 5; i++) {
      float ph = f.t * 0.02f + i * 1.7f;
      float lvl = 0.2f + f.mic * (0.6f + 0.4f * sinf(ph)) * (1 - fabsf(i - 2.0f) * 0.18f);
      float bh = (8 + lvl * 30) * k + 2 * g, bw = 8 * k + 2 * g;
      s.fillSmoothRoundRect(cx + (i - 2) * 15 * k - bw / 2, cy - bh / 2, bw, bh, bw / 2, c);
    }
    return;
  }
  if (p.mouthW < 2) return;
  const float hw = p.mouthW * k / 2, th = 9 * k + 2 * g;
  if (p.mouthRound > 0.5f) {             // tall "o" pill
    float w = p.mouthW * k + 2 * g, h = (16 + p.mouthOpen * 26) * k + 2 * g;
    s.fillSmoothRoundRect(cx - w / 2, cy - h / 2 + 4 * k, w, h, w / 2, c);
    return;
  }
  if (fabsf(p.mouthCurve) < 0.08f && fabsf(p.mouthTilt) < 0.08f && p.mouthWave < 0.05f) {
    float w = p.mouthW * k + 2 * g, h = 12 * k + p.mouthOpen * 28 * k + 2 * g;
    s.fillSmoothRoundRect(cx - w / 2, cy - h / 2, w, h, fminf(h / 2, 12 * k + g), c);
    return;
  }
  const int N = 20;
  float xs[N + 1], top[N + 1], bot[N + 1];
  const float curve = p.mouthCurve * 13 * k;     // + corners up (smile)
  const float open = p.mouthOpen * 32 * k;       // extra depth of the open mouth
  const float o = fminf(1, open / (14 * k));     // 0 = closed line, 1 = flat-topped open mouth
  const float half = 4.5f * k + g;               // half the stroke width
  for (int i = 0; i <= N; i++) {
    float u = -1 + 2.0f * i / N;
    xs[i] = cx + u * hw;
    float line = cy - curve * (u * u) + curve * 0.5f - p.mouthTilt * 9 * k * u    // closed mouth
                 + p.mouthWave * 4.5f * k * sinf(u * 9.42f + f.t * 0.012f);
    float flat = cy - curve * 0.12f * (u * u) - p.mouthTilt * 5 * k * u;          // open: top nearly straight
    float mid = line + (flat - line) * o;
    float depth = open * sqrtf(fmaxf(0, 1 - powf(fabsf(u), 2.4f)));
    if (p.mouthCurve >= 0) { top[i] = mid - half; bot[i] = mid + half + depth; }
    else { top[i] = mid - half - depth; bot[i] = mid + half; }
  }
  band(s, xs, top, bot, N, c);
  // round caps at both ends
  s.fillSmoothCircle(xs[0], (top[0] + bot[0]) / 2, half, c);
  s.fillSmoothCircle(xs[N], (top[N] + bot[N]) / 2, half, c);
}

void blushLines(LGFX_Sprite& s, float cx, float cy, float k, float a, float g, uint32_t c) {
  if (a < 0.05f) return;
  for (int i = -1; i <= 1; i++) {   // ///
    float x = cx + i * 9 * k;
    s.drawWideLine(x - 3 * k, cy + 5 * k, x + 3 * k, cy - 5 * k, (3.5f * k + 2 * g) * a, c);
  }
}

void tears(LGFX_Sprite& s, float cx, float cy, float k, float a, uint32_t t, float g, uint32_t c) {
  if (a < 0.05f) return;
  for (int i = 0; i < 2; i++) {     // two drops per eye, falling one after the other
    float ph = fmodf(t / 900.0f + i * 0.5f, 1.0f);
    float y = cy + ph * 46 * k, r = (3.5f + 1.5f * (1 - ph)) * k * a + g;
    s.fillSmoothCircle(cx, y, r, c);
    s.fillTriangle(cx - r * 0.9f, y - r * 0.3f, cx + r * 0.9f, y - r * 0.3f, cx, y - r * 2.4f, c);
  }
}

void sweatDrop(LGFX_Sprite& s, float x, float y, float k, float a, float g, uint32_t c) {
  if (a < 0.05f) return;
  float r = 6.5f * k * a + g;
  s.fillSmoothCircle(x, y, r, c);
  s.fillTriangle(x - r * 0.95f, y - r * 0.3f, x + r * 0.95f, y - r * 0.3f, x, y - r * 2.6f, c);
}

void drawExtras(LGFX_Sprite& s, const FaceFrame& f, float ox, float oy, uint32_t c) {
  const uint32_t t = f.t;
  switch (f.emo) {
    case Emotion::Thinking:     // three dots blinking in turn, top right
      for (int i = 0; i < 3; i++) {
        float a = 0.5f + 0.5f * sinf(t * 0.006f - i * 1.1f);
        s.fillSmoothCircle(262 + i * 14 + ox * 0.3f, 30 + oy * 0.3f, 3.5f, scale(c, 0.25f + 0.75f * a));
      }
      break;
    case Emotion::Sleepy: {     // small z's drifting up
      font(s, F18);
      s.setTextDatum(textdatum_t::middle_center);
      for (int i = 0; i < 3; i++) {
        float ph = fmodf(t / 2600.0f + i / 3.0f, 1.0f);
        s.setTextColor(scale(c, 1 - ph));
        s.drawString("z", 250 + ph * 28 + i * 4, 52 - ph * 34);
      }
      break;
    }
    case Emotion::Confused: {
      font(s, F26);
      s.setTextDatum(textdatum_t::middle_center);
      s.setTextColor(scale(c, 0.8f));
      s.drawString("?", 266 + sinf(t * 0.005f) * 3, 32 + oy * 0.3f);
      break;
    }
    default: break;
  }
}

// a short digital glitch: a few horizontal bands slide sideways
void glitchBands(LGFX_Sprite& s, uint32_t seed) {
  uint16_t* buf = (uint16_t*)s.getBuffer();
  if (!buf || s.getColorDepth() != 16) return;
  static uint16_t tmp[W];
  for (int b = 0; b < 4; b++) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    int y0 = 30 + seed % 110, h = 3 + (seed >> 8) % 12, dx = (int)((seed >> 16) % 25) - 12;
    if (!dx) dx = 6;
    for (int y = y0; y < y0 + h && y < H; y++) {
      uint16_t* row = buf + y * W;
      for (int x = 0; x < W; x++) { int sx = x - dx; tmp[x] = (sx >= 0 && sx < W) ? row[sx] : 0; }
      memcpy(row, tmp, sizeof(tmp));
    }
  }
}

// LCD look: darken every third row and column so the light shows as a fine dot grid.
void lcdGrid(LGFX_Sprite& s, int y0, int y1) {
  uint16_t* buf = (uint16_t*)s.getBuffer();
  if (!buf || s.getColorDepth() != 16) return;
  auto dim = [](uint16_t v) -> uint16_t {          // sprite stores RGB565 big-endian
    uint16_t c = (uint16_t)((v >> 8) | (v << 8));
    c = c - ((c >> 2) & 0x39E7);                   // each channel to 3/4
    return (uint16_t)((c >> 8) | (c << 8));
  };
  for (int y = y0; y < y1; y++) {
    uint16_t* row = buf + y * W;
    if (y % 3 == 2) { for (int x = 0; x < W; x++) if (row[x]) row[x] = dim(row[x]); }
    else { for (int x = 2; x < W; x += 3) if (row[x]) row[x] = dim(row[x]); }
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
  const bool cap = ov.caption && ov.caption[0];
  const float lift = cap ? -10 : 0;
  const float ox = f.lookX + f.jx, oy = f.lookY + f.breath + lift + f.jy;
  const float k = f.pop;                         // whole face pops a little on a change
  const float ex = EYE_DX * k, cx = W / 2 + ox, ey = EYE_Y + oy, my = MOUTH_Y + oy * 0.6f + (k - 1) * 20;
  const uint32_t col = p.eyeColor;
  // glow passes (wide and dim), then the core
  const float grow[4] = {7, 4.5f, 2, 0};
  const float gain[4] = {0.05f, 0.09f, 0.17f, 1};
  for (int pass = renderOptions.glow ? 0 : 3; pass < 4; pass++) {
    const float g = grow[pass];
    const uint32_t c = scale(col, gain[pass]);
    for (int i = 0; i < 2; i++) {
      const float x = cx + (i ? ex : -ex);
      eyeShape(s, p.eye[i], x, ey, i == 0, k, g, c, f.t);
      brow(s, p.eye[i], x, ey, i == 0, k, g, c);
    }
    mouthShape(s, f, cx - ox * 0.5f, my, k, g, c);
    sweatDrop(s, cx - ex - 28 * k, ey + 10, k, p.sweat, g, c);
    blushLines(s, cx - ex - 22 * k, ey + 34 * k, k, p.blush, g, c);
    blushLines(s, cx + ex + 22 * k, ey + 34 * k, k, p.blush, g, c);
    tears(s, cx - ex, ey + 14 * k, k, p.tears, f.t, g, c);
    tears(s, cx + ex, ey + 14 * k, k, p.tears, f.t + 430, g, c);
  }
  drawExtras(s, f, ox, oy, col);
  if (f.glitch > 0) glitchBands(s, f.glitchSeed);
  if (renderOptions.grid) lcdGrid(s, 0, H);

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
  float blink = (t % 2600) < 140 ? 0.2f : 1.0f;
  for (int i = -1; i <= 1; i += 2) {
    float h = 24 * blink;
    s.fillSmoothRoundRect(W / 2 + i * 40 - 12, 62 - h / 2, 24, h, h < 24 ? h / 2 : 12, WHITE);
  }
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
  s.drawString(L("Wi-Fi'ye bağlanıyor…", "Joining Wi-Fi…"), W / 2, 116);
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
  s.drawString(L("Kurulum", "Setup"), x, 16);
  font(s, F14);
  s.setTextColor(TXT);
  s.drawString(L("1. Kodu okut veya", "1. Scan the code or"), x, 46);
  s.drawString(L("   bu ağa bağlan:", "   join this network:"), x, 64);
  s.setTextColor(YELLOW);
  s.drawString(info.apName, x + 8, 84);
  s.setTextColor(TXT);
  s.drawString(L("2. Açılan sayfada", "2. On the page that"), x, 108);
  s.drawString(L("   Wi-Fi'ni seç.", "   opens, pick Wi-Fi."), x, 126);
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
  s.drawString(L("Sunucu aranıyor…", "Looking for the server…"), W / 2, 116);
  font(s, F14);
  s.setTextColor(SUB);
  s.drawString(L("server.py çalışıyor mu?", "Is server.py running?"), W / 2, 140);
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
