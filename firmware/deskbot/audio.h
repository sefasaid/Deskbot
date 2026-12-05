// Full-duplex I2S: INMP441 microphone in, MAX98357A amplifier out (16 kHz mono PCM16 on the API side).
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace audio {

bool begin();

// --- microphone ---
void startRecording();                 // clears the mic buffer and starts capturing
void stopRecording();
bool isRecording();
size_t readMic(uint8_t* dst, size_t maxBytes);   // PCM16LE mono, call from loop()
float micLevel();                      // 0..1

// --- speaker ---
void playBegin(uint32_t totalBytes);   // totalBytes 0 = unknown
size_t playWrite(const uint8_t* pcm, size_t bytes);   // returns bytes accepted
void playEnd();                        // no more data will come; playback drains
void playStop();                       // flush immediately
bool isPlaying();                      // true while data is queued or draining
float playProgress();                  // 0..1 (by bytes played)
uint32_t playedBytes();                // since playBegin
uint32_t writtenBytes();               // accepted since playBegin
float talkLevel();                     // 0..1 envelope of what is being played
size_t playFree();

void beep(uint16_t freq, uint16_t ms); // short UI tone (queued)
void setVolume(float v);               // 0..1
float volume();

}  // namespace audio
