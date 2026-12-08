# DeskBot

A little robot that sits on your desk, shows its mood on a screen and talks with you, powered by Claude.
A 3D-printed body, a Waveshare ESP32-S3 board with a screen, five small off-the-shelf modules and a tiny server.

[Türkçe README](README.tr.md)

<p align="center">
  <img src="docs/img/hero.webp" width="300" alt="DeskBot: a grey head, a black body, a smiling face on its screen and headphones">
  <img src="docs/img/exploded.webp" width="300" alt="DeskBot taken apart: the printed body, board, speaker, battery and modules">
</p>
<p align="center">
  <img src="media/screenshots/anim_duygular.gif" width="420" alt="The face animations: happy, laughing, sad, angry, surprised and more">
</p>

> **Status:** the firmware compiles and the server has been tested end to end over the internet, but the robot has
> **not run on a real board yet**. Expect to tune the screen offset, microphone gain and volume on the hardware.
> See [Known issues](#known-issues--not-yet-verified).

> **Language:** DeskBot speaks **Turkish** or **English**: pick it on the robot's settings page
> (http://deskbot.local). See [Languages](#languages).

```
 DeskBot (ESP32-S3)                         Server (any Linux box or a Mac)
 mic ── 16 kHz audio ──wss:// (443)──▶  Caddy (TLS) ─▶ server.py
                                          ├─ splits speech from silence (VAD)
                                          ├─ faster-whisper: transcribes, looks for the robot's name
                                          ├─ Claude: short reply + facial expression (JSON, streamed)
 speaker + face ◀── audio + subtitles ─── └─ edge-tts: speech, sentence by sentence, in parallel
```

Contents: [Repository](#repository) · [Parts](#parts) · [3D printing](#3d-printing) · [Wiring](#wiring-and-power) ·
[Assembly](#assembly) · [Server](#server) · [Firmware](#firmware) · [First setup](#first-setup) · [Using it](#using-it) ·
[Settings](#settings) · [Troubleshooting](#troubleshooting) · [Known issues](#known-issues--not-yet-verified)

---

## Repository

| Path | What |
|---|---|
| `hardware/lib/desk_bot_lib.scad` | Shared OpenSCAD library: every dimension, the body, legs and the accessory interface |
| `hardware/body/` | Head (shell), base (with or without a button), pin, plugs: `.scad` + `.stl` |
| `hardware/legs/standing`, `hardware/legs/sitting` | Two sets of legs |
| `hardware/accessories/NN-name/` | 15 accessories: headphones, hats, ears, a crown… |
| `firmware/deskbot/` | The robot's Arduino firmware. Pins and options are in `config.h` |
| `firmware/sim/` | A desktop simulator that runs the face-drawing code and writes screenshots |
| `firmware/tools/make_vlw.py` | Builds the screen fonts with Turkish glyphs (Nunito, SIL OFL) |
| `server/server.py` | The server: speech recognition + Claude + text-to-speech |
| `server/test_robot.py` | A client that talks to the server without a robot |
| `server/deploy/install.sh` | One-command install on an Oracle Linux 9 VM (TLS included) |
| `media/screenshots/` | Screen images and GIFs from the simulator |
| `docs/` | The project website (static HTML; can be served with GitHub Pages) |

The comments inside the `.scad` files and the firmware are mostly in Turkish.

---

## Parts

### Electronics
| Part | Qty | Notes |
|---|---|---|
| **Waveshare ESP32-S3-LCD-1.47B** | 1 | Must be the **"B"** version (the older one differs). 1.47" 172×320 screen, 16 MB flash, 8 MB PSRAM, on-board IMU (QMI8658), RGB LED, battery charging and sensing |
| **INMP441** I2S microphone module | 1 | Round, 6 pins |
| **MAX98357A** I2S amplifier module | 1 | |
| **28 mm speaker**, 8 Ω, 1–2 W | 1 | At most ~6 mm deep. If a 1 W one distorts, lower `SPEAKER_VOLUME` |
| **LiPo battery**, 3.7 V, 500–800 mAh | 1 | With protection, **603040** (6×30×40 mm, ≈ 800 mAh): the rails in the base are sized for it. Cut the plug off and solder |
| **TP4056 USB-C charger module** (with protection, 6 pins) | 1 | ~17×26 mm. Make sure it really is USB-C |
| **Slide switch** SS-12D00 (3 pins) | 1 | 4 mm actuator |
| **6×6×7 mm tactile button** | 0–1 | Only for the base with a button (IO8) |
| **M3×6 socket head screw** (DIN 912) | 2 | Body ↔ base; the head sinks flush into the back |
| **M3 washer** (DIN 125, 7 mm OD) | 2 | Under each screw head; it presses on the head part, flush in its pocket |
| **M3 hex nut** (DIN 934, 5.5 mm) | 2 | Drops into the slots in the base's back pillars |
| 28–30 AWG silicone wire, heat shrink, hot glue, double-sided tape | | |
| USB-C **data** cable | 1 | For the first upload (charge-only cables won't work) |

### Filament
- **Grey PLA**: the head (shell) and plugs
- **Black PLA**: the base, legs, headphones and band
- Accessories in any colour you like

---

## 3D printing

**Settings (the same for every part):** PLA, 0.16 mm layers (0.2 works too), 4 walls, 15 % gyroid, **no supports**.
Keep bridging enabled (the head's ceiling and the top of the screen window are bridges). Designed on an Anycubic Kobra X;
any printer with a 250×250×250 mm volume will do.

| Part | File | Colour | On the bed |
|---|---|---|---|
| Head | `hardware/body/body-shell.stl` | Grey | Open bottom on the bed (upright) |
| Base, no button (default) | `hardware/body/body-base_no_button.stl` | Black | Bottom on the bed |
| Base with a button on the right | `hardware/body/body-base.stl` | Black | Bottom on the bed |
| Pin + plugs | `hardware/body/body-plate_small.stl` | Grey | One plate |
| Legs | `hardware/legs/standing/standing-plate.stl` or `hardware/legs/sitting/sitting-plate.stl` | Black | One plate |
| Headphones | `hardware/accessories/01-headphones/headphones-plate.stl` | Black | One plate |
| Accessories | `hardware/accessories/NN-name/*.stl` | Any | Written in the header of each `.scad` |

Overall size with headphones: ~64 × 44 × 79.5 mm. The screen window is centred on the head (the screen sits 1 mm off
centre on the board, so the board's rails are shifted the other way).

**Measure before printing (if you have the board):** the board's edge thickness (LCD + PCB, `board_edge_t` = 6.5 mm,
estimated) and the screen's distance to the board edges (drawing: 1.00 / 2.93 mm). If they differ, change them in
`hardware/lib/desk_bot_lib.scad` and export the STLs again from `hardware/body/body.scad`. If unsure, print only the head
first and test-fit the board.

**Tolerances:** if a pin or socket is tight, add 0.05 mm to `pin_tol` / `peg_tol`. The shell-to-base fit is `tolerance` (0.2).

**Regenerating STLs:** open a `.scad` file in OpenSCAD, set `part` to the part you want and export. The `part` names are
the original Turkish ones (e.g. `kulaklik_parts`), so an export gets a Turkish file name; rename it to match this repo.

**New accessory:** copy an accessory folder and change its module; keep `acc_socket()` underneath, and make it fit the
flat top of the head (±20 × ±16 mm). The headphone band crosses the top of the head, so it can't be worn with a hat
(the band-less cups can).

---

## Wiring and power

![Wiring map](docs/img/wiring-all-en.svg)

![Board pins](docs/img/wiring-en.svg)

![Part pinouts](docs/img/parts-en.svg)

The screen, BOOT button (GPIO0), IMU (I2C 48/47), RGB LED (GPIO38) and battery sense (GPIO1) are on the board; no wires.

| S3 pin (side header) | INMP441 mic | MAX98357A amp |
|---|---|---|
| IO4 (BCLK) | SCK | BCLK |
| IO5 (WS) | WS | LRC |
| IO6 (DOUT) | – | DIN |
| IO7 (DIN) | SD | – |
| 3V3 | VDD | – |
| GND | GND, **L/R → GND** | GND |
| BAT | – | VIN (SD/GAIN unconnected) |
| IO8 | talk button → GND (optional) | |

**Power:** LiPo (+) → TP4056 **B+**, LiPo (−) → TP4056 **B−**. TP4056 **OUT+** → slide switch middle leg → side leg → the board's **BAT** pin; TP4056 **OUT−** → the board's **G** pin. Running the robot from OUT keeps the module's over-discharge protection in the loop.
Charge through the TP4056's USB-C port at the back of the base. The board's own USB-C stays inside the body: do the first
upload over a cable before closing it up, and after that over Wi-Fi (OTA).

---

## Assembly
1. Upload the firmware over USB and do the [first setup](#first-setup) before closing the body.
2. Slide the board into the rails on the inside of the head's front wall **from below**; the screen glass rests against
   the front wall. Fix it with hot glue.
3. Put the speaker into the ring at the back, the mic behind the hole at the front of the base (mic hole facing out), and
   the amp in with double-sided tape.
4. Put the TP4056 on the platform in the base (USB-C in the slot at the back), and the switch in the slot on the left. Then
   hold the battery (603040) upright, long side left to right, and slide it down into the rails on the two side walls; it
   stands on the ledges just above the TP4056.
5. Base with a button: seat the button in the square socket on the right with its legs facing in, fix it with hot glue.
6. Press the head's wires (especially those from the top pin row) into the vertical channels on the side walls, and drop them into the body through the notches in its lip. The channel away from the board's USB-C end takes 6, 5, 4 and 7, 8; the one on the USB-C side (shallower) takes 3V3 and G.
7. Drop an M3 nut into the slot on top of each back pillar of the base, push the base into the head and fix it from the back with 2 × M3×6, each with a washer under its head, into those nuts; washer and head sit flush in their pockets. Add the legs, headphones or accessories.

---

## Server

The server transcribes what the robot hears, asks Claude and sends the reply back as speech. It runs on a small Linux
VM (tested on Oracle Cloud's free ARM tier: Oracle Linux 9, 2 cores, 10 GB RAM) or on a Mac on the same Wi-Fi.
You need your own Claude API key.

### Install on a Linux VM (Oracle Linux 9, ARM)
Open TCP ports **80** and **443** to the internet (on Oracle: the subnet's **Security List**, ingress rule, source
`0.0.0.0/0`, **destination** port 80 and 443, **source port range left empty**). Then from this repository:
```sh
rsync -a -e "ssh -i ~/.ssh/your-key" --exclude .venv --exclude '*.wav' server/ USER@SERVER_IP:~/deskbot/
ssh -i ~/.ssh/your-key USER@SERVER_IP 'bash ~/deskbot/deploy/install.sh'
```
The script sets up a Python 3.12 environment, a random access token, the `deskbot` and `caddy` services and the firewall.
At the end it prints the address, port and token to enter on the robot's setup page. The server starts in **dry-run
mode** (canned replies instead of Claude).

| | |
|---|---|
| Address | `<your-ip-with-dashes>.sslip.io`, port **443** (`wss://`) |
| Install dir | `/opt/deskbot` (service `deskbot`), settings in `/etc/deskbot.env` (root only) |
| TLS | Caddy gets and renews a Let's Encrypt certificate (service `caddy`) |
| Security | Connections need the **access token** (`DESKBOT_TOKEN`); port 8765 is not exposed |

**Why sslip.io?** Let's Encrypt only issues certificates for domain names. `1-2-3-4.sslip.io` is a free DNS service that
answers with the IP inside the name; no traffic goes through it. With your own domain, point it at the server and change
the name in `/etc/caddy/Caddyfile` (`sudo systemctl reload caddy`), or set `DESKBOT_HOST` before running the script.

### Add your Claude API key
There are two ways, and they can be mixed:

- **On the robot (recommended when others use your server):** each owner types their own key on the robot's settings
  page (see [Settings page](#settings-page-on-the-robot)). The key stays on the robot and is sent to the server in the
  connection's hello, only over `wss://` (port 443) or inside the home network. The server uses it for that robot alone
  and never logs it. Set `DESKBOT_REQUIRE_ROBOT_KEY=1` so robots without a key can't spend yours.
- **On the server:** one key for every robot.

Either way, never commit or share the key. For the server key:
```sh
sudo nano /etc/deskbot.env      # add ANTHROPIC_API_KEY=..., delete the DESKBOT_DRY_RUN=1 line
sudo systemctl restart deskbot
```

### Update and manage
```sh
rsync -a -e "ssh -i ~/.ssh/your-key" server/server.py server/test_robot.py USER@SERVER_IP:/opt/deskbot/
ssh -i ~/.ssh/your-key USER@SERVER_IP 'sudo systemctl restart deskbot'

sudo systemctl status deskbot caddy          # is it running
sudo journalctl -u deskbot -f                # live log: what it heard, transcripts, timings
sudo grep DESKBOT_TOKEN /etc/deskbot.env     # show the access token
```

### Try it without a robot
```sh
cd server
.venv/bin/python test_robot.py --handsfree --url wss://1-2-3-4.sslip.io --token <TOKEN> "DeskBot, bugün nasılsın?"
.venv/bin/python test_robot.py --handsfree --name Pamukçuk --url wss://... --token <TOKEN> "Pamukçuk, merhaba"
```
The reply is written to `cevap.wav`.

### Local server on a Mac (optional)
```sh
cd server
uv venv --python 3.12 .venv && uv pip install --python .venv/bin/python -r requirements.txt
export ANTHROPIC_API_KEY=...      # or sign in with: ant auth login
.venv/bin/python server.py
```
A robot on the same Wi-Fi finds the Mac by itself if the server address on its setup page is left empty. On a Mac,
Whisper tries the GPU first (`DESKBOT_WHISPER_DEVICE=auto`).

---

## Firmware
```sh
arduino-cli lib install LovyanGFX ArduinoJson WebSockets
FQBN=esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc,USBMode=hwcdc
arduino-cli compile -b $FQBN firmware/deskbot
arduino-cli upload  -b $FQBN -p /dev/cu.usbmodem* firmware/deskbot
```
In the Arduino IDE: *ESP32S3 Dev Module*, PSRAM **OPI**, Flash **16MB**, Partition **16M Flash (3MB APP/9.9MB FATFS)**,
USB CDC On Boot **Enabled**. Once the body is closed, update over Wi-Fi: pick **deskbot (network)** as the port, or
`arduino-cli upload -b $FQBN -p deskbot.local --protocol network firmware/deskbot`.

What it does: face animation (20 expressions, blinking, looking around, a talking mouth, idle tricks), subtitles, a Wi-Fi setup page
(with a QR code), an encrypted connection to the server (Let's Encrypt root certificates in `root_ca.h`, valid until
2035/2040), audio streaming (8 s playback / 2 s recording buffers in PSRAM, audio on its own core), a battery indicator,
motion reactions and a status LED.

---

## First setup
1. When DeskBot starts it shows a QR code: scan it with your phone (or join the **DeskBot-Kurulum** Wi-Fi network).
2. Fill in the page:
   - **Robot's name**: the name it listens for (empty = DeskBot)
   - **Wi-Fi network** and **password**
   - **Server address**: e.g. `1-2-3-4.sslip.io` (leave empty for a local server on a Mac)
   - **Port**: `443`
   - **Access token**: the server's `DESKBOT_TOKEN`
   - **Claude API key** (optional): your own key, if the server doesn't provide one
3. Save: the robot restarts, connects to Wi-Fi and the server and greets you with a happy face.

Everything can be changed later from the settings page at **http://deskbot.local**. If Wi-Fi changes (or you forget the
page password), hold BOOT while powering on for 3 s: it goes back to the setup access point.

### Settings page on the robot
On the same Wi-Fi, open **http://deskbot.local** (or the robot's IP, shown in your router). The page is served by the
robot itself; nothing goes through the internet.

| Section | What you can change |
|---|---|
| Robot | Name, language (Turkish / English), voice, volume, screen brightness, always-listening on/off, motion reactions on/off |
| Claude API key | Your own key. Write-only: the page only shows whether one is saved. Tick "Delete key" to remove it |
| Face | Colour, LCD grid, glow, idle tricks, emotion motion, face pack upload / download / reset, try any of the 20 expressions on the robot |
| Connection | Wi-Fi, server address, port, access token (changing these restarts the robot) |
| Password | Optional password for the page (user name `deskbot`) |

Most changes apply at once; a new name, language or key is sent to the server right away and starts a fresh conversation.
The settings live in the ESP32's flash (NVS). It is not encrypted, so someone holding the robot could read the key out:
put a spend limit on it in the Claude Console.

### Face designer
Make your own expressions in the browser: **[sefasaid.github.io/Deskbot/designer](https://sefasaid.github.io/Deskbot/designer/)**,
or **http://deskbot.local/designer** (the robot carries a copy).

- Pick an expression, change the eyes (9 shapes, size, position, brows), the mouth (width, smile, open, round, sideways,
  smirk, wobble), blush, sweat and tears, and the colour. The preview uses the robot's own drawing code, ported to
  JavaScript, with blinking, talking and motion.
- **Download JSON** saves a face pack; on the robot's page, **Face → Upload file** puts it on the robot. Opened from the
  robot, the designer has **Try on robot** and **Save to robot** buttons instead, with no download step.
- A pack only stores the expressions you changed; the rest keep the built-in look. Packs are small JSON files
  (`"format": "deskbot-face"`), easy to share. The robot keeps one on its FAT partition (`/face.json`).
- After changing `docs/designer/index.html`, run `python3 firmware/tools/embed_designer.py` to update the copy in the
  firmware.

---

## Using it

### Call it by name (default; "Always listening" on the settings page)
- Start your sentence with its name: **"DeskBot, what should I do today?"** Say only its name and it answers and listens.
- For **8 seconds** after a reply you can carry on without the name.
- When it hears a sound, the face switches to "listening" and the LED turns **red**.
- The first ~1.6 s of speech are checked early: if the name is there, the LED turns **green while you are still
  talking**; if not, the face goes back to normal. The reply starts when you finish the sentence.
- The mic is muted while the robot speaks, so it doesn't answer itself.
- Privacy: when idle the mic audio streams to your server all the time; the server keeps no audio, it only transcribes it
  and looks for the name.
- Bandwidth: ~32 KB/s upstream (~2.7 GB/day). The battery drains faster than in push-to-talk mode.

### Push to talk (`HANDS_FREE 0`, or in both modes if a button is fitted)
- **Hold** the button (with the body open: the board's BOOT button), **talk, release**. The screen shows REC and levels.
- Press it while the robot is talking to stop it and ask something new.

### The robot's name
- Set it in the **Robot's name** field on the setup page. The robot sends its name every time it connects; the server
  listens for that name and Claude introduces itself with it. Changing it clears the chat history. Every robot on one
  server can have its own name.
- **Choosing a name:** pick one with two or more syllables that rarely comes up in conversation. Matching is strict for
  short names on purpose. Turkish letters are fine ("Simsek" also matches "Şimşek").

### Screen and reactions
- While thinking its eyes look up; the reply comes with the expression Claude picked, and the subtitle shows the sentence
  being spoken.
- 20 expressions: neutral, happy, laughing, sad, angry, surprised, in love, sleepy, thinking, listening, confused, wink,
  scared, excited, dizzy, smug, shy, crying, bored and knocked out. They switch with a quick blink and a little pop, and
  some move the whole face: it bounces when laughing, hops when excited, trembles when scared and sways when dizzy.
- When nothing happens it entertains itself: glances around, squints, hops or glitches for a moment.
- After 3 minutes idle it gets sleepy.
- Motion: shake it and it gets dizzy, tip it over and it is knocked out (X X) and asks you to pick it up, stand it up
  and it thanks you, lift it and it gets excited.
- Battery level is in the top bar; below 10 % it asks to be charged.
- **LED:** red = hears you / listening, green (while listening) = heard its name, blue = thinking, green = talking,
  purple = setup, blinking orange = looking for Wi-Fi / the server.

### How fast?
Measured on the Oracle VM in dry-run mode (without Claude):

| Step | Time |
|---|---|
| Noticing you started talking (listening face) | ~0.1 s |
| Recognising its name (green LED) | ~3 s after you start talking (before you finish) |
| Deciding you stopped | 0.7 s of silence |
| Transcribing the sentence | ~1.2 s (`base` model on 2 ARM cores) |
| First audio back (after you stop) | ~2–3 s + Claude's time to write the first sentence (not measured yet) |

Claude's reply is streamed; each sentence is turned into speech as soon as it is complete, and the robot speaks the first
while the rest are prepared.

---

## Settings

### Robot (`firmware/deskbot/config.h`)
Most things are on the [settings page](#settings-page-on-the-robot); these are build-time settings and defaults.

| Setting | Default | What |
|---|---|---|
| `HANDS_FREE` | 1 | Default for "Always listening" (1 = call by name, 0 = button only) |
| `DEFAULT_ROBOT_NAME` | "DeskBot" | Used when the name field is empty |
| `LCD_ROTATION` | 1 | Set to 3 if the face is upside down |
| `MIC_GAIN_SHIFT` | 14 | Lower = louder mic |
| `SPEAKER_VOLUME` | 0.7 | Default volume, 0..1 |
| `IMU_REACTIONS` | 1 | Default for motion reactions |
| `RGB_LED_BRIGHTNESS` | 24 | 0..255 |
| `PIN_BTN_EXT` | 8 | Talk button pin (-1 = none) |

### Server (environment variables; on the VM `/etc/deskbot.env`, then `sudo systemctl restart deskbot`)
| Setting | Default | What |
|---|---|---|
| `ANTHROPIC_API_KEY` | – | Server's Claude API key (robots can bring their own) |
| `DESKBOT_REQUIRE_ROBOT_KEY` | – | 1 = robots must send their own key; the server's is never used |
| `DESKBOT_DRY_RUN` | – | 1 = canned replies, no Claude |
| `DESKBOT_TOKEN` | – (random from `install.sh`) | Access token, also entered on the robot |
| `DESKBOT_MODEL` | `claude-opus-5-5` | Claude model |
| `DESKBOT_EFFORT` | `low` | Fast, short chat replies |
| `DESKBOT_WHISPER` | `small` (`base` from `install.sh`) | Whisper model; `small` is more accurate but ~3× slower on 2 cores |
| `DESKBOT_WHISPER_DEVICE` | `auto` | `auto` tries the Apple GPU, else CPU |
| `DESKBOT_VOICE` | `tr-TR-EmelNeural` | Default Turkish voice; male: `tr-TR-AhmetNeural` |
| `DESKBOT_VOICE_EN` | `en-US-AriaNeural` | Default English voice |
| `DESKBOT_NAME` | `DeskBot` | Name used if a robot doesn't send one |
| `DESKBOT_WAKE` | – | Extra nicknames, comma separated |
| `DESKBOT_FOLLOWUP_S` | 8 | Seconds you can carry on without the name |
| `DESKBOT_VAD_MIN` | 300 | Raise if room noise wakes it, lower if it doesn't hear you |
| `DESKBOT_BIND` / `DESKBOT_PORT` | `0.0.0.0` / 8765 | `install.sh` binds to `127.0.0.1` behind Caddy |
| `DESKBOT_DISCOVERY` | 1 | LAN auto-discovery (`install.sh` turns it off) |

### Languages
Turkish and English are built in: pick one on the settings page. The robot sends the language to the server, which
then uses it for speech recognition, Claude's instructions, the voice and its fixed lines; the robot's own screens
follow too.

To add another language: add a prompt to `SYSTEM_PROMPTS`, lines to `PHRASES` and a default voice to `VOICES` in
`server/server.py` (any [edge-tts voice](https://github.com/rany2/edge-tts)), then the option to the settings page
(`firmware/deskbot/web_page.h`) and the on-device texts (`L("…", "…")` calls). Name matching works for any Latin-script
language.

---

## Troubleshooting
| Symptom | Check |
|---|---|
| "Sunucuya ulaşılamadı" (can't reach the server) on screen | Address/port/token right? `sudo systemctl status deskbot caddy`; `rejected connection` in the log means a wrong token |
| Can't connect to 443 from outside | Cloud firewall: destination ports 80/443, **source port range empty**; on the VM `sudo firewall-cmd --list-services` |
| No certificate | Port 80 must be reachable from outside; `sudo journalctl -u caddy` |
| Service won't start (Permission denied) | SELinux on Oracle Linux: the app must live under `/opt`, the settings under `/etc` (`install.sh` does this) |
| Wakes up at every sound | Raise `DESKBOT_VAD_MIN`; pick a less common name |
| Doesn't answer to its name | Watch `sudo journalctl -u deskbot -f` to see how the name is transcribed; add that spelling with `DESKBOT_WAKE` |
| Face upside down | `LCD_ROTATION` 1 ↔ 3 |
| Crackling sound | Lower `SPEAKER_VOLUME` (especially with a 1 W speaker) |

---

## Simulator and screenshots
Needs SDL2 and LovyanGFX (installed through the Arduino library manager):
```sh
cd firmware/sim && ./build.sh && ./deskbot_sim out && python shots.py out ../../media/screenshots
```

## Website
`docs/` is the project page: plain HTML, CSS and JS, Turkish and English. To publish it, enable GitHub Pages for the
`main` branch, folder `/docs`. The images are Blender renders of the robot's own 3D model; the electronics in them are
approximate models, not the real parts.

## Known issues / not yet verified
- **Not run on a real board yet.** The S3 pins come from Waveshare's schematic and example code. The LCD offset (x=34),
  rotation, mic gain and volume need tuning on the hardware.
- The robot's TLS verification (root certificates) was checked against the certificate chain on a Mac, not on the board.
- Real end-to-end latency with Claude hasn't been measured (the server was tested in dry-run mode).
- The battery percentage is a simple curve (3.3 V = 0 %, 4.15 V = 100 %), not calibrated.
- Motion thresholds (shaking, a 60° tip-over) need tuning on a desk; the robot must stand upright at power-on (that pose
  is recorded as "upright").
- 3D: the board's edge thickness (6.5 mm) is estimated from a drawing; measure it before printing.

## License
Code and 3D models: [MIT](LICENSE). The Nunito font in `firmware/tools/fonts/` is under the
[SIL Open Font License](firmware/tools/fonts/OFL.txt).
