#include "anim.h"
#include <math.h>
#include <string.h>

namespace {
// One colour, like a monochrome LCD: soft cool white. The renderer adds the glow.
constexpr uint32_t LCD = 0xE4F1FF;
constexpr uint32_t BLEND_MS = 140;   // snappy: expressions switch almost instantly

const char* const kIds[] = {"neutral", "happy", "laugh", "sad", "angry", "surprised",
                            "love", "sleepy", "thinking", "listening", "confused", "wink",
                            "scared", "excited", "dizzy", "smug", "shy", "crying", "bored", "dead"};

EyeShape eye(float w, float h, EyeKind k = EyeKind::Normal, float dy = 0, float brow = 0, float browAngle = 0) {
  float r = (w < h ? w : h) / 2;
  return EyeShape{w, h, r, 0, browAngle, 0, dy, k, brow};
}
constexpr float D = 30;   // eye dot diameter

FaceParams builtin(Emotion e) {
  const EyeShape dot = eye(D, D);
  //          eyes        mouthW curve open round  x  tilt  colour blush sweat wave tears
  FaceParams p{{dot, dot}, 62,   0,    0,   0,     0, 0,    LCD,   0,    0,    0,   0};
  switch (e) {
    case Emotion::Neutral: break;                                   // ●  ●  /  ▬
    case Emotion::Happy:                                            // ●  ●  /  ‿
      p.mouthW = 56; p.mouthCurve = 1; break;
    case Emotion::Laugh:                                            // ^  ^  /  big grin
      p.eye[0] = p.eye[1] = eye(34, 20, EyeKind::Caret, 2);
      p.mouthW = 92; p.mouthCurve = 0.15f; p.mouthOpen = 0.9f; break;
    case Emotion::Sad:                                              // brows up in the middle, frown, sweat
      p.eye[0] = p.eye[1] = eye(24, 24, EyeKind::Normal, 6, 1, -18);
      p.mouthW = 40; p.mouthCurve = -0.9f; p.sweat = 1; break;
    case Emotion::Angry:                                            // brows down in the middle, gritted bar
      p.eye[0] = p.eye[1] = eye(28, 28, EyeKind::Normal, 4, 1, 20);
      p.mouthW = 84; p.mouthOpen = 0.35f; break;
    case Emotion::Surprised:                                        // ●  ●  /  tall o
      p.eye[0] = p.eye[1] = eye(34, 34, EyeKind::Normal, -3);
      p.mouthW = 24; p.mouthRound = 1; p.mouthOpen = 0.75f; break;
    case Emotion::Love:
      p.eye[0] = p.eye[1] = eye(40, 40, EyeKind::Heart);
      p.mouthW = 50; p.mouthCurve = 1; break;
    case Emotion::Sleepy:                                           // ▬  ▬  /  ‿ (small)
      p.eye[0] = p.eye[1] = eye(40, 8, EyeKind::Normal, 6);
      p.mouthW = 30; p.mouthCurve = 0.7f; break;
    case Emotion::Thinking:                                         // ●  ‿  /  ▬ off to the side
      p.eye[1] = eye(34, 16, EyeKind::ClosedArc, 2);
      p.mouthW = 32; p.mouthX = 22; break;
    case Emotion::Listening:                                        // big dots, mouth -> sound bars
      p.eye[0] = p.eye[1] = eye(34, 34, EyeKind::Normal, -2);
      p.mouthW = 0; break;
    case Emotion::Confused:                                         // uneven eyes, smirk, sweat
      p.eye[0] = eye(D, D, EyeKind::Normal, -3);
      p.eye[1] = eye(22, 22, EyeKind::Normal, 4, 1, -10);
      p.mouthW = 60; p.mouthTilt = 0.6f; p.mouthX = -4; p.sweat = 0.8f; break;
    case Emotion::Wink:                                             // ●  ^  /  ‿
      p.eye[1] = eye(34, 20, EyeKind::Caret, 2);
      p.mouthW = 54; p.mouthCurve = 1; break;
    case Emotion::Scared:                                           // tiny dots, tall arch, sweat (trembles)
      p.eye[0] = p.eye[1] = eye(18, 18, EyeKind::Normal, -4, 0.8f, -14);
      p.mouthW = 36; p.mouthCurve = -0.4f; p.mouthOpen = 0.8f; p.sweat = 1; break;
    case Emotion::Excited:                                          // stars, big grin (hops)
      p.eye[0] = p.eye[1] = eye(42, 42, EyeKind::Star, -2);
      p.mouthW = 80; p.mouthCurve = 0.2f; p.mouthOpen = 0.75f; break;
    case Emotion::Dizzy:                                            // spinning spirals, wobbly mouth (sways)
      p.eye[0] = p.eye[1] = eye(36, 36, EyeKind::Spiral);
      p.mouthW = 58; p.mouthWave = 1; break;
    case Emotion::Smug:                                             // half-closed bars, smirk
      p.eye[0] = p.eye[1] = eye(36, 12, EyeKind::Normal, 2);
      p.mouthW = 50; p.mouthTilt = 0.8f; p.mouthCurve = 0.45f; p.mouthX = 8; break;
    case Emotion::Shy:                                              // looks away, blush lines, small wobbly mouth
      p.eye[0] = p.eye[1] = eye(26, 26, EyeKind::Normal, 6);
      p.mouthW = 30; p.mouthWave = 0.6f; p.blush = 1; break;
    case Emotion::Crying:                                           // closed arcs, tears, frown
      p.eye[0] = p.eye[1] = eye(34, 30, EyeKind::Chevron, 2);
      p.mouthW = 46; p.mouthCurve = -0.4f; p.mouthOpen = 0.45f; p.tears = 1; break;
    case Emotion::Bored:                                            // half lids, mouth to the side
      p.eye[0] = p.eye[1] = eye(32, 13, EyeKind::Normal, 6);
      p.mouthW = 34; p.mouthX = 18; break;
    case Emotion::Dead:                                             // X  X  /  ▬
      p.eye[0] = p.eye[1] = eye(30, 30, EyeKind::Cross);
      p.mouthW = 44; break;
    default: break;
  }
  return p;
}

FaceParams g_custom[(int)Emotion::COUNT];
bool g_hasCustom[(int)Emotion::COUNT] = {};
uint32_t g_color = 0;

FaceParams preset(Emotion e) {
  int i = (int)e;
  FaceParams p = (i < (int)Emotion::COUNT && g_hasCustom[i]) ? g_custom[i] : builtin(e);
  if (g_color) p.eyeColor = g_color;
  return p;
}

float lerp(float a, float b, float t) { return a + (b - a) * t; }
uint32_t lerpColor(uint32_t a, uint32_t b, float t) {
  uint32_t out = 0;
  for (int s = 0; s <= 16; s += 8) {
    float ca = (a >> s) & 0xFF, cb = (b >> s) & 0xFF;
    out |= (uint32_t)(lerp(ca, cb, t) + 0.5f) << s;
  }
  return out;
}
EyeShape lerpEye(const EyeShape& a, const EyeShape& b, float t) {
  return EyeShape{lerp(a.w, b.w, t), lerp(a.h, b.h, t), lerp(a.r, b.r, t), lerp(a.lid, b.lid, t),
                  lerp(a.lidAngle, b.lidAngle, t), lerp(a.squint, b.squint, t), lerp(a.dy, b.dy, t),
                  t < 0.5f ? a.kind : b.kind, lerp(a.brow, b.brow, t)};
}
FaceParams lerpFace(const FaceParams& a, const FaceParams& b, float t) {
  FaceParams o;
  for (int i = 0; i < 2; i++) o.eye[i] = lerpEye(a.eye[i], b.eye[i], t);
  o.mouthW = lerp(a.mouthW, b.mouthW, t);
  o.mouthCurve = lerp(a.mouthCurve, b.mouthCurve, t);
  o.mouthOpen = lerp(a.mouthOpen, b.mouthOpen, t);
  o.mouthRound = lerp(a.mouthRound, b.mouthRound, t);
  o.mouthX = lerp(a.mouthX, b.mouthX, t);
  o.mouthTilt = lerp(a.mouthTilt, b.mouthTilt, t);
  o.sweat = lerp(a.sweat, b.sweat, t);
  o.mouthWave = lerp(a.mouthWave, b.mouthWave, t);
  o.tears = lerp(a.tears, b.tears, t);
  o.eyeColor = lerpColor(a.eyeColor, b.eyeColor, t);
  o.blush = lerp(a.blush, b.blush, t);
  return o;
}
float easeInOut(float t) { return t < 0.5f ? 2 * t * t : 1 - powf(-2 * t + 2, 2) / 2; }
}  // namespace

AnimOptions animOptions;

FaceParams defaultPreset(Emotion e) { return builtin(e); }
void setCustomPreset(Emotion e, const FaceParams& p) {
  if ((int)e >= (int)Emotion::COUNT) return;
  g_custom[(int)e] = p;
  g_hasCustom[(int)e] = true;
}
void clearCustomPresets() { for (auto& h : g_hasCustom) h = false; }
bool hasCustomPreset(Emotion e) { return (int)e < (int)Emotion::COUNT && g_hasCustom[(int)e]; }
void setFaceColor(uint32_t rgb) { g_color = rgb & 0xFFFFFF; }

const char* emotionId(Emotion e) {
  uint8_t i = (uint8_t)e;
  return i < (uint8_t)Emotion::COUNT ? kIds[i] : "neutral";
}

Emotion emotionFromId(const char* id) {
  if (!id) return Emotion::Neutral;
  for (uint8_t i = 0; i < (uint8_t)Emotion::COUNT; i++)
    if (strcmp(id, kIds[i]) == 0) return (Emotion)i;
  return Emotion::Neutral;
}

FaceAnimator::FaceAnimator(uint32_t seed) : seed_(seed ? seed : 1) {}

uint32_t FaceAnimator::rnd() {  // xorshift32: deterministic, so simulator screenshots are repeatable
  seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
  return seed_;
}
float FaceAnimator::rndf(float a, float b) { return a + (b - a) * (rnd() % 10000) / 10000.0f; }

void FaceAnimator::setEmotion(Emotion e, uint32_t holdMs) {
  holdUntil_ = holdMs ? lastT_ + holdMs : 0;
  if (e == target_) return;
  prev_ = target_;
  target_ = e;
  changeAt_ = lastT_;
  if (!blinking_) { blinking_ = true; blinkStart_ = lastT_; }   // a quick blink hides the switch
}

void FaceAnimator::lookAt(float x, float y, uint32_t holdMs) {
  lookTX_ = x; lookTY_ = y; forcedLookUntil_ = lastT_ + holdMs;
}

void FaceAnimator::update(uint32_t now) {
  if (first_) { first_ = false; lastT_ = now; changeAt_ = now; nextBlink_ = now + 1500; nextSaccade_ = now + 1200; nextTrick_ = now + 2500; }
  float dt = (now - lastT_) / 1000.0f;
  if (dt > 0.2f) dt = 0.2f;
  lastT_ = now;

  if (holdUntil_ && now >= holdUntil_) { holdUntil_ = 0; setEmotion(Emotion::Neutral); }

  // emotion blend
  float bt = (now - changeAt_) / (float)BLEND_MS;
  bt = bt >= 1 ? 1 : easeInOut(bt);
  FaceParams p = lerpFace(preset(prev_), preset(target_), bt);

  // blink (eyes that are already special shapes don't blink)
  const bool canBlink = target_ != Emotion::Laugh && target_ != Emotion::Love && target_ != Emotion::Dead &&
                        target_ != Emotion::Dizzy && target_ != Emotion::Excited && target_ != Emotion::Crying;
  const uint32_t blinkLen = target_ == Emotion::Sleepy ? 420 : 140;
  if (!blinking_ && now >= nextBlink_ && canBlink) { blinking_ = true; blinkStart_ = now; }
  float blink = 0;
  if (blinking_) {
    float ph = (now - blinkStart_) / (float)blinkLen;
    if (ph >= 1) {
      blinking_ = false;
      if (!doubleBlink_ && rnd() % 5 == 0) { doubleBlink_ = true; nextBlink_ = now + 90; }
      else { doubleBlink_ = false; nextBlink_ = now + (uint32_t)rndf(2400, 5600); }
    } else {
      blink = sinf(ph * 3.14159f);
    }
  }
  for (auto& e : p.eye) {
    if (e.kind != EyeKind::Normal) continue;
    float nh = e.h * (1 - 0.86f * blink);   // a dot squeezes into a short bar
    e.w *= 1 + 0.18f * blink;
    e.h = nh;
    if (e.r > e.h / 2) e.r = e.h / 2;
  }

  // gaze
  if (target_ == Emotion::Thinking) { lookTX_ = 10; lookTY_ = -9; }
  else if (now < forcedLookUntil_) { /* keep forced target */ }
  else if (target_ == Emotion::Listening || target_ == Emotion::Sleepy) { lookTX_ = 0; lookTY_ = target_ == Emotion::Sleepy ? 4 : 0; }
  else if (target_ == Emotion::Shy) { lookTX_ = -14; lookTY_ = 7; }
  else if (target_ == Emotion::Bored) { lookTX_ = 13; lookTY_ = 2; }
  else if (target_ == Emotion::Dead || target_ == Emotion::Dizzy) { lookTX_ = 0; lookTY_ = 0; }
  else if (now >= nextSaccade_) {
    nextSaccade_ = now + (uint32_t)rndf(1400, 4200);
    if (rnd() % 3 == 0) { lookTX_ = 0; lookTY_ = 0; }
    else { lookTX_ = rndf(-11, 11); lookTY_ = rndf(-6, 6); }
  }
  float k = 1 - expf(-dt * 22);
  lookX_ += (lookTX_ - lookX_) * k;
  lookY_ += (lookTY_ - lookY_) * k;

  // levels (fast attack, slow release)
  talk_ += (talkIn_ - talk_) * (talkIn_ > talk_ ? 1 - expf(-dt * 30) : 1 - expf(-dt * 10));
  mic_ += (micIn_ - mic_) * (micIn_ > mic_ ? 1 - expf(-dt * 30) : 1 - expf(-dt * 6));
  if (talk_ > 0.02f && p.mouthRound < 0.5f) {
    p.mouthOpen = fmaxf(p.mouthOpen, fminf(1, talk_ * 1.1f));
    if (p.mouthW < 56) p.mouthW = lerp(p.mouthW, 56, fminf(1, talk_ * 2));
    p.mouthTilt *= 1 - fminf(1, talk_ * 2);
  }

  // eyes stretch a little in the direction they move
  {
    float v = fabsf(lookX_ - prevLookX_) / fmaxf(dt, 0.001f);   // px/s
    prevLookX_ = lookX_;
    float st = fminf(0.22f, v * 0.0009f);
    for (auto& e : p.eye) if (e.kind == EyeKind::Normal) { e.w *= 1 + st; e.h *= 1 - st * 0.5f; }
  }

  // idle tricks: small things it does by itself when nothing happens
  float jx = 0, jy = 0, glitch = 0;
  const bool quiet = animOptions.idleTricks && target_ == Emotion::Neutral && talk_ < 0.02f && mic_ < 0.05f;
  if (!quiet) { if (nextTrick_ < now + 4000) nextTrick_ = now + 4000; trick_ = 0; }
  else if (!trick_ && now >= nextTrick_) { trick_ = 1 + rnd() % 4; trickStart_ = now; }
  if (trick_) {
    float ph = (now - trickStart_) / 1000.0f;
    switch (trick_) {
      case 1:   // look far left, then far right
        if (ph < 1.6f) { lookTX_ = ph < 0.8f ? -18 : 18; lookTY_ = 0; forcedLookUntil_ = now + 50; }
        else trick_ = 0;
        break;
      case 2:   // squint: suspicious for a moment
        if (ph < 0.9f) { float q = sinf(ph / 0.9f * 3.14159f); for (auto& e : p.eye) if (e.kind == EyeKind::Normal) e.h *= 1 - 0.6f * q; }
        else trick_ = 0;
        break;
      case 3:   // little hop
        if (ph < 0.5f) jy = -9 * sinf(ph / 0.5f * 3.14159f);
        else trick_ = 0;
        break;
      case 4:   // digital glitch
        if (ph < 0.22f) glitch = 1;
        else trick_ = 0;
        break;
    }
    if (!trick_) nextTrick_ = now + (uint32_t)rndf(7000, 16000);
  }

  // per-emotion motion of the whole face
  const float ts = now / 1000.0f;
  switch (animOptions.motion ? target_ : Emotion::Neutral) {
    case Emotion::Laugh:   jy += -fabsf(sinf(ts * 11)) * 5; break;                     // bouncing with laughter
    case Emotion::Excited: jy += -fabsf(sinf(ts * 7)) * 8; break;                      // hopping
    case Emotion::Scared:  jx += sinf(ts * 70) * 1.6f; jy += cosf(ts * 53) * 1.0f; break;   // trembling
    case Emotion::Angry:   if (now - changeAt_ < 600) jx += sinf(ts * 60) * 3 * (1 - (now - changeAt_) / 600.0f); break;
    case Emotion::Dizzy:   jx += sinf(ts * 2.6f) * 9; jy += sinf(ts * 5.2f) * 2; break;  // swaying
    case Emotion::Crying:  jy += sinf(ts * 9) * 1.2f; break;                          // sobbing
    case Emotion::Sad:     jy += 3; break;
    default: break;
  }

  frame_.p = p;
  frame_.jx = jx;
  frame_.jy = jy;
  frame_.glitch = glitch;
  frame_.glitchSeed = rnd();
  frame_.lookX = lookX_;
  frame_.lookY = lookY_;
  frame_.breath = sinf(now * 6.2832f / 4200.0f) * 1.5f;
  frame_.talk = talk_;
  frame_.mic = mic_;
  frame_.emo = target_;
  frame_.t = now;
  frame_.sinceChange = now - changeAt_;
  {  // quick pop on every change of expression
    float ph = (now - changeAt_) / 260.0f;
    frame_.pop = ph < 1 ? 1 + 0.07f * sinf(ph * 3.14159f) : 1;
  }
}
