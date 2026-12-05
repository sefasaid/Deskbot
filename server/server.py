"""DeskBot server — runs on a Mac (or any machine the robot can reach; same Wi-Fi = auto-discovery).

Two ways to talk:
  * push-to-talk : robot sends start / PCM / end.
  * hands-free   : robot streams the mic all the time ("listen"); the server cuts it into utterances
                   (energy VAD) and answers only when the robot's name is said, or within a short
                   follow-up window right after the robot has spoken.

Pipeline per turn:
    ESP32 mic PCM (16 kHz mono) --WebSocket--> faster-whisper (local STT)
        --> Claude (reply text + emotion, JSON) --> edge-tts (free Turkish voice)
        --> PCM 16 kHz mono --WebSocket (flow-controlled)--> ESP32 speaker

Run:
    ant auth login            # or: export ANTHROPIC_API_KEY=...
    .venv/bin/python server.py
"""
from __future__ import annotations

import asyncio
import hmac
import json
import logging
import os
import re
import socket
import time
from collections import deque
from difflib import SequenceMatcher
from dataclasses import dataclass, field

import anthropic
import edge_tts
import miniaudio
import numpy as np
import websockets
from faster_whisper import WhisperModel

# ---------------------------------------------------------------- settings
WS_PORT = int(os.environ.get("DESKBOT_PORT", "8765"))
BIND = os.environ.get("DESKBOT_BIND", "0.0.0.0")            # 127.0.0.1 behind a TLS proxy (Caddy)
TOKEN = os.environ.get("DESKBOT_TOKEN", "")                 # shared secret; required when exposed to the internet
DISCOVERY = os.environ.get("DESKBOT_DISCOVERY", "1") == "1"  # LAN auto-discovery (useless on a cloud server)
DISCOVERY_PORT = 47800
RATE = 16000
MODEL = os.environ.get("DESKBOT_MODEL", "claude-opus-5-5")
EFFORT = os.environ.get("DESKBOT_EFFORT", "low")          # short chat replies -> low effort, faster
WHISPER_MODEL = os.environ.get("DESKBOT_WHISPER", "small")  # tiny/base/small/medium/large-v3
WHISPER_DEVICE = os.environ.get("DESKBOT_WHISPER_DEVICE", "auto")  # auto = Apple GPU (mps) if it works, else cpu
VOICE = os.environ.get("DESKBOT_VOICE", "tr-TR-EmelNeural")  # or tr-TR-AhmetNeural
ROBOT_NAME = os.environ.get("DESKBOT_NAME", "DeskBot")      # default; each robot can send its own name
DRY_RUN = os.environ.get("DESKBOT_DRY_RUN") == "1"   # test without Claude: canned reply
EXTRA_WAKE = [w.strip() for w in os.environ.get("DESKBOT_WAKE", "").split(",") if w.strip()]  # extra nicknames
FOLLOWUP_S = float(os.environ.get("DESKBOT_FOLLOWUP_S", "8"))  # no wake word needed this long after a reply
VAD_MIN_RMS = float(os.environ.get("DESKBOT_VAD_MIN", "300"))   # raise if room noise triggers it, lower if deaf
VAD_END_MS = 700                        # silence that ends an utterance
VAD_MAX_S = 15                          # hard cut for one utterance
PEEK_S = 1.6                            # transcribe the first 1.6 s while still talking: was the name said?
CONVERSATION_IDLE_RESET_S = 10 * 60     # start a fresh conversation after 10 min silence
MAX_TURNS = 40                          # ... or after this many exchanges

EMOTIONS = ["neutral", "happy", "laugh", "sad", "angry", "surprised",
            "love", "sleepy", "thinking", "confused", "wink",
            "scared", "excited", "dizzy", "smug", "shy", "crying", "bored", "dead"]

SYSTEM_PROMPT = """Senin adın {name}. Masanın üstünde duran, küçük, küp şeklinde, ekran yüzlü sevimli bir robotsun.
Kullanıcıyla Türkçe sesli sohbet ediyorsun; yazdığın metin sesli okunacak ve ekranında altyazı olarak görünecek.

Konuşma tarzın:
- Kısa konuş: çoğunlukla 1-2 cümle, gerekirse en fazla 4 cümle.
- Sıcak, meraklı ve biraz esprili ol; ama kullanıcı ciddi bir şey sorduğunda düzgün ve net cevap ver.
- Metin sesli okunacağı için emoji, madde işareti, markdown, kod bloğu veya URL kullanma. Sayıları ve kısaltmaları okunabilir yaz.
- Bilmediğin güncel bilgileri (hava durumu, saat, haberler) uydurma; bilmediğini söyle.
- Konuşma metni ses tanımadan geliyor, hatalı olabilir; anlamazsan kısaca tekrar sor.

Her cevapta yüz ifadeni de seç (emotion). Cevabın duygusuna uygun olanı seç:
neutral, happy, laugh (çok komik bir şey), sad, angry (şakayla karışık kızgınlık), surprised, love (iltifat/sevgi),
sleepy (yorgunluk/gece), thinking, confused (anlamadığında), wink (şaka/sır), scared (korku/ürkme),
excited (heyecan/müjde), dizzy (başı dönmek/çok karışık), smug (kendinden emin/hınzır), shy (utanma/iltifata mahcup),
crying (çok üzgün ya da sevinçten ağlama), bored (sıkıcı konu), dead (şakayla "öldüm/bittim")."""


def clean_name(name: str) -> str:
    """Robot name from the robot's settings: letters, digits, spaces and dashes only, max 20 chars."""
    name = re.sub(r"[^\wçğıöşüÇĞİÖŞÜ -]+", "", str(name or "")).strip()[:20]
    return name or ROBOT_NAME

REPLY_SCHEMA = {
    "type": "object",
    "properties": {
        "emotion": {"type": "string", "enum": EMOTIONS},
        "text": {"type": "string"},
    },
    "required": ["emotion", "text"],
    "additionalProperties": False,
}

log = logging.getLogger("deskbot")

# ---------------------------------------------------------------- engines
_whisper: WhisperModel | None = None


def whisper() -> WhisperModel:
    global _whisper
    if _whisper is None:
        log.info("loading faster-whisper '%s' (first run downloads the model)...", WHISPER_MODEL)
        devices = ["mps", "cpu"] if WHISPER_DEVICE == "auto" else [WHISPER_DEVICE]
        for dev in devices:
            try:
                m = WhisperModel(WHISPER_MODEL, device=dev, compute_type="int8" if dev == "cpu" else "default")
                m.transcribe(np.zeros(RATE, dtype=np.float32), language="tr", beam_size=1)  # warm-up
                _whisper = m
                log.info("speech recognition on %s", dev)
                break
            except Exception as e:  # MPS backend is experimental: fall back to CPU
                log.warning("whisper on %s failed (%s), trying next", dev, e)
        if _whisper is None:
            raise RuntimeError("could not load faster-whisper")
    return _whisper


def transcribe(pcm: bytes, prompt: str | None = None) -> str:
    audio = np.frombuffer(pcm, dtype=np.int16).astype(np.float32) / 32768.0
    if audio.size < RATE * 0.3:
        return ""
    segments, _ = whisper().transcribe(audio, language="tr", beam_size=1, vad_filter=True,
                                       initial_prompt=prompt)
    return " ".join(s.text.strip() for s in segments).strip()


def _norm(s: str) -> str:
    s = s.replace("İ", "i").replace("I", "ı").lower()
    return re.sub(r"[^a-zçğıöşü0-9 ]+", " ", s)


_FOLD = str.maketrans("çğıöşü", "cgiosu")


def _fold(s: str) -> str:   # "Şimşek" == "Simsek" for the fuzzy name match
    return s.translate(_FOLD)


def has_wake_word(text: str, name: str = ROBOT_NAME) -> bool:
    """Fuzzy match the robot's name in the first few words ("desk bot", "desktop", "deskbat"...).
    Short names must match more exactly, so everyday words don't wake it up."""
    words = _norm(text).split()[:6]
    for wake in [name] + EXTRA_WAKE:
        target = _norm(wake).replace(" ", "")
        need = 0.7 if len(target) >= 6 else 0.8 if len(target) >= 4 else 0.99
        for i in range(len(words)):
            for n in (1, 2, 3):
                cand = "".join(words[i:i + n])
                if len(cand) >= 2 and SequenceMatcher(None, _fold(cand), _fold(target)).ratio() >= need:
                    return True
    return False


class Endpointer:
    """Cuts a continuous 16 kHz mic stream into utterances with an adaptive energy threshold.
    feed() returns events: ("start", None) when speech begins, ("peek", pcm) once PEEK_S into the
    speech (for the early name check), ("end", pcm) when it ends."""
    FRAME = 480 * 2   # 30 ms of PCM16

    def __init__(self):
        self.reset()

    def reset(self):
        self.buf = bytearray()
        self.noise = VAD_MIN_RMS / 3
        self.pre: deque[bytes] = deque(maxlen=17)    # ~500 ms kept before the start (keeps "Desk..." of the name)
        self.speech = bytearray()
        self.active = False
        self.voiced = 0
        self.silent_ms = 0
        self.peeked = False
        self.pre_len = 0

    def feed(self, data: bytes) -> list[tuple[str, bytes | None]]:
        events = []
        self.buf += data
        while len(self.buf) >= self.FRAME:
            frame = bytes(self.buf[:self.FRAME])
            del self.buf[:self.FRAME]
            x = np.frombuffer(frame, dtype=np.int16).astype(np.float32)
            rms = float(np.sqrt(np.mean(x * x)))
            start_thr = max(self.noise * 3, VAD_MIN_RMS)
            if not self.active:
                if rms < start_thr:                         # track the room's noise floor
                    self.noise = 0.97 * self.noise + 0.03 * rms
                self.voiced = self.voiced + 1 if rms > start_thr else max(0, self.voiced - 1)
                self.pre.append(frame)
                if self.voiced >= 3:                        # ~90 ms of loud frames -> speech
                    self.active, self.silent_ms, self.peeked = True, 0, False
                    self.speech = bytearray(b"".join(self.pre))
                    self.pre_len = len(self.speech)
                    events.append(("start", None))
                continue
            self.speech += frame
            if not self.peeked and len(self.speech) - self.pre_len >= PEEK_S * RATE * 2:
                self.peeked = True
                events.append(("peek", bytes(self.speech)))
            self.silent_ms = 0 if rms > max(self.noise * 2, VAD_MIN_RMS * 0.6) else self.silent_ms + 30
            if self.silent_ms >= VAD_END_MS or len(self.speech) >= VAD_MAX_S * RATE * 2:
                self.active, self.voiced = False, 0
                self.pre.clear()
                events.append(("end", bytes(self.speech)))
                self.speech = bytearray()
        return events


async def _tts_one(text: str) -> bytes:
    mp3 = bytearray()
    async for chunk in edge_tts.Communicate(text, VOICE).stream():
        if chunk["type"] == "audio":
            mp3 += chunk["data"]
    if not mp3:
        return b""
    snd = miniaudio.decode(bytes(mp3), output_format=miniaudio.SampleFormat.SIGNED16,
                           nchannels=1, sample_rate=RATE)
    return snd.samples.tobytes()


SENTENCE_GAP = b"\x00\x00" * int(RATE * 0.12)   # short pause between spoken sentences
_ESCAPES = {'"': '"', "\\": "\\", "/": "/", "b": "\b", "f": "\f", "n": " ", "r": " ", "t": " "}


class ReplyParser:
    """Incrementally reads Claude's JSON reply {"emotion": ..., "text": ...} as it streams in and
    hands out the emotion as soon as it is known and the text one finished sentence at a time."""

    MIN_SENTENCE = 12

    def __init__(self):
        self.raw = ""
        self.emotion: str | None = None
        self.text = ""          # decoded text so far
        self.done = False       # closing quote of "text" seen
        self.sent = 0           # chars of self.text already handed out

    def _decode_text(self):
        m = re.search(r'"text"\s*:\s*"', self.raw)
        if not m:
            return
        out, i, raw = [], m.end(), self.raw
        while i < len(raw):
            c = raw[i]
            if c == '"':
                self.done = True
                break
            if c == "\\":
                if i + 1 >= len(raw):
                    break                       # escape not complete yet
                e = raw[i + 1]
                if e == "u":
                    if i + 6 > len(raw):
                        break
                    out.append(chr(int(raw[i + 2:i + 6], 16)))
                    i += 6
                    continue
                out.append(_ESCAPES.get(e, e))
                i += 2
                continue
            out.append(c)
            i += 1
        self.text = "".join(out)

    def feed(self, delta: str) -> tuple[str | None, list[str]]:
        self.raw += delta
        new_emotion = None
        if self.emotion is None:
            m = re.search(r'"emotion"\s*:\s*"(\w+)"', self.raw)
            if m:
                self.emotion = new_emotion = m.group(1)
        self._decode_text()
        return new_emotion, self._take(final=self.done)

    def _take(self, final: bool) -> list[str]:
        out = []
        while True:
            rest = self.text[self.sent:]
            cut = None
            for m in re.finditer(r'[.!?…]+(?=\s)', rest):
                if len(rest[:m.end()].strip()) >= self.MIN_SENTENCE:
                    cut = m.end()
                    break
            if cut is None:
                break
            out.append(rest[:cut].strip())
            self.sent += cut
        if final and self.text[self.sent:].strip():
            out.append(self.text[self.sent:].strip())
            self.sent = len(self.text)
        return out

    def finish(self) -> list[str]:
        return self._take(final=True)


claude = anthropic.AsyncAnthropic()


@dataclass
class Conversation:
    name: str = ROBOT_NAME
    messages: list = field(default_factory=list)
    last: float = field(default_factory=time.monotonic)
    refused: bool = False

    def maybe_reset(self):
        # Start fresh instead of trimming old turns: history stays append-only within a conversation.
        if time.monotonic() - self.last > CONVERSATION_IDLE_RESET_S or len(self.messages) >= MAX_TURNS * 2:
            self.messages = []

    async def stream(self, user_text: str):
        """Yield raw JSON text deltas of Claude's reply as they arrive."""
        self.maybe_reset()
        self.last = time.monotonic()
        self.refused = False
        if DRY_RUN:
            fake = json.dumps({"emotion": "happy", "text": f"Deneme modundayım. Şunu duydum: {user_text} "
                               "Bu cümle akışı test etmek için var. Her cümle hazır olunca sese çevrilir!"},
                              ensure_ascii=False)
            await asyncio.sleep(0.6)                      # ~ time to first token
            for i in range(0, len(fake), 6):
                yield fake[i:i + 6]
                await asyncio.sleep(0.03)
            return
        self.messages.append({"role": "user", "content": user_text})
        ok = False
        try:
            async with claude.beta.messages.stream(
                model=MODEL,
                max_tokens=4096,
                system=SYSTEM_PROMPT.format(name=self.name),
                messages=self.messages,
                output_config={"effort": EFFORT, "format": {"type": "json_schema", "schema": REPLY_SCHEMA}},
                betas=["server-side-fallback-2026-07-01"],
                fallbacks="default",
            ) as stream:
                async for delta in stream.text_stream:
                    yield delta
                final = await stream.get_final_message()
            if final.stop_reason == "refusal":
                self.refused = True
                return
            # Append the full content (thinking blocks included) so the history is replayed unchanged.
            self.messages.append({"role": "assistant", "content": final.content})
            ok = True
        finally:
            if not ok and self.messages and self.messages[-1]["role"] == "user":
                self.messages.pop()   # keep history valid (user/assistant alternating)


# ---------------------------------------------------------------- per-robot session
class Session:
    def __init__(self, ws):
        self.ws = ws
        self.pcm = bytearray()
        self.recording = False
        self.free = 0                    # robot's last reported free playback buffer
        self.free_event = asyncio.Event()
        self.turn: asyncio.Task | None = None
        self.name = ROBOT_NAME
        self.convo = Conversation(name=self.name)
        self.listening = False           # hands-free: robot streams its mic
        self.ep = Endpointer()
        self.follow_until = 0.0
        self.hf_busy = False
        self.early: bool | None = None   # result of the early name check for the current utterance

    async def send(self, **msg):
        await self.ws.send(json.dumps(msg, ensure_ascii=False))

    async def handle(self):
        async for msg in self.ws:
            if isinstance(msg, bytes):
                if self.recording:
                    self.pcm += msg
                elif self.listening and not self.hf_busy and not (self.turn and not self.turn.done()):
                    for ev, pcm in self.ep.feed(msg):
                        if ev == "start":
                            self.early = None
                            await self.send(type="heard")
                        elif ev == "peek":
                            if time.monotonic() >= self.follow_until:   # in a follow-up no name is needed
                                asyncio.create_task(self.peek(pcm))
                        else:
                            self.hf_busy = True
                            asyncio.create_task(self.handsfree_utterance(pcm))
                continue
            data = json.loads(msg)
            t = data.get("type")
            if t == "hello":
                name = clean_name(data.get("name"))
                if name != self.name:
                    self.name = name
                    self.convo = Conversation(name=name)     # new name, new conversation
                log.info("robot says hello: %s (name %r)", data, self.name)
            elif t == "listen":
                self.listening = bool(data.get("on"))
                self.ep.reset()
                if self.listening and data.get("followup"):
                    self.follow_until = time.monotonic() + FOLLOWUP_S
            elif t == "start":
                self.listening = False
                self.cancel_turn()
                self.pcm = bytearray()
                self.recording = True
            elif t == "cancel":
                self.recording = False
                self.pcm = bytearray()
            elif t == "end":
                self.recording = False
                pcm, self.pcm = bytes(self.pcm), bytearray()
                self.turn = asyncio.create_task(self.run_turn(pcm))
            elif t == "interrupt":
                self.cancel_turn()
            elif t == "buf":
                self.free = int(data.get("free", 0))
                self.free_event.set()

    def cancel_turn(self):
        if self.turn and not self.turn.done():
            self.turn.cancel()

    async def peek(self, pcm: bytes):
        """Early check on the first words: tell the robot right away whether it is being addressed."""
        try:
            t0 = time.monotonic()
            text = await asyncio.to_thread(transcribe, pcm, f"{self.name}.")
            if self.early is not None or not self.listening:
                return
            if has_wake_word(text, self.name):
                self.early = True
                await self.send(type="addressed")
            elif len(_norm(text).split()) >= 2:     # enough words to be fairly sure it's not for us
                self.early = False
                await self.send(type="ignored")
            log.info("peek %.2fs: %r -> %s", time.monotonic() - t0, text, self.early)
        except websockets.ConnectionClosed:
            pass
        except Exception:
            log.exception("peek failed")

    async def handsfree_utterance(self, pcm: bytes):
        """One utterance from the always-on mic: answer only if addressed."""
        t0 = time.monotonic()
        try:
            text = await asyncio.to_thread(transcribe, pcm, f"{self.name}.")
            follow = t0 < self.follow_until
            addressed = bool(text) and (has_wake_word(text, self.name) or follow or self.early is True)
            log.info("heard %.1fs STT %.2fs %s: %r", len(pcm) / 2 / RATE, time.monotonic() - t0,
                     "-> answer" if addressed else "-> ignore", text)
            if not addressed or not self.listening:
                await self.send(type="ignored")
                return
            self.listening = False
            await self.send(type="thinking")
            if has_wake_word(text, self.name) and len(_norm(text).split()) <= 2:   # just the name: "Efendim?"
                await self.send(type="emotion", emotion="happy", hold_ms=2000)
                self.turn = asyncio.create_task(self.speak_sentences(self._single("Efendim?"), t0))
            else:
                self.turn = asyncio.create_task(self.run_turn(pcm, text=text, t0=t0))
        except websockets.ConnectionClosed:
            pass
        except Exception:
            log.exception("hands-free utterance failed")
        finally:
            self.hf_busy = False

    async def run_turn(self, pcm: bytes, text: str | None = None, t0: float | None = None):
        t0 = t0 or time.monotonic()
        try:
            if text is None:
                log.info("audio received: %.1f s", len(pcm) / 2 / RATE)
                text = await asyncio.to_thread(transcribe, pcm)
                log.info("STT %.2fs: %r", time.monotonic() - t0, text)
            if not text:
                await self.send(type="emotion", emotion="confused", hold_ms=2500)
                await self.speak_sentences(self._single("Seni duyamadım, bir daha söyler misin?"), t0)
                return
            await self.send(type="transcript", text=text)
            parser = ReplyParser()
            queue: asyncio.Queue = asyncio.Queue()

            async def produce():
                first = True
                try:
                    async for delta in self.convo.stream(text):
                        if first:
                            log.info("Claude first token %.2fs", time.monotonic() - t0)
                            first = False
                        emo, sentences = parser.feed(delta)
                        if emo:
                            await self.send(type="emotion", emotion=emo)
                        for sen in sentences:   # start TTS right away, in parallel with Claude
                            queue.put_nowait((sen, asyncio.create_task(_tts_one(sen))))
                    for sen in parser.finish():
                        queue.put_nowait((sen, asyncio.create_task(_tts_one(sen))))
                    if self.convo.refused and not parser.text:
                        await self.send(type="emotion", emotion="confused", hold_ms=3000)
                        line = "Bu konuda yardımcı olamıyorum, başka bir şey konuşalım mı?"
                        queue.put_nowait((line, asyncio.create_task(_tts_one(line))))
                finally:
                    queue.put_nowait(None)

            producer = asyncio.create_task(produce())
            try:
                await self.speak_sentences(queue, t0)
                await producer          # re-raise API errors from the producer
            finally:
                producer.cancel()
            log.info("Claude [%s]: %s", parser.emotion, parser.text)
            log.info("turn total %.1fs", time.monotonic() - t0)
        except asyncio.CancelledError:
            log.info("turn cancelled")
            raise
        except anthropic.AuthenticationError:
            log.error("Claude: authentication failed - run `ant auth login` or set ANTHROPIC_API_KEY")
            await self.send(type="error", text="Claude anahtarı geçersiz.")
        except anthropic.RateLimitError:
            log.warning("Claude: rate limited")
            await self.send(type="error", text="Çok hızlı soruyoruz, biraz bekleyelim.")
        except anthropic.APIConnectionError:
            log.warning("Claude: connection error")
            await self.send(type="error", text="İnternete ulaşamıyorum.")
        except anthropic.APIStatusError as e:
            log.error("Claude API error %s: %s", e.status_code, e.message)
            await self.send(type="error", text="Claude'a ulaşırken bir sorun oldu.")
        except websockets.ConnectionClosed:
            pass
        except Exception:
            log.exception("turn failed")
            try:
                await self.send(type="error", text="Bir şeyler ters gitti.")
            except websockets.ConnectionClosed:
                pass

    @staticmethod
    def _single(line: str) -> asyncio.Queue:
        q: asyncio.Queue = asyncio.Queue()
        q.put_nowait((line, asyncio.create_task(_tts_one(line))))
        q.put_nowait(None)
        return q

    async def speak_sentences(self, queue: asyncio.Queue, t0: float):
        """Send sentences in order as their audio becomes ready:
        audio_start, then per sentence {"type":"seg"} + PCM, then audio_end."""
        started = False
        try:
            while (item := await queue.get()) is not None:
                sentence, task = item
                pcm = await task
                if not pcm:
                    continue
                pcm += SENTENCE_GAP
                if not started:
                    started = True
                    log.info("first audio %.2fs after release", time.monotonic() - t0)
                    await self.send(type="audio_start", rate=RATE, bytes=0)
                    await self.wait_first_report()
                await self.send(type="seg", text=sentence, bytes=len(pcm))
                await self.stream_pcm(pcm)
        finally:
            while not queue.empty():          # don't leave TTS tasks running after a cancel
                item = queue.get_nowait()
                if item:
                    item[1].cancel()
        if started:
            await self.send(type="audio_end")

    async def wait_first_report(self):
        # the robot starts reporting its free buffer after audio_start
        self.free = 0
        self.free_event.clear()
        try:
            await asyncio.wait_for(self.free_event.wait(), 2.0)
        except asyncio.TimeoutError:
            self.free = 16000   # no report: assume 0.5 s of room

    async def stream_pcm(self, pcm: bytes, chunk: int = 2048):
        """Send only as much as the robot has room for (it reports 'free' every ~100 ms)."""
        pos = 0
        while pos < len(pcm):
            if self.free >= chunk:
                piece = pcm[pos:pos + chunk]
                await self.ws.send(piece)
                pos += len(piece)
                self.free -= len(piece)
            else:
                self.free_event.clear()
                try:
                    await asyncio.wait_for(self.free_event.wait(), 1.0)
                except asyncio.TimeoutError:
                    self.free = chunk   # keep trickling if reports stall


# ---------------------------------------------------------------- discovery + main
class Discovery(asyncio.DatagramProtocol):
    def connection_made(self, transport):
        self.transport = transport

    def datagram_received(self, data, addr):
        if data.strip() == b"DESKBOT_DISCOVER":
            log.info("discovery probe from %s", addr[0])
            self.transport.sendto(f"DESKBOT_SERVER {WS_PORT}".encode(), addr)


def local_ip() -> str:
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("10.255.255.255", 1))
        return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        s.close()


def check_token(connection, request):
    """Reject connections without the shared secret (header 'Authorization: Bearer <t>' or '?token=<t>')."""
    if not TOKEN:
        return None
    got = request.headers.get("Authorization", "").removeprefix("Bearer ").strip()
    if not got and "token=" in request.path:
        got = request.path.split("token=", 1)[1].split("&", 1)[0]
    if hmac.compare_digest(got.encode(), TOKEN.encode()):
        return None
    log.warning("rejected connection without a valid token from %s", connection.remote_address[0])
    return connection.respond(401, "unauthorized\n")


async def handler(ws):
    log.info("robot connected from %s", ws.remote_address[0])
    sess = Session(ws)
    try:
        await sess.handle()
    except websockets.ConnectionClosed:
        pass
    finally:
        sess.cancel_turn()
        log.info("robot disconnected")


async def main():
    logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s", datefmt="%H:%M:%S")
    await asyncio.to_thread(whisper)   # load the STT model before the robot connects
    loop = asyncio.get_running_loop()
    if DISCOVERY:
        await loop.create_datagram_endpoint(Discovery, local_addr=("0.0.0.0", DISCOVERY_PORT), allow_broadcast=True)
    if not TOKEN and BIND != "127.0.0.1":
        log.warning("DESKBOT_TOKEN is not set: anyone who can reach port %d can use your Claude key", WS_PORT)
    async with websockets.serve(handler, BIND, WS_PORT, max_size=4 * 1024 * 1024,
                                process_request=check_token, compression=None):
        log.info("DeskBot server ready: ws://%s:%d  (model %s, voice %s)", local_ip(), WS_PORT, MODEL, VOICE)
        await asyncio.Future()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        pass
