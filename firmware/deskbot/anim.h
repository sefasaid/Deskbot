// DeskBot face animation state (platform-independent: used by the firmware and the PC simulator).
#pragma once
#include <stdint.h>

enum class Emotion : uint8_t {
  Neutral, Happy, Laugh, Sad, Angry, Surprised, Love, Sleepy, Thinking, Listening, Confused, Wink,
  Scared, Excited, Dizzy, Smug, Shy, Crying, Bored, Dead, COUNT
};

const char* emotionId(Emotion e);          // "happy" ...
Emotion emotionFromId(const char* id);     // unknown -> Neutral

struct FaceParams;
// Built-in expression for an emotion (ignores custom packs and colour).
FaceParams defaultPreset(Emotion e);
// Face packs (made in the web designer): replace single expressions. Applies on the next change.
void setCustomPreset(Emotion e, const FaceParams& p);
void clearCustomPresets();
bool hasCustomPreset(Emotion e);
void setFaceColor(uint32_t rgb);           // 0xRRGGBB for every expression; 0 = each preset's own

struct AnimOptions {
  bool idleTricks = true;   // glance, squint, hop, glitch while idle
  bool motion = true;       // whole-face bounce / tremble / sway per emotion
};
extern AnimOptions animOptions;

enum class EyeKind : uint8_t { Normal, Heart, Chevron, ClosedArc, ClosedLine, Caret, Star, Spiral, Cross };  // Caret = ^

struct EyeShape {
  float w, h, r;        // size (px) and corner radius
  float lid;            // 0..1 portion covered from the top
  float lidAngle;       // degrees; + = inner corner lower (angry), - = outer corner lower (sad)
  float squint;         // 0..1 bottom cut with a curve (happy ^ look)
  float dy;             // vertical offset
  EyeKind kind;
  float brow;           // 0..1 brow line above the eye, tilted by lidAngle
};

struct FaceParams {
  EyeShape eye[2];      // 0 = left (screen), 1 = right
  float mouthW, mouthCurve, mouthOpen, mouthRound, mouthX;
  float mouthTilt;      // -1..1 lifts the right (+) or left (-) corner: a smirk
  uint32_t eyeColor;    // 0xRRGGBB
  float blush;          // 0..1
  float sweat;          // 0..1 sweat drop beside the left eye
  float mouthWave;      // 0..1 wobbly mouth line (dizzy, shy)
  float tears;          // 0..1 tears running down (crying)
};

struct FaceFrame {
  FaceParams p;         // blended, with blink/look applied
  float lookX, lookY;   // px
  float breath;         // px
  float talk;           // 0..1 smoothed speaking level
  float mic;            // 0..1 smoothed microphone level
  Emotion emo;
  uint32_t t;           // ms, for extras animation
  uint32_t sinceChange; // ms since emotion changed
  float pop;            // >1 for a moment after an emotion change (squash and stretch)
  float jx, jy;         // whole-face motion: bounce, tremble, sway (px)
  float glitch;         // 0..1 short digital glitch on the screen
  uint32_t glitchSeed;
};

class FaceAnimator {
 public:
  explicit FaceAnimator(uint32_t seed = 1234567);
  // holdMs > 0: return to Neutral after that many ms
  void setEmotion(Emotion e, uint32_t holdMs = 0);
  Emotion emotion() const { return target_; }
  void setTalkLevel(float v) { talkIn_ = v; }
  void setMicLevel(float v) { micIn_ = v; }
  void lookAt(float x, float y, uint32_t holdMs);   // force gaze for a while
  void update(uint32_t nowMs);
  const FaceFrame& frame() const { return frame_; }

 private:
  uint32_t rnd();
  float rndf(float a, float b);

  uint32_t seed_;
  Emotion target_ = Emotion::Neutral, prev_ = Emotion::Neutral;
  uint32_t changeAt_ = 0, holdUntil_ = 0, lastT_ = 0;
  bool first_ = true;
  // blink
  uint32_t nextBlink_ = 1500, blinkStart_ = 0; bool blinking_ = false; bool doubleBlink_ = false;
  // gaze
  float lookX_ = 0, lookY_ = 0, lookTX_ = 0, lookTY_ = 0; uint32_t nextSaccade_ = 1200, forcedLookUntil_ = 0;
  float talkIn_ = 0, micIn_ = 0, talk_ = 0, mic_ = 0;
  // idle tricks (only while neutral and quiet)
  uint32_t nextTrick_ = 9000, trickStart_ = 0; uint8_t trick_ = 0;
  float prevLookX_ = 0;
  FaceFrame frame_{};
};
