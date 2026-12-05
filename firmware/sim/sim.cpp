// PC simulator: renders DeskBot screens with the exact firmware drawing code
// and dumps raw RGB frames (converted to PNG/GIF by sim/shots.py).
//
//   ./build.sh && ./deskbot_sim out_dir
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <stdio.h>
#include <string>
#include <math.h>
#include "../deskbot/anim.h"
#include "../deskbot/face_render.h"

static std::string g_out;

static void dump(LGFX_Sprite& s, const std::string& name) {
  std::string path = g_out + "/" + name + ".rgb";
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) { perror(path.c_str()); return; }
  for (int y = 0; y < ui::H; y++)
    for (int x = 0; x < ui::W; x++) {
      auto c = s.readPixelRGB(x, y);
      uint8_t px[3] = {c.R8(), c.G8(), c.B8()};
      fwrite(px, 1, 3, f);
    }
  fclose(f);
  printf("%s\n", name.c_str());
}

// advance the animator in 20 ms steps (like the firmware's 50 fps loop)
static void run(FaceAnimator& a, uint32_t& t, uint32_t ms) {
  for (uint32_t end = t + ms; t < end; t += 20) a.update(t);
  a.update(t);
}

int main(int argc, char** argv) {
  g_out = argc > 1 ? argv[1] : ".";
  LGFX_Sprite s;
  s.setColorDepth(16);
  if (!s.createSprite(ui::W, ui::H)) { fprintf(stderr, "sprite alloc failed\n"); return 1; }
  ui::begin(s);

  ui::Status st;
  st.wifi = true; st.rssiBars = 3; st.server = true; st.battery = 78;
  ui::Overlay none;

  // --- system screens -------------------------------------------------
  ui::drawBoot(s, 500, 0.6f);                         dump(s, "01_acilis");
  ui::drawWifiSetup(s, 0, ui::SetupInfo{});           dump(s, "02_wifi_kurulum");
  ui::drawWifiConnecting(s, 900, "EvAgi_5G");          dump(s, "03_wifi_baglaniyor");
  ui::drawServerSearch(s, 300);                       dump(s, "04_sunucu_araniyor");
  ui::drawError(s, 0, "Sunucuya ulaşılamadı", "Mac'in açık ve aynı Wi-Fi ağında olduğundan emin ol.");
  dump(s, "05_hata");

  // --- every emotion ----------------------------------------------------
  const char* tr[] = {"normal", "mutlu", "kahkaha", "uzgun", "kizgin", "saskin",
                      "asik", "uykulu", "dusunuyor", "dinliyor", "kafasi_karisik", "goz_kirpma",
                      "korkmus", "heyecanli", "basi_donmus", "sinsi", "utangac", "agliyor", "sikilmis", "bayilmis"};
  for (int e = 0; e < (int)Emotion::COUNT; e++) {
    FaceAnimator a(42);
    uint32_t t = 0;
    a.setEmotion((Emotion)e);
    if ((Emotion)e == Emotion::Listening) a.setMicLevel(0.7f);
    run(a, t, 700);           // past blend, before the first blink
    s.fillScreen(0);
    ui::drawFace(s, a.frame(), none);
    ui::drawStatusBar(s, st);
    char name[64];
    snprintf(name, sizeof(name), "1%02d_%s", e, tr[e]);
    dump(s, name);
  }

  // --- conversation flow --------------------------------------------------
  {
    FaceAnimator a(7);
    uint32_t t = 0;
    ui::Overlay ov;
    a.setEmotion(Emotion::Listening);
    a.setMicLevel(0.9f);
    ov.recording = true;
    run(a, t, 600);
    ui::drawFace(s, a.frame(), ov); ui::drawStatusBar(s, st); dump(s, "20_akis_1_dinliyor");

    ov = ui::Overlay{};
    ov.caption = "Bugün hava nasıl olacak?";
    a.setMicLevel(0);
    a.setEmotion(Emotion::Thinking);
    run(a, t, 600);
    ui::drawFace(s, a.frame(), ov); ui::drawStatusBar(s, st); dump(s, "21_akis_2_dusunuyor");

    ov.caption = "İstanbul'da güneşli ve 18 derece görünüyor, şemsiyeye gerek yok!";
    a.setEmotion(Emotion::Happy);
    a.setTalkLevel(0.75f);
    ov.captionProgress = 0.1f;
    run(a, t, 600);
    ui::drawFace(s, a.frame(), ov); ui::drawStatusBar(s, st); dump(s, "22_akis_3_konusuyor");
  }

  // --- animation frames (GIFs) ------------------------------------------------
  {  // idle: blinking + looking around
    FaceAnimator a(99);
    uint32_t t = 0;
    for (int i = 0; i < 200; i++) {     // 16 s at 12.5 fps: blinks, glances and idle tricks
      run(a, t, 80);
      ui::drawFace(s, a.frame(), none); ui::drawStatusBar(s, st);
      char n[48]; snprintf(n, sizeof(n), "anim_bosta_%03d", i); dump(s, n);
    }
  }
  {  // talking with a synthetic speech envelope
    FaceAnimator a(5);
    uint32_t t = 0;
    ui::Overlay ov;
    ov.caption = "Merhaba! Ben DeskBot, masandaki küçük arkadaşın.";
    a.setEmotion(Emotion::Happy);
    for (int i = 0; i < 75; i++) {
      float env = fabsf(sinf(i * 0.55f)) * (0.55f + 0.45f * sinf(i * 0.13f + 1));
      a.setTalkLevel((i % 19) < 3 ? 0 : env);
      ov.captionProgress = i / 75.0f;
      run(a, t, 40);
      ui::drawFace(s, a.frame(), ov); ui::drawStatusBar(s, st);
      char n[48]; snprintf(n, sizeof(n), "anim_konusma_%03d", i); dump(s, n);
    }
  }
  {  // cycling through emotions (shows the blend)
    FaceAnimator a(3);
    uint32_t t = 0;
    const Emotion seq[] = {Emotion::Neutral, Emotion::Happy, Emotion::Excited, Emotion::Surprised, Emotion::Love,
                           Emotion::Shy, Emotion::Sad, Emotion::Crying, Emotion::Angry, Emotion::Scared,
                           Emotion::Laugh, Emotion::Dizzy, Emotion::Smug, Emotion::Bored, Emotion::Sleepy,
                           Emotion::Dead, Emotion::Wink};
    int k = 0;
    for (auto e : seq) {
      a.setEmotion(e);
      for (int i = 0; i < 22; i++) {
        run(a, t, 40);
        ui::drawFace(s, a.frame(), none); ui::drawStatusBar(s, st);
        char n[48]; snprintf(n, sizeof(n), "anim_duygular_%03d", k++); dump(s, n);
      }
    }
  }
  return 0;
}
