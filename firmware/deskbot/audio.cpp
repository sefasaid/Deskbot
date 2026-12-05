#include "audio.h"
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include "driver/i2s_std.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "config.h"

static float g_volume = SPEAKER_VOLUME;   // changed from the settings page

namespace audio {
namespace {

constexpr size_t BLOCK = 320;                // frames per 20 ms at 16 kHz
constexpr size_t PLAY_RING = 256 * 1024;     // 8 s of PCM16 mono, in PSRAM (server is flow-controlled)
constexpr size_t MIC_RING = 64 * 1024;       // 2 s, in PSRAM

i2s_chan_handle_t tx_ = nullptr, rx_ = nullptr;

// single-producer / single-consumer byte ring
struct Ring {
  uint8_t* buf = nullptr;
  size_t cap = 0;
  volatile size_t head = 0, tail = 0;   // head: write, tail: read
  bool init(size_t n) {
    buf = (uint8_t*)heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);   // 8 MB PSRAM on the S3
    if (!buf) buf = (uint8_t*)malloc(n);
    cap = n;
    return buf != nullptr;
  }
  size_t used() const { return (head + cap - tail) % cap; }
  size_t space() const { return cap - 1 - used(); }
  void clear() { tail = head; }
  size_t write(const uint8_t* d, size_t n) {
    n &= ~(size_t)1;
    if (n > space()) n = space() & ~(size_t)1;
    for (size_t i = 0; i < n; i++) buf[(head + i) % cap] = d[i];
    head = (head + n) % cap;
    return n;
  }
  size_t read(uint8_t* d, size_t n) {
    n &= ~(size_t)1;
    size_t u = used() & ~(size_t)1;
    if (n > u) n = u;
    for (size_t i = 0; i < n; i++) d[i] = buf[(tail + i) % cap];
    tail = (tail + n) % cap;
    return n;
  }
};

Ring play_, mic_;
volatile bool recording_ = false, playOpen_ = false;
volatile uint32_t playTotal_ = 0, playDone_ = 0, written_ = 0;
volatile float micLvl_ = 0, talkLvl_ = 0;
volatile uint16_t beepFreq_ = 0, beepLeft_ = 0;  // frames
volatile bool flush_ = false;

float rmsLevel(const int16_t* s, size_t n) {
  if (!n) return 0;
  double acc = 0;
  for (size_t i = 0; i < n; i++) acc += (double)s[i] * s[i];
  float r = sqrtf(acc / n) / 32768.0f;
  // map ~-40 dBFS..-6 dBFS to 0..1
  float db = 20 * log10f(r + 1e-6f);
  float v = (db + 40) / 34;
  return v < 0 ? 0 : v > 1 ? 1 : v;
}

void task(void*) {
  static int32_t rxBuf[BLOCK * 2], txBuf[BLOCK * 2];
  static int16_t mono[BLOCK];
  uint32_t beepPhase = 0;
  for (;;) {
    // ---- capture (always running so the clock stays continuous) ----
    size_t got = 0;
    i2s_channel_read(rx_, rxBuf, sizeof(rxBuf), &got, portMAX_DELAY);
    size_t frames = got / 8;
    for (size_t i = 0; i < frames; i++) {
      int32_t v = rxBuf[i * 2] >> MIC_GAIN_SHIFT;   // left slot
      mono[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : (int16_t)v;
    }
    if (recording_) {
      micLvl_ = rmsLevel(mono, frames);
      mic_.write((const uint8_t*)mono, frames * 2);
    } else {
      micLvl_ = 0;
    }

    // ---- playback ----
    if (flush_) { play_.clear(); playDone_ = 0; flush_ = false; }
    size_t n = play_.read((uint8_t*)mono, BLOCK * 2) / 2;
    if (n) {
      playDone_ += n * 2;
      talkLvl_ = rmsLevel(mono, n);
    } else {
      talkLvl_ = 0;
    }
    for (size_t i = n; i < BLOCK; i++) mono[i] = 0;
    if (beepLeft_) {   // mix a soft sine tone
      size_t k = beepLeft_ < BLOCK ? beepLeft_ : BLOCK;
      for (size_t i = 0; i < k; i++, beepPhase++) {
        float env = (beepLeft_ - i) < 160 ? (beepLeft_ - i) / 160.0f : 1;
        mono[i] += (int16_t)(sinf(beepPhase * 6.2832f * beepFreq_ / AUDIO_RATE) * 5000 * env);
      }
      beepLeft_ -= k;
    }
    for (size_t i = 0; i < BLOCK; i++) {
      int32_t s = (int32_t)(mono[i] * g_volume);
      txBuf[i * 2] = txBuf[i * 2 + 1] = s << 16;
    }
    size_t wrote = 0;
    i2s_channel_write(tx_, txBuf, sizeof(txBuf), &wrote, portMAX_DELAY);
  }
}

}  // namespace

bool begin() {
  if (!play_.init(PLAY_RING) || !mic_.init(MIC_RING)) return false;
  i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  chan.auto_clear = true;
  chan.dma_desc_num = 6;
  chan.dma_frame_num = BLOCK;
  if (i2s_new_channel(&chan, &tx_, &rx_) != ESP_OK) return false;
  i2s_std_config_t cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_RATE),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {
          .mclk = I2S_GPIO_UNUSED,
          .bclk = (gpio_num_t)PIN_I2S_BCLK,
          .ws = (gpio_num_t)PIN_I2S_WS,
          .dout = (gpio_num_t)PIN_I2S_DOUT,
          .din = (gpio_num_t)PIN_I2S_DIN,
          .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
      },
  };
  if (i2s_channel_init_std_mode(tx_, &cfg) != ESP_OK) return false;
  if (i2s_channel_init_std_mode(rx_, &cfg) != ESP_OK) return false;
  i2s_channel_enable(tx_);
  i2s_channel_enable(rx_);
  // core 0 for audio; Arduino loop() (drawing + WebSocket) runs on core 1
  xTaskCreatePinnedToCore(task, "audio", 4096, nullptr, configMAX_PRIORITIES - 2, nullptr, 0);
  return true;
}

void startRecording() { mic_.clear(); recording_ = true; }
void stopRecording() { recording_ = false; }
bool isRecording() { return recording_; }
size_t readMic(uint8_t* dst, size_t maxBytes) { return mic_.read(dst, maxBytes); }
float micLevel() { return micLvl_; }

void playBegin(uint32_t totalBytes) {
  flush_ = true;
  for (int i = 0; flush_ && i < 50; i++) vTaskDelay(1);   // let the audio task drop old data (max ~50 ms)
  playTotal_ = totalBytes; written_ = 0; playOpen_ = true;
}
size_t playWrite(const uint8_t* pcm, size_t bytes) {
  size_t n = play_.write(pcm, bytes);
  written_ += n;
  return n;
}
uint32_t playedBytes() { return playDone_; }
uint32_t writtenBytes() { return written_; }
void playEnd() { playOpen_ = false; }
void playStop() { flush_ = true; playOpen_ = false; }
bool isPlaying() { return playOpen_ || play_.used() > 0; }
size_t playFree() { return play_.space(); }
float playProgress() {
  uint32_t total = playTotal_;
  if (!total) return 0;
  float p = (float)playDone_ / total;
  return p > 1 ? 1 : p;
}
float talkLevel() { return talkLvl_; }

void beep(uint16_t freq, uint16_t ms) { beepFreq_ = freq; beepLeft_ = (uint32_t)AUDIO_RATE * ms / 1000; }

void setVolume(float v) { g_volume = v < 0 ? 0 : v > 1 ? 1 : v; }
float volume() { return g_volume; }

}  // namespace audio
