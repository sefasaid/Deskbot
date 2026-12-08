# DeskBot

Masanın üstünde duran, ekranında yüz ifadeleri olan ve Claude ile Türkçe sohbet eden küçük bir robot.
3D baskı gövde + Waveshare ESP32-S3 ekranlı kart + küçük bir sunucu.

[English README](README.md)

<p align="center">
  <img src="docs/img/hero.webp" width="300" alt="DeskBot: gri kafa, siyah gövde, ekranında gülen bir yüz ve kulaklık">
  <img src="docs/img/exploded.webp" width="300" alt="DeskBot'un parçaları: baskı gövde, kart, hoparlör, pil ve modüller">
</p>

> **Durum:** yazılım hatasız derleniyor ve sunucu internet üzerinden uçtan uca denendi, ama robot **henüz gerçek kartta
> çalıştırılmadı**. Bkz. [Bilinen / doğrulanmamış](#bilinen--doğrulanmamış).

```
 DeskBot (ESP32-S3)                        Sunucu (Linux sunucu ya da Mac)
 mikrofon ── 16 kHz ses ──wss:// (443)──▶  Caddy (TLS) ─▶ server.py
                                              ├─ konuşmayı sessizlikten ayırır (VAD)
                                              ├─ faster-whisper: yazıya döker, robotun adını arar
                                              ├─ Claude: kısa cevap + yüz ifadesi (JSON, akışlı)
 hoparlör + yüz ◀── ses + altyazı ─────────── └─ edge-tts: Türkçe ses (cümle cümle, paralel)
```

İçindekiler: [Klasörler](#klasörler) · [Parçalar](#parçalar) · [3D baskı](#3d-baskı) · [Kablolama](#kablolama-ve-güç) ·
[Montaj](#montaj) · [Sunucu](#sunucu) · [Firmware](#firmware) · [İlk kurulum](#ilk-kurulum) · [Kullanım](#kullanım) ·
[Ayarlar](#ayarlar) · [Sorun giderme](#sorun-giderme) · [Doğrulanmamış](#bilinen--doğrulanmamış)

---

## Klasörler
| Yol | Ne |
|---|---|
| `hardware/lib/desk_bot_lib.scad` | Ortak 3D kütüphane: tüm ölçüler, gövde, bacaklar, aksesuar arayüzü |
| `hardware/body/` | Kafa (shell), taban (tuşlu / tuşsuz), pim, tıpalar: `.scad` + `.stl` |
| `hardware/legs/standing`, `hardware/legs/sitting` | Ayakta ve oturan bacak takımları |
| `hardware/accessories/NN-isim/` | 15 aksesuar (kulaklık, şapkalar, kulaklar, taç…) |
| `firmware/deskbot/` | Robotun Arduino yazılımı. Pinler ve ayarlar `config.h` içinde |
| `firmware/sim/` | Yüz çizim kodunu bilgisayarda çalıştırıp ekran görüntüsü üreten simülatör |
| `firmware/tools/make_vlw.py` | Türkçe karakterli font üretici (Nunito, OFL) |
| `server/server.py` | Sunucu (ses tanıma + Claude + ses üretimi) |
| `server/test_robot.py` | Robot olmadan sunucuyu deneyen istemci |
| `server/deploy/install.sh` | Oracle Linux sunucusuna tek komutla kurulum |
| `media/screenshots/` | Simülatörden alınan PNG / GIF'ler |
| `docs/` | Tanıtım sitesi (GitHub Pages ile yayınlanabilir) |

---

## Parçalar

### Elektronik
| Parça | Adet | Not |
|---|---|---|
| **Waveshare ESP32-S3-LCD-1.47B** | 1 | Adında **"B"** olmalı (B'siz eski model farklı). 1,47" 172×320 ekran, 16 MB flash, 8 MB PSRAM, üstünde hareket sensörü (QMI8658), RGB LED, pil şarj/ölçüm. |
| **INMP441** I2S mikrofon modülü | 1 | Yuvarlak, 6 pinli |
| **MAX98357A** I2S amfi modülü | 1 | |
| **28 mm hoparlör**, 8 Ω, 1–2 W | 1 | Derinliği en fazla ~6 mm. 1 W olanlarda ses bozulursa `SPEAKER_VOLUME` düşür |
| **LiPo pil** 3,7 V, 500–800 mAh | 1 | Koruma devreli, **603040** (6×30×40 mm, ≈ 800 mAh): tabandaki raylar bu ölçüye göre. Fişi kesilip lehimlenir |
| **TP4056 Type-C şarj modülü** (koruma devreli, 6 bacaklı) | 1 | ~17×26 mm. Fotoğrafta USB-C olduğundan emin ol |
| **Sürgülü anahtar** SS-12D00 (3 bacak) | 1 | Düğme boyu 4 mm |
| **6×6×7 mm tact tuş** | 0–1 | Sadece tuşlu taban için (IO8) |
| **M3×6 imbus vida** (DIN 912) | 2 | Gövde ↔ taban; başı arkada yuvasına gömülür |
| **M3 pul** (DIN 125, dış çap 7 mm) | 2 | Her vida başının altına; kafaya basar, yuvasında gömülü durur |
| **M3 altıgen somun** (DIN 934, 5,5 mm) | 2 | Tabanın arka sütunlarındaki yuvalara üstten düşer |
| 28–30 AWG silikon kablo, makaron, sıcak silikon, çift taraflı bant | | |
| USB-C **veri** kablosu | 1 | İlk yükleme için (sadece şarj eden kablo çalışmaz) |

### Filament
- **Gri PLA**: kafa (shell), tıpalar
- **Siyah PLA**: taban, bacaklar, kulaklıklar, bant
- Aksesuarlar için istediğin renkler

---

## 3D baskı

**Ayarlar (hepsi aynı):** PLA, 0,16 mm katman (0,2 de olur), 4 duvar, %15 gyroid, **destek yok**. Köprü ayarları açık olsun
(kafa tavanı ve ekran penceresinin üstü köprü). Anycubic Kobra X için hazırlandı; 250×250×250 hacimli her yazıcıda basılır.

| Parça | Dosya | Renk | Tablaya nasıl |
|---|---|---|---|
| Kafa | `hardware/body/body-shell.stl` | Gri | Açık alt taraf tablada (dik) |
| Taban (tuşsuz, varsayılan) | `hardware/body/body-base_no_button.stl` | Siyah | Altı tablada |
| Taban (sağ yanda tuş) | `hardware/body/body-base.stl` | Siyah | Altı tablada |
| Pim + tıpalar | `hardware/body/body-plate_small.stl` | Gri | Tek tabla |
| Bacaklar | `hardware/legs/standing/standing-plate.stl` veya `hardware/legs/sitting/sitting-plate.stl` | Siyah | Tek tabla |
| Kulaklık | `hardware/accessories/01-headphones/headphones-plate.stl` | Siyah | Tek tabla |
| Aksesuarlar | `hardware/accessories/NN-isim/*.stl` | Serbest | Her klasördeki `.scad` başlığında yazar |

Toplam ölçü kulaklıklarla ~64 × 44 × 79,5 mm. Ekran penceresi kafanın tam ortasında (kartta ekran 1 mm kayık olduğu için
kart raylarda ters yöne kaydırıldı).

**Kumpasla kontrol (baskıdan önce, kart elindeyse):** kartın kenar kalınlığı (LCD + PCB, `board_edge_t` = 6,5 mm tahmini)
ve ekranın kart kenarlarına uzaklığı (çizim: 1,00 / 2,93 mm). Farklıysa `hardware/lib/desk_bot_lib.scad` içinde düzelt ve
`hardware/body/body.scad` dosyasından yeniden STL üret. Emin değilsen önce sadece kafayı basıp kartı dene.

**Toleranslar:** pim/yuva sıkıysa `pin_tol` / `peg_tol` değerini 0,05 mm artır. Kabuk-taban oturması `tolerance` (0,2).

**STL'leri yeniden üretmek:** `.scad` dosyasını OpenSCAD'de aç, `part` değerini seç ve dışa aktar. `part` adları Türkçe
(ör. `kulaklik_parts`); çıkan dosyayı bu repodaki adla yeniden adlandır.

**Yeni aksesuar:** bir aksesuar klasörünü kopyala, modülü değiştir; altında `acc_socket()` olsun ve kafanın düz tepesine
(±20 × ±16 mm) sığsın. Kulaklık bandı tepeden geçtiği için şapkalarla birlikte takılmaz (bandsız kulaklık takılır).

---

## Kablolama ve güç

![Genel bağlantı haritası](docs/img/wiring-all.svg)

![Kart pinleri](docs/img/wiring.svg)

![Parça pinleri](docs/img/parts.svg)

Ekran, BOOT tuşu (GPIO0), hareket sensörü (I2C 48/47), RGB LED (GPIO38) ve pil ölçümü (GPIO1) kartın üstünde; kablo gerekmez.

| S3 pini (yan pin sırası) | INMP441 mikrofon | MAX98357A amfi |
|---|---|---|
| IO4 (BCLK) | SCK | BCLK |
| IO5 (WS) | WS | LRC |
| IO6 (DOUT) | – | DIN |
| IO7 (DIN) | SD | – |
| 3V3 | VDD | – |
| GND | GND, **L/R → GND** | GND |
| BAT | – | VIN (SD/GAIN boş) |
| IO8 | konuşma tuşu → GND (isteğe bağlı) | |

**Güç:** LiPo (+) → TP4056 **B+**, LiPo (−) → TP4056 **B−**. TP4056 **OUT+** → sürgülü anahtarın orta bacağı → yan bacak → kartın **BAT** pini; TP4056 **OUT−** → kartın **G** pini. Robot OUT uçlarından beslendiği için modülün aşırı deşarj koruması devrede kalır.
Şarj, tabanın arkasındaki TP4056 USB-C girişinden. Kartın kendi USB-C'si gövdenin içinde kalır: ilk yükleme kart takılmadan
önce kabloyla, sonrası kablosuz (OTA).

---

## Montaj
1. Firmware'i USB ile yükle ve kurulumu yap ([Firmware](#firmware), [İlk kurulum](#ilk-kurulum)) — kasayı kapatmadan önce.
2. Kartı kafanın ön iç duvarındaki raylara **alttan** kaydır; ekran camı ön duvara yaslanır. Sıcak silikonla sabitle.
3. Hoparlörü arkadaki halkaya, mikrofonu tabanın önündeki deliğin arkasına (mikrofon deliği dışarı bakacak), amfiyi
   çift taraflı bantla yerleştir.
4. TP4056'yı tabandaki platforma (USB-C arkadaki yuvaya), anahtarı soldaki yarığa yerleştir. Sonra pili (603040) dik tutup,
   uzun kenarı soldan sağa gelecek şekilde, iki yan duvardaki raylara üstten kaydır; TP4056'nın hemen üstündeki çıkıntılara oturur.
5. Tuşlu tabanda: tuşu sağ yandaki kare yuvaya bacakları içe bakacak şekilde oturt, sıcak silikonla sabitle.
6. Kafadaki kabloları (özellikle üst pin sırasından çıkanları) yan duvarlardaki dikey kanallara bastırarak yerleştir; aşağıda gövdenin dudağındaki çentiklerden içeri indir. Kartın USB-C ucundan uzaktaki kanal 6, 5, 4 ve 7, 8 için; USB-C tarafındaki (daha sığ) kanal 3V3 ve G için.
7. Tabanın arka sütunlarındaki yuvalara birer M3 somun düşür, tabanı kafanın içine geçir ve arkadan 2 adet M3×6'yı, başlarının altına birer pul koyarak bu somunlara vidala; pul ve baş yuvalarına gömülü durur. Bacakları, kulaklıkları ya da aksesuarları tak.

---

## Sunucu

Sunucu robotun duyduğunu yazıya çevirir, Claude'a sorar ve cevabı sese çevirip geri yollar. Küçük bir Linux sunucuda
(Oracle Cloud'un ücretsiz ARM sunucusunda denendi: Oracle Linux 9, 2 çekirdek, 10 GB RAM) ya da aynı Wi-Fi'daki bir Mac'te
çalışır. Kendi Claude API anahtarın gerekir.

### Sıfırdan kurulum (Oracle Linux 9 / ARM)
Sunucuda TCP **80** ve **443** dışarıya açık olmalı (Oracle'da subnet'in **Security List**'ine ingress kuralı: Source
`0.0.0.0/0`, TCP, **Destination** port 80 ve 443; **Source Port Range boş** kalmalı — doluysa hiçbir bağlantı geçmez).
Sonra bu repodan:
```sh
rsync -a -e "ssh -i ~/.ssh/anahtarin" --exclude .venv --exclude '*.wav' server/ KULLANICI@SUNUCU_IP:~/deskbot/
ssh -i ~/.ssh/anahtarin KULLANICI@SUNUCU_IP 'bash ~/deskbot/deploy/install.sh'
```
Betik: Python 3.12 ortamı, rastgele erişim anahtarı, `deskbot` ve `caddy` servisleri, güvenlik duvarında 80/443.
Sonunda robotun kurulum sayfasına girilecek adres, port ve anahtarı yazar. Sunucu ilk kurulumda **deneme modunda**
açılır (Claude yerine hazır cevap).

| | |
|---|---|
| Adres | `<ip-tireli>.sslip.io`, port **443** (şifreli, `wss://`) |
| Kurulum yeri | `/opt/deskbot` (servis: `deskbot`), ayarlar `/etc/deskbot.env` (sadece root okur) |
| TLS | Caddy, Let's Encrypt sertifikasını kendisi alır ve yeniler (servis: `caddy`) |
| Güvenlik | Bağlantı **erişim anahtarı** ister (`DESKBOT_TOKEN`); 8765 portu dışarıya kapalı |

**Neden sslip.io?** Let's Encrypt sertifikayı bir alan adına verir. `1-2-3-4.sslip.io` ücretsiz bir isim servisidir:
sorulunca içindeki IP'yi döndürür; trafik ondan geçmez. Kendi alan adın olursa DNS'te sunucuya yönlendir ve
`/etc/caddy/Caddyfile` içindeki adı değiştir (`sudo systemctl reload caddy`) ya da betiği `DESKBOT_HOST` ile çalıştır.

### Claude anahtarını eklemek
İki yol var, birlikte de kullanılabilir:

- **Robotta (sunucunu başkaları da kullanıyorsa önerilen):** her sahip kendi anahtarını robotun ayar sayfasına yazar
  (bkz. [Robotun ayar sayfası](#robotun-ayar-sayfası)). Anahtar robotta kalır, sunucuya bağlantının ilk mesajında
  gider; bunu sadece `wss://` (443) üzerinden ya da ev ağı içinde yapar. Sunucu anahtarı sadece o robot için kullanır,
  loglara yazmaz. `DESKBOT_REQUIRE_ROBOT_KEY=1` yaparsan anahtarsız robotlar seninkini harcayamaz.
- **Sunucuda:** bütün robotlar için tek anahtar.

Anahtarı kimseyle paylaşma, repoya koyma. Sunucu anahtarı için sunucuya bağlan:
```sh
sudo nano /etc/deskbot.env      # ANTHROPIC_API_KEY=... ekle, DESKBOT_DRY_RUN=1 satırını sil
sudo systemctl restart deskbot
```

### Güncelleme ve yönetim
```sh
rsync -a -e "ssh -i ~/.ssh/anahtarin" server/server.py server/test_robot.py KULLANICI@SUNUCU_IP:/opt/deskbot/
ssh -i ~/.ssh/anahtarin KULLANICI@SUNUCU_IP 'sudo systemctl restart deskbot'

sudo systemctl status deskbot caddy          # çalışıyor mu
sudo journalctl -u deskbot -f                # canlı kayıt: duyduğu, yazıya döktüğü, cevap süreleri
sudo grep DESKBOT_TOKEN /etc/deskbot.env     # erişim anahtarını göster
```

### Robot olmadan deneme
```sh
cd server
.venv/bin/python test_robot.py --handsfree --url wss://1-2-3-4.sslip.io --token <ANAHTAR> "DeskBot, bugün nasılsın?"
.venv/bin/python test_robot.py --handsfree --name Pamukçuk --url wss://... --token <ANAHTAR> "Pamukçuk, merhaba"
```
Cevap sesi `cevap.wav` dosyasına yazılır.

### Mac'te yerel sunucu (isteğe bağlı)
```sh
cd server
uv venv --python 3.12 .venv && uv pip install --python .venv/bin/python -r requirements.txt
export ANTHROPIC_API_KEY=...      # ya da: ant auth login
.venv/bin/python server.py
```
Aynı Wi-Fi'daki robot Mac'i kendisi bulur (kurulum sayfasında sunucu adresi boş bırakılırsa). Mac'te Whisper önce grafik
işlemcisini dener (`DESKBOT_WHISPER_DEVICE=auto`).

---

## Firmware
```sh
arduino-cli lib install LovyanGFX ArduinoJson WebSockets
FQBN=esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc,USBMode=hwcdc
arduino-cli compile -b $FQBN firmware/deskbot
arduino-cli upload  -b $FQBN -p /dev/cu.usbmodem* firmware/deskbot
```
Arduino IDE ile: *ESP32S3 Dev Module*, PSRAM **OPI**, Flash **16MB**, Partition **16M Flash (3MB APP/9.9MB FATFS)**,
USB CDC On Boot **Enabled**.
Kasa kapandıktan sonra kablosuz güncelleme: IDE'de port olarak **deskbot (ağ)** seç ya da
`arduino-cli upload -b $FQBN -p deskbot.local --protocol network firmware/deskbot`.

Yazılımın yaptıkları: yüz animasyonu (20 ifade, göz kırpma, etrafa bakma, konuşurken ağız, boşta kendi kendine hareketler), altyazı, Wi-Fi kurulum
sayfası (QR kod), sunucuya şifreli bağlantı (Let's Encrypt kök sertifikaları `root_ca.h` içinde, 2035/2040'a kadar geçerli),
ses akışı (PSRAM'de 8 sn çalma / 2 sn kayıt tamponu, ses görevi ayrı çekirdekte), pil göstergesi, hareket tepkileri,
durum LED'i.

---

## İlk kurulum
1. DeskBot açılınca ekranda QR kod çıkar → telefonla okut (veya **DeskBot-Kurulum** Wi-Fi ağına bağlan).
2. Açılan sayfayı doldur:
   - **Robotun adı**: seslenince dinleyeceği ad (boş = DeskBot)
   - **Wi-Fi ağı** ve **şifre**
   - **Sunucu adresi**: ör. `1-2-3-4.sslip.io` (Mac'te yerel sunucu kullanıyorsan boş bırak)
   - **Port**: `443`
   - **Erişim anahtarı**: sunucudaki `DESKBOT_TOKEN` (`sudo grep DESKBOT_TOKEN /etc/deskbot.env`)
   - **Claude API anahtarı** (isteğe bağlı): sunucuda anahtar yoksa kendi anahtarın
3. Kaydet → robot yeniden başlar, Wi-Fi'ya ve sunucuya bağlanır, mutlu yüzle selam verir.

Sonradan her şeyi **http://deskbot.local** ayar sayfasından değiştirebilirsin. Wi-Fi değişirse (ya da sayfanın
şifresini unutursan) BOOT tuşuna basılı tutarak aç, 3 sn bekle → kurulum ağına döner.

### Robotun ayar sayfası
Robotla aynı Wi-Fi'deyken **http://deskbot.local** adresini aç (ya da modemde görünen IP'sini). Sayfayı robotun kendisi
sunar, internete hiçbir şey gitmez.

| Bölüm | Neler değişir |
|---|---|
| Robot | Ad, dil (Türkçe / İngilizce), ses, ses düzeyi, ekran parlaklığı, hep dinleme açık/kapalı, hareket tepkileri açık/kapalı |
| Claude API anahtarı | Kendi anahtarın. Sadece yazılır: sayfa yalnızca kayıtlı olup olmadığını gösterir. "Anahtarı sil" ile kaldırılır |
| Yüz | Renk, LCD ızgarası, parıltı, kendi kendine oyunlar, duygu hareketleri, yüz paketi yükle / indir / sıfırla, 20 ifadeyi robotta dene |
| Bağlantı | Wi-Fi, sunucu adresi, port, erişim anahtarı (değişirse robot yeniden başlar) |
| Şifre | Sayfa için isteğe bağlı şifre (kullanıcı adı `deskbot`) |

Çoğu değişiklik hemen uygulanır; yeni ad, dil ya da anahtar sunucuya anında gider ve yeni bir sohbet başlar. Ayarlar
ESP32'nin flash belleğinde (NVS) durur. Şifreli değildir, robotu eline alan biri anahtarı okuyabilir: Claude
Console'da anahtara harcama sınırı koy.

### Yüz tasarımcısı
Kendi ifadelerini tarayıcıda yap: **[sefasaid.github.io/Deskbot/designer](https://sefasaid.github.io/Deskbot/designer/)**
ya da **http://deskbot.local/designer** (robotun içinde de bir kopyası var).

- Bir ifade seç; gözleri (9 şekil, boyut, konum, kaşlar), ağzı (genişlik, gülümseme, açıklık, yuvarlak, yana kayma, yan
  gülüş, titreme), kızarma, ter ve gözyaşını, rengi değiştir. Önizleme robotun kendi çizim kodunun JavaScript'e
  çevrilmiş hali; göz kırpma, konuşma ve hareketler de var.
- **JSON indir** yüz paketini kaydeder; robotun sayfasında **Yüz → Dosya yükle** ile robota koyarsın. Tasarımcıyı
  robottan açarsan indirmeye gerek kalmaz: **Robotta dene** ve **Robota kaydet** düğmeleri çıkar.
- Paket sadece değiştirdiğin ifadeleri tutar, gerisi yerleşik haliyle kalır. Paketler küçük JSON dosyaları
  (`"format": "deskbot-face"`), kolayca paylaşılır. Robot birini FAT bölümünde (`/face.json`) saklar.
- `docs/designer/index.html` değişince firmware'deki kopyayı güncellemek için:
  `python3 firmware/tools/embed_designer.py`

---

## Kullanım

### Adıyla çağırma (varsayılan; ayar sayfasında "Hep dinlesin")
- Cümleye robotun adıyla başla: **"DeskBot, bugün ne yapsam?"** Sadece adını söylersen "Efendim?" der ve dinler.
- Cevabından sonraki **8 saniye** adını söylemeden devam edebilirsin.
- Bir ses duyunca yüz "dinliyor" olur, LED **kırmızı** yanar.
- Konuşmanın ilk ~1,6 saniyesi ayrıca kontrol edilir: adı geçiyorsa **sen daha konuşurken** LED **yeşile** döner
  ("seni duydum"); geçmiyorsa yüz hemen normale döner. Cevap cümle bitince başlar.
- Robot konuşurken mikrofonu kapatır (kendi sesine cevap vermez).
- Gizlilik: boştayken mikrofon sesi sürekli sunucuya gider; sunucu hiçbir sesi kaydetmez, sadece yazıya döküp adı arar.
- İnternet: robot sürekli ~32 KB/s gönderir (günde ~2,7 GB). Pil, tuşlu moda göre daha çabuk biter.

### Tuşla konuşma (`HANDS_FREE 0`, ya da tuş takılıysa her iki modda)
- Tuşa (kasa açıkken kartın BOOT tuşuna) **basılı tut → konuş → bırak**. Ekranda REC ve ses çubukları görünür.
- Robot konuşurken tekrar basarsan susar ve yeni soruyu dinler.

### Robotun adı
- Kurulum sayfasındaki **Robotun adı** alanından değişir. Robot sunucuya her bağlandığında adını söyler; sunucu o adı
  dinler, Claude da kendini o adla tanıtır. Ad değişince sohbet geçmişi sıfırlanır. Aynı sunucuya bağlı her robotun adı ayrı olabilir.
- **Ad seçerken:** günlük konuşmada geçmeyen, en az iki heceli bir ad seç ("Pamuk" adı "bugün pamuk aldım" cümlesinde de
  uyandırır; "Pamukçuk" uyandırmaz). 3 harf ve kısa adlarda eşleşme bilerek katıdır ("Can" adı "canım" kelimesine uyanmaz).
  Türkçe harfler sorun değil ("Simsek" yazılsa da "Şimşek" tanınır).

### Ekran ve tepkiler
- Düşünürken gözler yukarı bakar, cevapta Claude'un seçtiği yüz ifadesi gelir, altyazı o an okunan cümleyi gösterir.
- 20 ifade: normal, mutlu, kahkaha, üzgün, kızgın, şaşkın, aşık, uykulu, düşünüyor, dinliyor, kafası karışık, göz kırpma,
  korkmuş, heyecanlı, başı dönmüş, sinsi, utangaç, ağlıyor, sıkılmış, bayılmış. İfadeler hızlı bir göz kırpma ve küçük
  bir zıplamayla değişir; bazıları bütün yüzü oynatır: kahkahada zıplar, heyecanda hoplar, korkunca titrer, başı dönünce sallanır.
- Boşta kalınca kendi kendine oyalanır: etrafa göz gezdirir, gözlerini kısar, zıplar ya da ekranı bir an "glitch" yapar.
- 3 dk boşta kalınca uykulu yüze geçer.
- Hareket: sallarsan başı döner ("Başım döndü!"), devrilirse bayılır (X X, "Düştüm… beni kaldırır mısın?"),
  dikince "Teşekkürler!", eline alınca heyecanlanır.
- Pil üst çubukta görünür; %10'un altında şarj ister.
- **LED:** kırmızı = sesini duydu / dinliyor, yeşil (dinlerken) = adını duydu, mavi = düşünüyor, yeşil = konuşuyor,
  mor = kurulum, yanıp sönen turuncu = Wi-Fi / sunucu aranıyor.

### Ne kadar hızlı?
Oracle sunucusunda, Claude'suz deneme modunda ölçüldü:

| Aşama | Süre |
|---|---|
| Konuşmaya başladığını fark etme (dinleme yüzü) | ~0,1 sn |
| Adını duyduğunu anlama (yeşil LED) | konuşmaya başladıktan ~3 sn sonra (cümle bitmeden) |
| Sustuğundan emin olma | 0,7 sn sessizlik |
| Cümleyi yazıya dökme | ~1,2 sn (`base` modeli, 2 ARM çekirdek) |
| İlk sesin gelmesi (sen sustuktan sonra) | ~2–3 sn + Claude'un ilk cümleyi yazma süresi (henüz ölçülmedi) |

Claude'un cevabı akış hâlinde gelir; her cümle bitince hemen sese çevrilir ve robot ilk cümleyi okurken diğerleri hazırlanır.

---

## Ayarlar

### Robot (`firmware/deskbot/config.h`)
Çoğu ayar [ayar sayfasında](#robotun-ayar-sayfası); bunlar derleme ayarları ve varsayılanlar.

| Ayar | Varsayılan | Ne |
|---|---|---|
| `HANDS_FREE` | 1 | "Hep dinlesin" varsayılanı (1 = adıyla çağırma, 0 = sadece tuşla) |
| `DEFAULT_ROBOT_NAME` | "DeskBot" | Kurulum sayfasında ad boşsa |
| `LCD_ROTATION` | 1 | Yüz ters görünürse 3 yap |
| `MIC_GAIN_SHIFT` | 14 | Küçültürsen mikrofon daha yüksek |
| `SPEAKER_VOLUME` | 0.7 | Varsayılan ses düzeyi, 0..1 |
| `IMU_REACTIONS` | 1 | Hareket tepkileri varsayılanı |
| `RGB_LED_BRIGHTNESS` | 24 | 0..255 |
| `PIN_BTN_EXT` | 8 | Konuşma tuşu pini (-1 = yok) |

### Sunucu (ortam değişkenleri; Linux sunucuda `/etc/deskbot.env`, değiştirince `sudo systemctl restart deskbot`)
| Ayar | Varsayılan | Ne |
|---|---|---|
| `ANTHROPIC_API_KEY` | – | Sunucunun Claude anahtarı (robotlar kendi anahtarını da getirebilir) |
| `DESKBOT_REQUIRE_ROBOT_KEY` | – | 1 = robotlar kendi anahtarını göndermek zorunda; sunucununki hiç kullanılmaz |
| `DESKBOT_DRY_RUN` | – | 1 = Claude'suz deneme cevabı |
| `DESKBOT_TOKEN` | – (`install.sh` rastgele üretir) | Erişim anahtarı (robota da girilir) |
| `DESKBOT_MODEL` | `claude-opus-5-5` | Claude modeli |
| `DESKBOT_EFFORT` | `low` | Kısa sohbet için hızlı |
| `DESKBOT_WHISPER` | `small` (`install.sh`: `base`) | `small` daha doğru ama 2 çekirdekte ~3× yavaş |
| `DESKBOT_WHISPER_DEVICE` | `auto` | `auto` = varsa Apple GPU, yoksa işlemci |
| `DESKBOT_VOICE` | `tr-TR-EmelNeural` | Varsayılan Türkçe ses; erkek: `tr-TR-AhmetNeural` |
| `DESKBOT_VOICE_EN` | `en-US-AriaNeural` | Varsayılan İngilizce ses |
| `DESKBOT_NAME` | `DeskBot` | Robot ad göndermezse kullanılan ad |
| `DESKBOT_WAKE` | – | Ek takma adlar, virgülle (ör. `Robi,Robocuk`) |
| `DESKBOT_FOLLOWUP_S` | 8 | Cevaptan sonra adsız devam süresi |
| `DESKBOT_VAD_MIN` | 300 | Oda gürültüsü robotu tetikliyorsa artır, seni duymuyorsa azalt |
| `DESKBOT_BIND` / `DESKBOT_PORT` | `0.0.0.0` / 8765 | `install.sh` Caddy arkasında `127.0.0.1` yapar |
| `DESKBOT_DISCOVERY` | 1 | Yerel ağda otomatik bulma (`install.sh` kapatır) |

### Dil
Türkçe ve İngilizce hazır: ayar sayfasından seç. Robot dili sunucuya bildirir; sunucu ses tanımayı, Claude'un
talimatlarını, sesi ve hazır cümleleri ona göre seçer, robotun kendi ekranları da dile uyar. Başka dil eklemek için
`server/server.py` içinde `SYSTEM_PROMPTS`, `PHRASES` ve `VOICES`'a, ayar sayfasına (`firmware/deskbot/web_page.h`) ve
cihazdaki metinlere (`L("…", "…")`) ekleme yapman yeterli.

---

## Sorun giderme
| Belirti | Bak |
|---|---|
| Ekranda "Sunucuya ulaşılamadı" | Adres/port/anahtar doğru mu? `sudo systemctl status deskbot caddy`; kayıtta `rejected connection` varsa anahtar yanlış |
| Dışarıdan 443'e bağlanılamıyor | Bulut güvenlik duvarı: Destination port 80/443, **Source Port Range boş**; sunucuda `sudo firewall-cmd --list-services` |
| Sertifika alınamıyor | 80 portu dışarıdan açık olmalı; `sudo journalctl -u caddy` |
| Servis başlamıyor (Permission denied) | Oracle Linux'ta SELinux: program `/opt` altında, ayar dosyası `/etc` altında olmalı (`install.sh` böyle kurar) |
| Robot her sese uyanıyor | `DESKBOT_VAD_MIN` artır; adı daha az yaygın bir adla değiştir |
| Adını söyleyince cevap vermiyor | `sudo journalctl -u deskbot -f` ile ne yazıya döküldüğüne bak; gerekirse `DESKBOT_WAKE` ile o yazımı ekle |
| Yüz ters | `LCD_ROTATION` 1 ↔ 3 |
| Ses cızırtılı | `SPEAKER_VOLUME` düşür (özellikle 1 W hoparlörde) |

---

## Ekran görüntülerini yeniden üretmek
SDL2 ve LovyanGFX (Arduino kütüphane yöneticisiyle) gerekir:
```sh
cd firmware/sim && ./build.sh && ./deskbot_sim out && python shots.py out ../../media/screenshots
```

## Site
`docs/` tanıtım sitesidir (düz HTML/CSS/JS, Türkçe ve İngilizce). Yayınlamak için GitHub'da Settings → Pages →
`main` dalı, `/docs` klasörü. Görseller robotun kendi 3D modelinden Blender render'ı; içlerindeki elektronikler gerçek
parçaların birebir kopyası değil, yaklaşık modeller.

## Bilinen / doğrulanmamış
- **Gerçek kartta henüz çalıştırılmadı.** S3 pinleri Waveshare'in şemasından ve örnek kodundan alındı. LCD ofseti (x=34),
  dönüş yönü, mikrofon kazancı ve ses seviyesi kartta ayarlanmalı.
- Robotun şifreli bağlantısı (kök sertifikalarla doğrulama) Mac'te sertifika zinciri kontrol edilerek doğrulandı, kartta denenmedi.
- Claude'lu gerçek gecikme henüz ölçülmedi (sunucu deneme modunda).
- Pil yüzdesi basit eğri (3,3 V = %0, 4,15 V = %100), kalibre edilmedi.
- Hareket eşikleri (sallama, 60° devrilme) masada ayarlanmalı; açılışta robot dik durmalı (dik duruş o an kaydedilir).
- 3D: kartın kenar kalınlığı (6,5 mm) çizimden tahmin; baskıdan önce kumpasla ölç.

## Lisans
Kod ve 3D modeller: [MIT](LICENSE). `firmware/tools/fonts/` içindeki Nunito fontu [SIL Open Font License](firmware/tools/fonts/OFL.txt) ile.
