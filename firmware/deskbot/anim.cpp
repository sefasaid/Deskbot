#include "anim.h"
#include <math.h>
#include <string.h>

namespace {
constexpr uint32_t CYAN = 0x40D0FF, PINK = 0xFF5C9A, RED = 0xFF5A44, BLUE = 0x6FB8FF;
constexpr uint32_t BLEND_MS = 220;

const char* const kIds[] = {"neutral", "happy", "laugh", "sad", "angry", "surprised",
                            "love", "sleepy", "thinking", "listening", "confused", "wink"};

EyeShape eye(float w, float h, float r, float lid = 0, float ang = 0, float sq = 0, float dy = 0,
             EyeKind k = EyeKind::Normal) {
  return EyeShape{w, h, r, lid, ang, sq, dy, k};
}

FaceParams preset(Emotion e) {
  const EyeShape base = eye(46, 66, 20);
  FaceParams p{{base, base}, 26, 0.35f, 0, 0, 0, CYAN, 0};
  switch (e) {
    case Emotion::Neutral: break;
    case Emotion::Happy:
      p.eye[0] = p.eye[1] = eye(48, 64, 22, 0, 0, 0.42f, 2);
      p.mouthW = 40; p.mouthCurve = 1; p.mouthOpen = 0.35f; p.blush = 1; break;
    case Emotion::Laugh:
      p.eye[0] = p.eye[1] = eye(44, 44, 8, 0, 0, 0, 0, EyeKind::Chevron);
      p.mouthW = 48; p.mouthCurve = 1; p.mouthOpen = 0.85f; p.blush = 1; break;
    case Emotion::Sad:
      p.eye[0] = p.eye[1] = eye(44, 60, 20, 0.26f, -30, 0, 6);
      p.mouthW = 30; p.mouthCurve = -0.8f; p.eyeColor = BLUE; break;
    case Emotion::Angry:
      p.eye[0] = p.eye[1] = eye(46, 58, 16, 0.38f, 24, 0, 2);
      p.mouthW = 34; p.mouthCurve = -0.45f; p.eyeColor = RED; break;
    case Emotion::Surprised:
      p.eye[0] = p.eye[1] = eye(54, 72, 26, 0, 0, 0, -3);
      p.mouthW = 18; p.mouthRound = 1; p.mouthOpen = 0.7f; p.mouthCurve = 0; break;
    case Emotion::Love:
      p.eye[0] = p.eye[1] = eye(52, 52, 0, 0, 0, 0, 0, EyeKind::Heart);
      p.mouthW = 32; p.mouthCurve = 1; p.mouthOpen = 0.2f; p.eyeColor = PINK; p.blush = 1; break;
    case Emotion::Sleepy:
      p.eye[0] = p.eye[1] = eye(46, 60, 18, 0.62f, -6, 0, 6);
      p.mouthW = 16; p.mouthCurve = 0; p.mouthRound = 1; p.mouthOpen = 0.25f; break;
    case Emotion::Thinking:
      p.eye[0] = eye(44, 62, 20, 0.12f, 8);
      p.eye[1] = eye(44, 54, 20, 0.30f, -8);
      p.mouthW = 20; p.mouthCurve = -0.15f; p.mouthX = 14; break;
    case Emotion::Listening:
      p.eye[0] = p.eye[1] = eye(50, 72, 23, 0, 0, 0, -2);
      p.mouthW = 0; p.mouthCurve = 0; break;     // mouth replaced by sound bars
    case Emotion::Confused:
      p.eye[0] = eye(46, 66, 20, 0.05f, 10, 0, -2);
      p.eye[1] = eye(40, 46, 18, 0.25f, -14, 0, 6);
      p.mouthW = 24; p.mouthCurve = -0.3f; p.mouthX = -10; break;
    case Emotion::Wink:
      p.eye[0] = eye(48, 66, 22, 0, 0, 0.15f);
      p.eye[1] = eye(46, 40, 10, 0, 0, 0, 4, EyeKind::ClosedArc);
      p.mouthW = 36; p.mouthCurve = 1; p.mouthOpen = 0.15f; p.blush = 0.6f; break;
    default: break;
  }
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
                  t < 0.5f ? a.kind : b.kind};
}
FaceParams lerpFace(const FaceParams& a, const FaceParams& b, float t) {
  FaceParams o;
  for (int i = 0; i < 2; i++) o.eye[i] = lerpEye(a.eye[i], b.eye[i], t);
  o.mouthW = lerp(a.mouthW, b.mouthW, t);
  o.mouthCurve = lerp(a.mouthCurve, b.mouthCurve, t);
  o.mouthOpen = lerp(a.mouthOpen, b.mouthOpen, t);
  o.mouthRound = lerp(a.mouthRound, b.mouthRound, t);
  o.mouthX = lerp(a.mouthX, b.mouthX, t);
  o.eyeColor = lerpColor(a.eyeColor, b.eyeColor, t);
  o.blush = lerp(a.blush, b.blush, t);
  return o;
}
float easeInOut(float t) { return t < 0.5f ? 2 * t * t : 1 - powf(-2 * t + 2, 2) / 2; }
}  // namespace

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
}

void FaceAnimator::lookAt(float x, float y, uint32_t holdMs) {
  lookTX_ = x; lookTY_ = y; forcedLookUntil_ = lastT_ + holdMs;
}

void FaceAnimator::update(uint32_t now) {
  if (first_) { first_ = false; lastT_ = now; changeAt_ = now; nextBlink_ = now + 1500; nextSaccade_ = now + 1200; }
  float dt = (now - lastT_) / 1000.0f;
  if (dt > 0.2f) dt = 0.2f;
  lastT_ = now;

  if (holdUntil_ && now >= holdUntil_) { holdUntil_ = 0; setEmotion(Emotion::Neutral); }

  // emotion blend
  float bt = (now - changeAt_) / (float)BLEND_MS;
  bt = bt >= 1 ? 1 : easeInOut(bt);
  FaceParams p = lerpFace(preset(prev_), preset(target_), bt);

  // blink (eyes that are already special shapes don't blink)
  const bool canBlink = target_ != Emotion::Laugh && target_ != Emotion::Love;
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
    float nh = e.h * (1 - 0.9f * blink);
    e.dy += (e.h - nh) * 0.35f;
    e.h = nh;
    if (e.r > e.h / 2) e.r = e.h / 2;
  }

  // gaze
  if (target_ == Emotion::Thinking) { lookTX_ = 12; lookTY_ = -8; }
  else if (now < forcedLookUntil_) { /* keep forced target */ }
  else if (target_ == Emotion::Listening || target_ == Emotion::Sleepy) { lookTX_ = 0; lookTY_ = target_ == Emotion::Sleepy ? 4 : 0; }
  else if (now >= nextSaccade_) {
    nextSaccade_ = now + (uint32_t)rndf(1400, 4200);
    if (rnd() % 3 == 0) { lookTX_ = 0; lookTY_ = 0; }
    else { lookTX_ = rndf(-11, 11); lookTY_ = rndf(-6, 6); }
  }
  float k = 1 - expf(-dt * 14);
  lookX_ += (lookTX_ - lookX_) * k;
  lookY_ += (lookTY_ - lookY_) * k;

  // levels (fast attack, slow release)
  talk_ += (talkIn_ - talk_) * (talkIn_ > talk_ ? 1 - expf(-dt * 30) : 1 - expf(-dt * 10));
  mic_ += (micIn_ - mic_) * (micIn_ > mic_ ? 1 - expf(-dt * 30) : 1 - expf(-dt * 6));
  if (talk_ > 0.02f && p.mouthRound < 0.5f) {
    p.mouthOpen = fmaxf(p.mouthOpen, fminf(1, talk_ * 1.1f));
    if (p.mouthW < 30) p.mouthW = lerp(p.mouthW, 32, fminf(1, talk_ * 2));
    if (p.mouthCurve < 0.4f && target_ != Emotion::Sad && target_ != Emotion::Angry) p.mouthCurve = 0.4f;
  }

  frame_.p = p;
  frame_.lookX = lookX_;
  frame_.lookY = lookY_;
  frame_.breath = sinf(now * 6.2832f / 4200.0f) * 1.5f;
  frame_.talk = talk_;
  frame_.mic = mic_;
  frame_.emo = target_;
  frame_.t = now;
  frame_.sinceChange = now - changeAt_;
}
