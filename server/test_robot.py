"""Pretend to be the robot: speak a question (edge-tts), stream it to server.py exactly like the
ESP32 does, print what comes back and save the reply audio as WAV.

    .venv/bin/python test_robot.py "Merhaba, nasılsın?"
    .venv/bin/python test_robot.py --wav soru.wav
    .venv/bin/python test_robot.py --handsfree "DeskBot, bugün nasılsın?"   # always-listening mode
"""
import argparse
import asyncio
import json
import time
import wave

import edge_tts
import miniaudio
import websockets

RATE = 16000


async def question_pcm(text: str) -> bytes:
    mp3 = bytearray()
    async for c in edge_tts.Communicate(text, "tr-TR-AhmetNeural").stream():
        if c["type"] == "audio":
            mp3 += c["data"]
    snd = miniaudio.decode(bytes(mp3), output_format=miniaudio.SampleFormat.SIGNED16, nchannels=1, sample_rate=RATE)
    return snd.samples.tobytes()


def wav_pcm(path: str) -> bytes:
    snd = miniaudio.decode_file(path, output_format=miniaudio.SampleFormat.SIGNED16, nchannels=1, sample_rate=RATE)
    return snd.samples.tobytes()


async def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("text", nargs="?", default="Merhaba! Sen kimsin ve neler yapabilirsin?")
    ap.add_argument("--wav")
    ap.add_argument("--url", default="ws://127.0.0.1:8765")
    ap.add_argument("--out", default="cevap.wav")
    ap.add_argument("--token", default="", help="DESKBOT_TOKEN of the server")
    ap.add_argument("--name", default="DeskBot", help="robot name sent in hello (the wake word)")
    ap.add_argument("--lang", default="tr", help="tr | en")
    ap.add_argument("--handsfree", action="store_true", help="stream like HANDS_FREE: noise, speech, noise")
    a = ap.parse_args()

    pcm = wav_pcm(a.wav) if a.wav else await question_pcm(a.text)
    headers = {"Authorization": f"Bearer {a.token}"} if a.token else None
    async with websockets.connect(a.url, additional_headers=headers, max_size=None) as ws:
        await ws.send(json.dumps({"type": "hello", "device": "test_robot", "name": a.name, "lang": a.lang}))
        if a.handsfree:
            import numpy as np
            hiss = (np.random.default_rng(0).normal(0, 40, RATE * 2)).astype(np.int16).tobytes()
            stream = hiss[:RATE] + pcm + hiss       # 0.5 s room noise, the sentence, 1 s room noise
            await ws.send(json.dumps({"type": "listen", "on": True}))
            for i in range(0, len(stream), 1280):
                await ws.send(stream[i:i + 1280])
                await asyncio.sleep(0.04)
            t0 = time.monotonic() - len(hiss) / 2 / RATE   # speech ended ~1 s ago
        else:
            await ws.send(json.dumps({"type": "start", "rate": RATE}))
            for i in range(0, len(pcm), 1280):          # 40 ms chunks in real time, like push-to-talk
                await ws.send(pcm[i:i + 1280])
                await asyncio.sleep(0.04)
            t0 = time.monotonic()
            await ws.send(json.dumps({"type": "end"}))

        reply = bytearray()
        played = 0.0
        cap = 32 * 1024
        while True:
            msg = await asyncio.wait_for(ws.recv(), 60)
            if isinstance(msg, bytes):
                if not reply:
                    print(f"[{time.monotonic() - t0:5.1f}s] first audio bytes  <-- robot starts talking here")
                reply += msg
                continue
            m = json.loads(msg)
            print(f"[{time.monotonic() - t0:5.1f}s] {m}")
            if m["type"] == "audio_start":
                # emulate the robot's playback buffer reports
                async def report():
                    nonlocal played
                    start = time.monotonic()
                    while True:
                        played = (time.monotonic() - start) * RATE * 2
                        free = max(0, cap - (len(reply) - played))
                        await ws.send(json.dumps({"type": "buf", "free": int(free)}))
                        await asyncio.sleep(0.1)
                rep = asyncio.create_task(report())
            if m["type"] in ("audio_end", "error", "ignored"):
                break
        if "rep" in locals():
            rep.cancel()
    if reply:
        with wave.open(a.out, "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
            w.writeframes(bytes(reply))
        print(f"reply audio: {len(reply) / 2 / RATE:.1f} s -> {a.out}")


asyncio.run(main())
