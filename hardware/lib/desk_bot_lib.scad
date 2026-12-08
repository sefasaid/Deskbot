// === DESCRIPTION ===
// desk_bot_lib.scad — ORTAK KÜTÜPHANE (tek başına geometri üretmez).
// Klasörlerdeki tüm .scad dosyaları bunu include eder:
//   hardware/body/, hardware/legs/<type>/, hardware/accessories/<NN-name>/
// Burada: tüm ölçüler, kabuk/taban, bacaklar, kulaklık, pim/tıpa, aksesuar arayüzü, robot().
//
// DeskBot: kulaklıklı, küp kafalı masaüstü robot oyuncak gövdesi (00-50.png referans
// stilinde). İçinde Waveshare ESP32-S3-LCD-1.47B (1.47" 172x320 ekranlı kart), 28 mm
// hoparlör (+ MAX98357A I2S amfi), INMP441 I2S mikrofon, LiPo pil, USB-C şarj modülü
// (TP4056 Type-C) ve mini sürgülü güç anahtarı bulunur. WiFi ile bir yapay zekâ
// servisine bağlanan, ekranında yüz ifadesi gösteren konuşan bir robot için.
//
// MODÜLER: kafa (shell) + taban (base) sabit; bacaklar ve aksesuarlar değiştirilebilir.
//   Bacak takımları : leg (ayakta, x2)  |  leg_sit (oturan, x2) — aynı kare pim yuvaları.
//   Yan yuvalar     : kulaklık (cup x2 + band) ya da boşsa plug_side (x2, gri tıpa).
//   Üst yuva        : pin ile hardware/accessories/ içindeki bir aksesuar ya da boşsa plug_top (gri tıpa).
//   Kulaklık bandı tepeden geçtiği için şapka/fiyonk ile birlikte takılmaz
//   (bandsız sadece cup takılabilir). Yeni aksesuar = altına pin yuvası
//   (pin_w+pin_tol x pin_d+pin_tol, acc_sock_d derin) olan herhangi bir parça.
//
// Parçalar (iki renk, tek renkli yazıcıyla basılabilsin diye ayrık):
//   shell (GRİ)  : üst kafa/gövde kabuğu. Önde ekran penceresi + çerçeve girintisi,
//                  arkada hoparlör ızgarası, yanlarda kulaklık pimleri. Altı açık.
//   base  (SİYAH): alt gövde bandı. İç dudak (lip) kabuğun içine girer, arkadan 2x M3
//                  vida ile tutturulur. Arkada USB-C şarj yuvası, solda anahtar, sağda konuşma tuşu, önde mikrofon deliği.
//   leg   (SİYAH, 2 adet) : ayakkabılı bacak, kare pim ile tabana takılır.
//   cup   (SİYAH, 2 adet) : kulaklık kulaklığı (ear cup), kabuk yanındaki damla pime oturur.
//   band  (SİYAH) : kulaklık bandı, uçları kulaklıkların üst yuvasına yapıştırılır.
//
// Design decisions:
//   - Ekran kartı yatay (landscape) durur; USB-C'si +X ucunda kalır ve içeride
//     kapalıdır. Programlama kart takılmadan önce yapılır, sonra OTA (WiFi) ile.
//     Şarj, ayrı TP4056 Type-C modülüyle arkadaki USB-C yuvasından olur; pil TP4056'nın B+/B-
//     ucuna, OUT+ anahtar üzerinden kartın BAT pinine gider (kartın kendi şarj devresi kullanılmaz, USB'si içeride).
//   - S3-1.47B ölçüleri Waveshare mekanik çiziminden (2026-02-04): PCB 36.37x20.32,
//     toplam kalınlık 7.55, aktif alan 32.35x17.39 (USB'nin ters yönüne ~0.97 kaymış),
//     4x M2 delik 32.00x16.32 aralıklı (arkada muhtemel somun/çıkıntı → raylarda boşluk).
//   - Kart, kabuğun ön iç duvarındaki iki dikey raya alttan kaydırılır, üstteki
//     durdurucuya dayanır (ekran camı ön duvara yaslanır). Sıcak silikonla sabitlenir.
//   - Kabuk dik basılır (açık alt tablada): tavan ~48 mm köprü olur (PLA kaldırır), üstteki
//     yuvarlatmalar desteksiz çıkar. Tabanın alt kenarı 45° pahlı (desteksiz).
//   - Kulaklık pimi damla (teardrop) kesitli: yatay pim desteksiz basılır ve kulaklık dönmez.
//   - Rayların ve çentiklerin altları 45° eğimli → kabuk tamamen desteksiz.
//
// Terminology → code:
//   "ekran kartı"        → board_len, board_h, board_t, board_rails()
//   "ekran penceresi"    → win_w, win_h, lcd_off_x, lcd_off_z
//   "ekran çerçevesi"    → bezel_w, bezel_h, bezel_depth
//   "hoparlör"           → spk_d, spk_depth, speaker_ring(), grille_holes()
//   "kulaklık"           → cup_r, cup_t, cup(), peg_r, peg_len
//   "kulaklık bandı"     → band_t, band_w, band_gap, band()
//   "aksesuar arayüzü"   → acc_socket(), acc_hub(), edge_socket(), top_use(), flat_use(), ear_plate()
//   "üst yuva / pim"     → pin_w, pin_d, pin_tol, acc_sock_d, top_beam_*, pin(), plug_top()
//   "yan yuva / tıpa"    → side_boss, side_depth, plug_side()
//   "oturan bacak"       → sit_h, thigh_out, foot_len, foot_h, leg_sit()
//   "önizleme"           → robot(ex, ls, er) { aksesuar_use(); }
//   "gövde ölçüleri"     → body_w, body_d, shell_h, base_h, corner_rv, top_rt
//   "bacaklar"           → leg_w, leg_d, leg_h, leg_x, leg()
//   "şarj yuvası"        → usbc_w, usbc_h, usbc_z
//   "güç anahtarı"       → sw_w, sw_h
//   "konuşma tuşu"       → btn_s, btn_z, btn_y, btn_hole_d (taban sağ yan, 6x6 tact)
//   "mikrofon deliği"    → mic_d, mic_z
//   "arka vidalar/somun" → screw_x, screw_z, screw_clear_d, nut_af, nut_t, pillar_w
//
// Common modifications:
//   Kartın gerçek ölçüsü farklı   → board_len/board_h/board_t (kumpasla ölç!)
//   Ekran kartta ortalı değil     → lcd_off_x / lcd_off_z (pencereyi kaydırır)
//   Daha büyük/küçük robot        → body_w, body_d, shell_h (assert'ler sığmayı kontrol eder)
//   Hoparlör çapı                 → spk_d (ızgara ve halka birlikte değişir)
//   Kulaklık oturması sıkı/gevşek → peg_tol
//   Kabuk-taban oturması          → tolerance
//
// Overall dimensions (assembled): ~64 x 44 x 79.5 mm (kulaklıklar dahil genişlik)
// Coordinate system: X = sağ/sol, -Y = ön (ekran yüzü), Z = yukarı, Z=0 tabla.
// NOTE: shell/base/leg/cup/band modülleri baskı yönelimindedir (assembly yönelimiyle
//   aynı: shell, base, leg). cup yüzü aşağıda (iç yüz tablada), band düz yatık basılır.
// Final review: (not yet run)

// === PRINT SETTINGS ===
// Printer: Anycubic Kobra X (0.4 nozzle; build volume assumed ≥ 250x250x250)
// Material: PLA (iç mekân oyuncak, en iyi köprü/sarkma ve ölçü doğruluğu)
//   shell: gri/açık gri PLA. base, leg x2, cup x2, band: siyah PLA.
// Layer Height: 0.16 mm (yüzey kalitesi için) — 0.2 mm de olur
// Walls/Perimeters: 4 (1.8 mm)
// Infill: 15% gyroid
// Supports: None required (overhang'ler ≤45°, kabuk tavanı ve kart rayı tepesi köprü)
// Orientation: shell açık alt tabla üstünde; base taban tablada; leg taban tablada;
//   cup iç (pim delikli) yüz tablada; band düz yatık.
// Notes: PLA 205-215C, tabla 60C. Köprü ayarları açık (bridge speed/fan) olmalı:
//   kabuk tavanı ~40-48 mm, ekran penceresi üstü 33 mm köprüdür (iç yüz biraz pürüzlü olabilir).
//   M3x6 imbus vida + M3 somun x2 (arka; baş kafaya gömülür, somunlar sütun yuvalarına üstten düşer). Elektronik: kart rayda + sıcak silikon; TP4056 platform
//   kılavuzlarında; hoparlör halkaya, INMP441 mikrofon deliğinin arkasına, amfi ve pil
//   çift taraflı bant/sıcak silikonla. Devirmeye karşı pil tabana yakın konmalı. Kulaklık bandı uçları ve pimler gerekirse bir damla yapıştırıcı.

// === PARAMETERS ===
// Printer settings
nozzle_diameter = 0.4;
layer_height    = 0.16;
build_x = 250; build_y = 250; build_z = 250;

// Body
body_w    = 52;    // gövde genişliği (X)
body_d    = 44;    // gövde derinliği (Y)
shell_h   = 44;    // gri üst kabuk yüksekliği
base_h    = 18;    // siyah alt bant yüksekliği
corner_rv = 8;     // dikey kenar yarıçapı
top_rt    = 6;     // üst kenar yuvarlatma
base_cb   = 2;     // taban alt kenar 45° pahı
ceil_t    = 2.0;   // tavan kalınlığı
floor_t   = 2.0;   // taban kalınlığı
lip_h     = 5;     // tabanın kabuğa giren dudağı
lip_t     = 1.8;   // dudak et kalınlığı

// ESP32-S3-LCD-1.47B board (Waveshare drawing; verify with calipers!)
board_len = 36.37; // PCB uzunluğu (USB-C hariç)
board_h   = 20.32; // PCB genişliği (dikey durur)
board_t   = 7.55;  // toplam: LCD camı önden → arka parçaların ucu (USB-C dahil)
board_edge_t = 6.5;// kısa kenarlarda raya giren kalınlık: LCD + PCB (ölç! çizimden tahmini)
usb_side  = 1;     // kartın USB-C ucu: +1 sağ, -1 sol (önden bakınca kabuk içi)
usb_notch = 11;    // USB-C konnektörü için ray boşluğu (dikey)
usb_over  = 1.6;   // USB-C'nin PCB ucundan taşması (çizim: 36.37 PCB, konnektör ~1.6 dışarıda)
usb_t     = 3.3;   // USB-C'nin PCB arkasından kalınlığı
board_tol = 0.3;   // kart-ray boşluğu (PLA'da 0.2 sıkı geldi)
hole_dx   = 2.41;  // M2 deliklerinin kısa kenardan uzaklığı
hole_dz   = 16.32; // M2 delikleri dikey aralığı
standoff_d = 4.0;  // delik etrafındaki arka çıkıntı (somun) için boşluk çapı
lcd_off_x = -0.965 * usb_side;  // aktif alan USB'nin ters yönüne kayık (çizim: 2.93 / 1.00 mm kenar)
lcd_off_z = 0;     // aktif alanın kart merkezine göre Z kayması
win_w     = 33.2;  // görünen ekran penceresi (aktif alan ~32.35 x 17.4)
win_h     = 18.2;
win_r     = 1.5;
face_z    = shell_h/2;  // ekran merkezi: gri kafanın tam ortası (kabuk tabanından)

// Bezel (çerçeve girintisi, 20.png'deki gibi)
bezel_w     = 40;
bezel_h     = 27;
bezel_r     = 4;
bezel_depth = 0.8;

// Board rails
rail_w    = 2.5;   // ray gövdesi kalınlığı (X)
rail_lip  = 1.5;   // kart arkasını tutan dudak (Y kalınlığı)
rail_over = 1.5;   // dudağın kartın üzerine binme miktarı (X)
cap_h     = 2;     // üst durdurucu kalınlığı

// Speaker (back)
spk_d      = 28;   // hoparlör çapı
spk_depth  = 5;    // hoparlör derinliği (bütçe hesabı için)
ring_h     = 2.5;  // hoparlör tutucu halka yüksekliği
ring_wall  = 1.8;
grille_d   = 2.0;  // ızgara delik çapı

// Ear cups / headband
cup_r     = 13;
cup_t     = 6;
cup_ch    = 1.5;   // dış kenar pahı
peg_r     = 2.5;   // damla pim yarıçapı
peg_len   = 4;     // kulaklık pimi boyu (yuva derinliği side_depth)
peg_tol   = 0.15;  // pim-delik boşluğu (sıkı geçme)
band_t    = 3;     // bant kalınlığı (radyal)
band_w    = 5;     // bant genişliği (Y)
band_gap  = 1.5;   // bant ile kafa arası boşluk
band_ins  = 5;     // bandın kulaklık yuvasına giren boyu

// Legs
leg_w   = 15;
leg_d   = 21;
leg_h   = 13;
leg_x   = 8.5;     // bacak merkezlerinin X konumu (±)
leg_r   = 4;
sole_h  = 3.5;
sole_ext = 0.8;    // taban (ayakkabı) taşması
toe     = 2;       // burun öne uzaması
lpeg_s  = 6;       // kare bacak pimi kenarı
lpeg_h  = 4.5;
boss_h  = 4;       // taban içi pim yuvası yükseltisi

// Electronics openings (base)
usbc_w   = 10;     // TP4056 Type-C yuvası
usbc_h   = 4.2;
usbc_pcb = 1.2;    // modül PCB kalınlığı (tabana oturur)
relief_w = 13.5;   // kablo kılıfı (overmold) için dış cep
relief_h = 7.5;
tp_w     = 17.5;   // TP4056 Type-C modül genişliği (+boşluk)
tp_l     = 28;     // modül platformu uzunluğu
embed    = 0.3;    // iç parçaların duvara gömülme payı

// Accessory mounts (değiştirilebilir aksesuar sistemi)
side_boss  = 3.2;   // yan yuva için iç kalınlaştırma
top_beam_w = 14;    // tavan altı kiriş genişliği (Y) — üst yuvaya derinlik verir
top_beam_t = 3;
pin_w      = 8;     // üst bağlantı pimi kesiti (X)
pin_d      = 4;     //                        (Y)
pin_tol    = 0.3;   // yuva = pim + pin_tol
acc_sock_d = 4.6;   // aksesuar altındaki pim yuvası derinliği

// Sitting legs
sit_h     = 10;    // uyluk yüksekliği (gövde bu kadar yükselir)
thigh_out = 14;    // uyluğun gövde önünden taşması
foot_len  = 9;
foot_h    = 17;    // yukarı bakan bot yüksekliği

plug_wall = 0.8;   // cep dibinde kalan et
sw_w     = 6;      // anahtar düğme yarığı
sw_h     = 3;
sw_wall  = 1.5;    // anahtar bölgesinde duvar
mic_d    = 2;
// Talk button (6x6 tact switch, right side of base, opposite the power switch)
btn_s     = 6;     // tact switch body (square)
btn_body_h = 3.5;  // body height (without stem)
btn_tol   = 0.2;   // pocket clearance per side
btn_hole_d = 4.2;  // stem hole (stem ~3.5 mm)
btn_skin  = 1.5;   // wall left in front of the switch body
btn_z     = 10;    // button center height (from table)
btn_y     = 0;     // button center front/back
mic_z    = 10;

// Cable channels: vertical C-clips on the inside of the head's side walls (behind the screen rails)
// carry the wires from the board's top pin row down into the body; notches in the body lip let them through.
cable_ch      = true;  // false = no channels/notches (as before)
ch_y          = -7.9;  // channel centre front/back (between the rails and the side socket boss)
ch_w          = 4.5;   // inside width (Y) — room for ~6 wires of ~1.2 mm
ch_d          = 3.0;   // inside depth from the wall (X)
ch_d_usb      = 1.6;   // shallower on the USB-C side so the connector slides past (one layer of wires)
ch_fin        = 1.35;  // fin thickness (3 perimeters)
ch_open       = 1.6;   // snap-in opening between the hooks (wire ~1.2 mm)
ch_top        = 34;    // channel top (shell frame), above the board's top pin row
notch_w       = 7.5;   // lip notch width (Y) for the wires to drop into the body

// Battery: 603040 LiPo (6 x 30 x 40) standing on edge, 40 along X, 30 up.
// Two U rails on the side walls of the base hold its short ends; it slides in
// from the top and rests on a ledge just above the TP4056 module.
bat_t     = 6;      // pil kalınlığı (Y)
bat_w     = 40;     // pil boyu (X)
bat_h     = 30;     // pil yüksekliği (Z)
bat_tol   = 0.3;    // her yanda boşluk (şişme payı dahil kalınlıkta 2x)
bat_y     = 8.5;    // pil merkezi (Y): tuş cebi ile vida sütunları arasında
bat_z     = 12;     // pil alt yüzü (tabandan), TP4056'nın üstü ~11.4
bat_fin   = 1.8;    // ray kanadı kalınlığı (4 çevre)
bat_grip  = 2.0;    // kanadın pil yüzüne binme miktarı (X)

// Back screws: M3x6 socket head (head flush in the shell) through the shell and the base lip into an M3 hex nut
// dropped from above into a slot in each pillar behind the lip.
screw_x       = 14;
screw_z       = 2.5;   // kabuk alt kenarından
screw_l       = 6;     // vida boyu, baş altından (M3x6 DIN 912 imbus)
screw_clear_d = 3.4;
head_d        = 5.5;   // M3 imbus baş çapı
head_h        = 3.0;   // M3 imbus baş yüksekliği
washer_d      = 7.0;   // M3 pul dış çapı (DIN 125)
washer_t      = 0.5;   // M3 pul kalınlığı
head_clear_d  = washer_d + 0.3;  // pul + baş yuvası (kafadaki boss'ta)
sboss_floor   = 1.6;   // pulun bastığı taban (kafa boss'u), 4 katman+
sboss_side    = 1.8;   // boss yan duvarı
sboss_gap     = 0.3;   // boss ile tabandaki pencere arası boşluk
pillar_d      = 6;     // dudak arkasındaki vida sütunu derinliği (Y)
nut_af        = 5.5;   // M3 somun anahtar ağzı (DIN 934)
nut_t         = 2.4;   // M3 somun kalınlığı
nut_tol       = 0.3;   // somun yuvası boşluğu (elle düşer, dönmez)
nut_front     = 0.8;   // pencere yüzü ile somun arasındaki et
pillar_w      = nut_af + nut_tol + 2*1.8;   // 9.6: somun yuvası + iki yanda 4 çevre

// === DERIVED CONSTANTS ===
extrusion_width = nozzle_diameter * 1.125;
wall    = extrusion_width * 4;      // 1.8 mm
fudge   = 0.01;
tolerance = 0.2;                    // PLA kayar geçme
ef_chamfer = 0.4;
$fn = $preview ? 32 : 64;

inner_w  = body_w - 2*wall;
inner_d  = body_d - 2*wall;
rt_in    = top_rt - wall;
y_front_in = -body_d/2 + wall;      // ön iç yüz
y_back_in  =  body_d/2 - wall;
lip_out_w = inner_w - 2*tolerance;  // dudak dış ölçüsü
lip_out_d = inner_d - 2*tolerance;
lip_out_r = corner_rv - wall - tolerance;
cav_w = lip_out_w - 2*lip_t;        // taban iç boşluğu
cav_d = lip_out_d - 2*lip_t;
cav_r = lip_out_r - lip_t;
base_back_t = body_d/2 - cav_d/2;   // tabanın arka et kalınlığı (dudak dahil)
board_z0 = face_z - lcd_off_z - board_h/2;
board_z1 = face_z - lcd_off_z + board_h/2;
board_cx = -lcd_off_x;
ring_ro  = spk_d/2 + 0.3 + ring_wall;
band_z0  = face_z + cup_r - band_ins;
total_h  = leg_h + base_h + shell_h + band_gap + band_t;
total_w  = body_w + 2*cup_t;
usbc_z   = floor_t + boss_h + usbc_pcb + usbc_h/2;   // tabandan (modül platform üstünde)

top_depth  = ceil_t + top_beam_t;                 // üst yuva derinliği (kafada)
side_depth = wall + side_boss - 0.6;              // yan yuva derinliği
pin_len    = (top_depth - 0.3) + (acc_sock_d - 0.3);
free_depth = inner_d - (board_t + tolerance + rail_lip) - spk_depth;

// === CONTRACTS ===
assert(screw_z - screw_clear_d/2 > 0.5 && screw_z + screw_clear_d/2 < lip_h - 0.5, "vida deliği dudak bandının dışına taşıyor");
assert((pillar_w - nut_af - nut_tol)/2 >= 4*extrusion_width - 0.01, "somun yuvası yan duvarı ince");

// battery placement
assert(bat_y + bat_t/2 + bat_tol + bat_fin <= cav_d/2 - pillar_d + bat_fin + 2 || bat_w/2 + bat_tol <= screw_x - pillar_w/2, "pil vida sütununa değer");
assert(bat_y + bat_t/2 + bat_tol <= cav_d/2 - pillar_d - 0.3, "pil gövdesi vida sütununa değer");
assert(bat_y - bat_t/2 - bat_tol - bat_fin >= btn_y + btn_s/2 + btn_tol + 0.05, "pil rayı konuşma tuşu cebine değer");
assert(bat_y - bat_t/2 - bat_tol - bat_fin >= ch_y + notch_w/2, "pil rayı kablo çentiğine değer");
assert(bat_z >= floor_t + boss_h + usbc_pcb + usbc_h - 0.5, "pil TP4056'ya oturur");
assert(bat_w/2 + bat_tol + 0.5 <= cav_w/2, "pil tabana sığmıyor");
// the head sits flush: its seat is head_h inside the back face, in the base lip
// Screw stack, back to front: head + washer sunk flush in a boss on the head's
// inner back wall; the washer bears on the boss floor, so the screw clamps the head
// to the base. The boss drops into a window in the base lip and pillar; the nut
// sits in the pillar right behind that window.
head_seat_y = body_d/2 - head_h - washer_t;    // pulun oturduğu yüz (kafa boss tabanı)
sboss_in_y  = head_seat_y - sboss_floor;       // boss iç yüzü
sboss_w     = head_clear_d + 2*sboss_side;     // boss genişliği (X)
sboss_h     = screw_z + head_clear_d/2 + sboss_side;   // boss yüksekliği (kabuk altından)
win_y       = sboss_in_y - sboss_gap;          // tabandaki pencerenin iç yüzü
nut_y0      = win_y - nut_front;               // somun yuvası ön yüzü
assert(sboss_in_y < y_back_in - 1.0, "boss arka duvardan kalın değil");
assert(nut_y0 - nut_t - nut_tol >= cav_d/2 - pillar_d + 0.8, "somun yuvası sütunun arkasına çok yakın");
assert(head_seat_y - screw_l <= nut_y0 - nut_t - nut_tol, "vida somunun tamamından geçmiyor");
assert(head_seat_y - screw_l >= cav_d/2 - pillar_d, "vida sütunun arkasından taşar (pile değer)");
assert(sboss_h < face_z - ring_ro - 0.3 || screw_x - sboss_w/2 > sqrt(max(0, ring_ro*ring_ro - pow(face_z - sboss_h, 2))) + 0.3, "boss hoparlör halkasına çarpar");
// ekran (aktif alan) kafanın tam ortasında: yatayda kart kaydırılarak, dikeyde face_z ile
assert(abs(board_cx + lcd_off_x) < 0.001, "aktif alan yatayda ortalı değil");
assert(!cable_ch || ch_y - ch_w/2 - ch_fin > y_front_in + board_edge_t + board_tol + rail_lip + 0.3, "kablo kanalı ekran rayına çarpar");
assert(!cable_ch || ch_y + ch_w/2 + ch_fin < -(peg_r + 2.2) + 0.5, "kablo kanalı yan yuva çıkıntısına çarpar");
assert(!cable_ch || ch_top < shell_h - ceil_t - rt_in, "kablo kanalı tavan yuvarlatmasına çarpar");
assert(!cable_ch || inner_w/2 - (ch_d_usb + ch_fin) > abs(board_cx + usb_side*(board_len/2 + usb_over)) + 0.3, "USB tarafındaki kablo kanalı USB-C'nin yoluna giriyor");
assert(!cable_ch || notch_w >= ch_w + 2*ch_fin, "dudak çentiği kanaldan dar");
assert(abs(face_z - shell_h/2) < 0.001, "ekran dikeyde ortalı değil");
assert(board_len + 2*(board_tol + rail_w) + 2*abs(board_cx) < inner_w, "ekran kartı kabuğa sığmıyor");
assert(usb_over + board_tol < rail_w - 0.4, "USB-C kanalı rayı deliyor");
assert(usb_notch/2 > 8.94/2 + board_tol, "USB-C kanalı konnektörden dar");
assert(face_z + bezel_h/2 < shell_h - top_rt, "çerçeve üst yuvarlatmaya taşıyor");
assert(face_z - bezel_h/2 > 3, "çerçeve kabuk altına çok yakın");
// ray dudağı kartın alt kenarından en fazla 2 mm yukarıda başlayabilir (45° pahlı alt yüz)
assert(lip_h + 0.5 + board_edge_t + board_tol + rail_lip < board_z0 + 2, "kart rayları taban dudağına çarpar");
assert(board_edge_t <= board_t, "kenar kalınlığı toplamdan büyük olamaz");
assert(board_z1 + board_tol + cap_h < shell_h - ceil_t - rt_in, "kart durdurucusu tavana çarpar");
assert(face_z - ring_ro > lip_h + 0.5, "hoparlör halkası dudağa çarpar");
assert(face_z + spk_d/2 < shell_h - ceil_t - rt_in + 0.01, "hoparlör tavan yuvarlatmasına çarpar");
assert(cup_r <= body_d/2 - corner_rv, "kulaklık yan düz yüzeye sığmıyor");
assert(face_z + cup_r < shell_h - top_rt, "kulaklık üst yuvarlatmaya taşıyor");
assert(band_gap + band_t < cup_t - 1, "bant kulaklık kalınlığına sığmıyor");
assert(free_depth >= 25, "pil/amfi için orta boşluk < 25 mm");
assert(cav_w >= 40 && cav_d - pillar_d >= 30, "40x30 pil sütunların önüne sığmıyor");
assert(screw_x - pillar_w/2 >= tp_w/2, "vida sütunu TP4056 modülüne çarpar");
assert(base_back_t - plug_wall > 0, "USB cebi derinliği negatif");
assert(btn_z - (btn_s/2 + btn_tol) > floor_t + base_cb, "konuşma tuşu taban pahına çarpar");
assert(btn_z + (btn_s/2 + btn_tol) < base_h - 1, "konuşma tuşu kabuk kenarına çok yakın");
assert(abs(btn_y) + btn_s/2 + btn_tol < body_d/2 - corner_rv, "konuşma tuşu yan düz yüzeye sığmıyor");
assert(cav_w/2 - btn_body_h + (body_w/2 - cav_w/2 - btn_skin) > leg_x + (lpeg_s + 4)/2 + 0.5, "tuş gövdesi bacak yuvasına çarpar");
assert(leg_x - leg_w/2 > 0.5, "bacaklar birbirine değiyor");
assert(leg_x + leg_w/2 + sole_ext < body_w/2 - base_cb, "bacak tabandan taşıyor");
assert(lpeg_h + 0.3 + 1.0 <= floor_t + boss_h, "bacak pim yuvası tabanı deliyor");
assert(peg_len + 0.3 <= side_depth, "kulaklık pimi yan yuvaya sığmıyor");
assert(peg_r + 2.2 < -(y_front_in + board_t + tolerance + rail_lip), "yan yuva kart raylarına çarpar");
assert(top_beam_w/2 < y_back_in - ring_h, "tavan kirişi hoparlör halkasına çarpar");
assert(foot_len < thigh_out - 1, "oturan bot gövde önüne çarpar");
assert(total_h < build_z && total_w < build_x, "yazıcı hacmini aşıyor");
echo(total_w = total_w, total_d = body_d, total_h = total_h);
echo(free_depth_mm = free_depth, base_cavity = [cav_w, cav_d, base_h - floor_t + lip_h]);

// === HELPERS ===
module rrect(w, h, r) {
    offset(r = r) square([w - 2*r, h - 2*r], center = true);
}

// rounded box: vertical edges rv, top edge fillet rt (0 = sharp), bottom 45° chamfer cb
module rbox(w, d, h, rv, rt = 0, cb = 0) {
    hull() for (sx = [-1, 1], sy = [-1, 1])
        translate([sx*(w/2 - rv), sy*(d/2 - rv), 0]) {
            if (cb > 0) cylinder(r1 = rv - cb, r2 = rv, h = cb + fudge);
            translate([0, 0, cb]) cylinder(r = rv, h = h - cb - rt);
            if (rt > 0)
                translate([0, 0, h - rt]) rotate_extrude()
                    intersection() {
                        translate([rv - rt, 0]) circle(r = rt);
                        translate([0, -rt]) square([rv, 2*rt]);
                    }
        }
}

// teardrop 2D, point facing -Y (support-free when the hole/peg axis is horizontal)
module teardrop2d(r) {
    union() { circle(r = r); rotate(225) square(r); }
}

// 2D profile (u,v) extruded along +Y from y0, u→X, v→Z
module yprism(y0, len) {
    translate([0, y0 + len, 0]) rotate([90, 0, 0]) linear_extrude(len) children();
}

// === SHELL (gray) ===
module board_rails() {
    yb = y_front_in + board_edge_t + board_tol;      // board back plane at the short edges
    ye = yb + rail_lip;                              // rail back face
    dep = ye - y_front_in;
    z0 = lip_h + 0.5;
    for (s = [-1, 1]) {
        xe = board_cx + s*(board_len/2 + board_tol);           // slot end
        xo = board_cx + s*(board_len/2 + board_tol + rail_w);  // rail outer
        xi = board_cx + s*(board_len/2 - rail_over);           // lip inner
        xa = min(xo, xi); xb = max(xo, xi);
        difference() {
            // whole L block with 45° chamfered underside into the front wall
            hull() {
                translate([xa, y_front_in - embed, z0]) cube([xb - xa, fudge, board_z1 + board_tol + cap_h - z0]);
                translate([xa, y_front_in - embed, z0 + dep]) cube([xb - xa, dep + embed, board_z1 + board_tol + cap_h - z0 - dep]);
            }
            // board slot (front wall → board back), below the cap
            sx0 = min(xe, xi) - fudge; sx1 = max(xe, xi) + fudge;
            translate([sx0, y_front_in - 1, -1]) cube([sx1 - sx0, 1 + board_edge_t + board_tol, board_z1 + board_tol + 1]);
            // clearance through the lip for the parts behind the M2 holes (teardrop, point up)
            for (sz = [-1, 1])
                yprism(yb - fudge, rail_lip + 2*fudge)
                    translate([board_cx + s*(board_len/2 - hole_dx), face_z - lcd_off_z + sz*hole_dz/2])
                        rotate(180) teardrop2d(standoff_d/2 + board_tol);
            // USB-C notch on the usb side (through rail and lip), with 45° roof
            // USB-C sits on the back of the PCB and sticks out past its end, so it needs a
            // channel open from the bottom: the board slides in from below.
            if (s == usb_side) {
                cx0 = min(xi, xe + s*(usb_over + board_tol)) - fudge;
                cx1 = max(xi, xe + s*(usb_over + board_tol)) + fudge;
                translate([cx0, y_front_in + board_edge_t - 0.5, -1])
                    cube([cx1 - cx0, usb_t + board_tol + 1, face_z - lcd_off_z + usb_notch/2 + 1]);
            }
            if (s == usb_side) {
                nx0 = min(xi, xo) - fudge; nx1 = max(xi, xo) + fudge;
                hull() {
                    translate([nx0, y_front_in - 1, face_z - lcd_off_z - usb_notch/2]) cube([nx1 - nx0, fudge, usb_notch]);
                    translate([nx0, ye + fudge, face_z - lcd_off_z - usb_notch/2]) cube([nx1 - nx0, fudge, usb_notch + dep + 1]);
                }
            }
        }
    }
}

// vertical C-channel on each inner side wall, opening faces the inside; 45° chamfered underside
module ch_profile(xw, dep) {
    hook = (ch_w - ch_open)/2;
    for (sy = [-1, 1]) {
        translate([xw - dep - embed, sy > 0 ? ch_y + ch_w/2 : ch_y - ch_w/2 - ch_fin]) square([dep + 2*embed, ch_fin]);   // fin
        translate([xw - dep - embed, sy > 0 ? ch_y + ch_open/2 : ch_y - ch_w/2]) square([ch_fin, hook]);                 // hook
    }
}
module cable_channels() {
    z0 = lip_h + 0.5;
    xw = inner_w/2;                    // wall inner face
    for (s = [-1, 1]) let(dep = (s == usb_side ? ch_d_usb : ch_d) + ch_fin) mirror([s < 0 ? 1 : 0, 0, 0])
        intersection() {
            translate([0, 0, z0]) linear_extrude(ch_top - z0) ch_profile(xw, dep);
            // 45° underside: the fins grow out of the wall
            hull() {
                translate([xw - embed, ch_y - ch_w, z0]) cube([2*embed, 2*ch_w, fudge]);
                translate([xw - dep - 1, ch_y - ch_w, z0 + dep + 1]) cube([dep + 1 + 2*embed, 2*ch_w, ch_top - z0 - dep - 1]);
            }
        }
}

module speaker_ring() {
    translate([0, y_back_in - ring_h, face_z]) rotate([-90, 0, 0])
        difference() {
            cylinder(r = ring_ro, h = ring_h + fudge);
            translate([0, 0, -fudge]) cylinder(r = spk_d/2 + 0.3, h = ring_h + 3*fudge);
        }
}

module grille_holes() {
    pts = concat([[0, 0]],
                 [for (a = [0:60:359])  [4.5*cos(a), 4.5*sin(a)]],
                 [for (a = [15:30:374]) [8.5*cos(a), 8.5*sin(a)]],
                 [for (a = [0:20:359])  [12*cos(a), 12*sin(a)]]);
    for (p = pts)
        translate([p[0], y_back_in - 1, face_z + p[1]]) rotate([-90, 0, 0])
            cylinder(d = grille_d, h = wall + 2, $fn = 16);
}

// side sockets for the ear cups (empty → plug_side)
module side_bosses() {
    for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0])
        translate([body_w/2 - wall - side_boss, 0, face_z])
            rotate([90, 0, 90]) linear_extrude(side_boss + wall/2) teardrop2d(peg_r + 2.2);
}
module side_sockets() {
    for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0])
        translate([body_w/2 - side_depth, 0, face_z])
            rotate([90, 0, 90]) linear_extrude(side_depth + 1) teardrop2d(peg_r + peg_tol);
}
// beam under the ceiling: gives the top socket depth and halves the ceiling bridge
module top_beam() {
    intersection() {
        translate([-body_w/2, -top_beam_w/2, shell_h - top_depth]) cube([body_w, top_beam_w, top_depth]);
        rbox(body_w, body_d, shell_h, corner_rv, top_rt);
    }
}
module top_socket() {
    translate([-(pin_w + pin_tol)/2, -(pin_d + pin_tol)/2, shell_h - top_depth - 1])
        cube([pin_w + pin_tol, pin_d + pin_tol, top_depth + 2]);
}

module shell() {
    difference() {
        union() {
            difference() {
                rbox(body_w, body_d, shell_h, corner_rv, top_rt, ef_chamfer);
                translate([0, 0, -fudge])
                    rbox(inner_w, inner_d, shell_h - ceil_t + fudge, corner_rv - wall, rt_in);
            }
            board_rails();
            speaker_ring();
            side_bosses();
            top_beam();
            if (cable_ch) cable_channels();
            // screw bosses on the inner back wall (start on the bed, flat top)
            for (s = [-1, 1])
                translate([s*screw_x - sboss_w/2, sboss_in_y, 0])
                    cube([sboss_w, y_back_in - sboss_in_y + embed, sboss_h]);
        }
        // bezel recess
        yprism(-body_d/2 - 1, 1 + bezel_depth)
            translate([0, face_z]) rrect(bezel_w, bezel_h, bezel_r);
        // screen window
        yprism(-body_d/2 - 1, wall + 2)
            translate([0, face_z]) rrect(win_w, win_h, win_r);
        grille_holes();
        side_sockets();
        top_socket();
        // back screw pockets: washer + head sunk flush, washer seat = boss floor;
        // M3 clearance through the floor. Open at the bottom edge.
        for (s = [-1, 1]) {
            yprism(head_seat_y, body_d/2 - head_seat_y + 1) translate([s*screw_x, screw_z])
                circle(d = head_clear_d, $fn = 48);
            yprism(sboss_in_y - 1, sboss_floor + 2) translate([s*screw_x, screw_z])
                circle(d = screw_clear_d, $fn = 22);
        }
    }
}

// === BASE (black) ===
module base() {
    difference() {
        union() {
            rbox(body_w, body_d, base_h, corner_rv, 0, base_cb);
            translate([0, 0, base_h - fudge])
                linear_extrude(lip_h + fudge) rrect(lip_out_w, lip_out_d, lip_out_r);
        }
        // cavity
        translate([0, 0, floor_t])
            linear_extrude(base_h + lip_h) rrect(cav_w, cav_d, cav_r);
    }
}

// U rails for the battery on both side walls; undersides chamfered 45° to the wall
module battery_rails() {
    xw  = cav_w/2;                                  // side wall inner face
    xb  = bat_w/2 + bat_tol;                        // battery end (+clearance)
    gap = bat_t + 2*bat_tol;
    dep = xw - xb + bat_grip;                       // rail depth from the wall
    for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0]) intersection() {
        union() {
            // two fins
            for (fy = [bat_y - gap/2 - bat_fin, bat_y + gap/2])
                translate([xw - dep, fy, floor_t]) cube([dep + embed, bat_fin, base_h + lip_h - floor_t - 0.5]);
            // ledge the battery stands on
            translate([xb - 0.01 - (xb - (xw - dep)), bat_y - gap/2 - embed, floor_t])
                cube([xw - (xw - dep) + embed, gap + 2*embed, bat_z - floor_t]);
        }
        // 45° underside: zero depth at the wall at z0, full depth dep higher up
        hull() {
            translate([xw - embed, bat_y - 10, bat_z - dep - 1.5 - embed]) cube([2*embed, 20, fudge]);
            translate([xw - dep - 1, bat_y - 10, bat_z - 0.5]) cube([dep + 1 + 2*embed, 20, base_h + lip_h]);
        }
    }
}

module base_full(talk_button = true) {   // false = hands-free version (no button hole)
    difference() {
        union() {
            base();
            // leg peg bosses
            for (s = [-1, 1])
                translate([s*leg_x - (lpeg_s + 4)/2, -(lpeg_s + 4)/2, floor_t - embed])
                    cube([lpeg_s + 4, lpeg_s + 4, boss_h + embed]);
            // TP4056 platform (same height as leg bosses) + side guides
            translate([-tp_w/2 - 1.2, cav_d/2 - tp_l, floor_t - embed])
                cube([tp_w + 2.4, tp_l + embed, boss_h + embed]);
            for (s = [-1, 1])
                translate([s*(tp_w/2 + 0.6) - 0.6, cav_d/2 - tp_l, floor_t])
                    cube([1.2, tp_l + embed, boss_h + 1.5]);
            battery_rails();
            // screw pillars behind the lip
            for (s = [-1, 1])
                translate([s*screw_x - pillar_w/2, cav_d/2 - pillar_d, floor_t - embed])
                    cube([pillar_w, pillar_d + embed, base_h + lip_h - 0.5 - floor_t]);
        }
        // leg peg sockets (from below, entry chamfer)
        for (s = [-1, 1]) translate([s*leg_x, 0, 0]) {
            translate([-(lpeg_s + 0.4)/2, -(lpeg_s + 0.4)/2, -fudge])
                cube([lpeg_s + 0.4, lpeg_s + 0.4, lpeg_h + 0.3 + fudge]);
            translate([0, 0, -fudge]) linear_extrude(0.6, scale = (lpeg_s + 0.4)/(lpeg_s + 1.6))
                square(lpeg_s + 1.6, center = true);
        }
        // windows in the lip + pillar top for the head's screw bosses
        for (s = [-1, 1])
            translate([s*screw_x - sboss_w/2 - sboss_gap, win_y, base_h])
                cube([sboss_w + 2*sboss_gap, lip_out_d/2 - win_y + 1, lip_h + 1]);
        // M3 clearance holes through the pillars
        for (s = [-1, 1])
            translate([s*screw_x, win_y + 1, base_h + screw_z]) rotate([90, 0, 0])
                cylinder(d = screw_clear_d, h = 1 + pillar_d + 1, $fn = 22);
        // lower part of the washer/head pocket: the pocket dips below the head's
        // bottom edge into the band top
        for (s = [-1, 1])
            translate([s*screw_x, head_seat_y, base_h + screw_z]) rotate([-90, 0, 0])
                cylinder(d = head_clear_d, h = body_d/2 - head_seat_y + 1, $fn = 48);
        // M3 nut slots: hex with flats on the sides (can't turn), point down
        // (self-supporting V floor), open to the pillar top so the nut drops in
        for (s = [-1, 1])
            translate([s*screw_x, nut_y0, base_h + screw_z]) rotate([90, 0, 0])
                linear_extrude(nut_t + nut_tol) hull() {
                    rotate(90) circle(r = (nut_af + nut_tol)/sqrt(3), $fn = 6);
                    translate([-(nut_af + nut_tol)/2, 0]) square([nut_af + nut_tol, lip_h + 2]);
                }
        // USB-C charge port (back center) + outside overmold relief
        yprism(body_d/2 - base_back_t - 1, base_back_t + 2)
            translate([0, usbc_z]) rrect(usbc_w, usbc_h, 1.5);
        yprism(cav_d/2 + plug_wall, base_back_t)
            translate([0, usbc_z]) rrect(relief_w, relief_h, 2);
        // slide switch (left side): thin the wall from inside, then knob slot
        translate([-body_w/2 + sw_wall, -(sw_w + 6)/2, floor_t + 2])
            cube([body_w/2 - sw_wall - cav_w/2 + 1, sw_w + 6, sw_h + 4]);
        translate([-body_w/2 - 1, -sw_w/2, floor_t + 4]) cube([sw_wall + 2, sw_w, sw_h]);
        // talk button (right side): pocket for the 6x6 switch from inside + stem hole (teardrop, point up)
        if (talk_button) translate([cav_w/2 - 1, btn_y - (btn_s/2 + btn_tol), btn_z - (btn_s/2 + btn_tol)])
            cube([body_w/2 - btn_skin - cav_w/2 + 1, btn_s + 2*btn_tol, btn_s + 2*btn_tol]);
        if (talk_button) translate([body_w/2 - btn_skin - fudge, btn_y, btn_z])
            rotate([90, 0, 90]) linear_extrude(btn_skin + 1) teardrop2d(btn_hole_d/2);
        // lip notches under the head's cable channels
        if (cable_ch) for (s = [-1, 1])
            translate([s > 0 ? cav_w/2 - 1 : -lip_out_w/2 - 1, ch_y - notch_w/2, base_h])
                cube([lip_out_w/2 - cav_w/2 + 2, notch_w, lip_h + 1]);
        // mic hole (front)
        translate([0, -body_d/2 - 1, mic_z]) rotate([-90, 0, 0])
            cylinder(d = mic_d, h = base_back_t + 2, $fn = 16);
    }
}

// === LEGS ===
module leg_peg(z) {
    translate([0, 0, z - fudge]) hull() {
        translate([-lpeg_s/2, -lpeg_s/2, 0]) cube([lpeg_s, lpeg_s, lpeg_h - 0.6]);
        translate([-lpeg_s/2 + 0.6, -lpeg_s/2 + 0.6, 0]) cube([lpeg_s - 1.2, lpeg_s - 1.2, lpeg_h]);
    }
}

// Standing leg (black, print 2)
module leg() {
    union() {
        translate([0, -toe/2, 0])
            rbox(leg_w + 2*sole_ext, leg_d + 2*sole_ext + toe, sole_h, leg_r, 0, ef_chamfer);
        translate([0, 0, sole_h - fudge]) rbox(leg_w, leg_d, leg_h - sole_h + fudge, leg_r);
        leg_peg(leg_h);
    }
}

// Sitting leg (black, print 2): thigh under the body, boot rising in front
thigh_back = body_d/2 - base_cb;   // uyluk gövdenin arkasına kadar uzanır (devrilmez)
thigh_len = thigh_back + body_d/2 + thigh_out;
module leg_sit() {
    union() {
        translate([0, thigh_back - thigh_len/2, 0]) rbox(leg_w, thigh_len, sit_h, leg_r, 2, ef_chamfer);
        translate([0, -(body_d/2 + thigh_out) + foot_len/2, 0])
            rbox(leg_w + 2*sole_ext, foot_len, foot_h, leg_r, 3, ef_chamfer);
        leg_peg(sit_h);
    }
}

// === EAR CUP (black, print 2) — print frame: outer face on bed, peg up ===
module cup() {
    union() {
        difference() {
            rotate_extrude($fn = 96)
                polygon([[0, 0], [cup_r - cup_ch, 0], [cup_r, cup_ch], [cup_r, cup_t], [0, cup_t]]);
            // headband slot at top (+Y = up in use)
            translate([-(band_w + 0.4)/2, cup_r - band_ins - 0.4, cup_t - band_gap - band_t - 0.2])
                cube([band_w + 0.4, band_ins + 2, band_t + 0.4]);
            // cushion ring groove on outer face (bed side)
            translate([0, 0, -fudge])
                difference() {
                    cylinder(r = cup_r - 3.5, h = 0.6, $fn = 96);
                    translate([0, 0, -fudge]) cylinder(r = cup_r - 5, h = 1, $fn = 96);
                }
        }
        // teardrop peg (point toward -Y = down in use) into the head's side socket
        translate([0, 0, cup_t - fudge]) linear_extrude(peg_len + fudge) teardrop2d(peg_r);
    }
}

// === HEADBAND (black) ===
module head_sil() {
    hull() {
        translate([-body_w/2, -50]) square([body_w, 50 + shell_h - top_rt]);
        for (s = [-1, 1]) translate([s*(body_w/2 - top_rt), shell_h - top_rt]) circle(r = top_rt, $fn = 64);
    }
}
module band2d() {
    intersection() {
        difference() {
            offset(r = band_gap + band_t) head_sil();
            offset(r = band_gap) head_sil();
        }
        translate([-200, band_z0]) square([400, 200]);
    }
}
module band() { linear_extrude(band_w) translate([0, -band_z0]) band2d(); }

// === TOP CONNECTOR PIN / PLUGS ===
module pin_body() {   // use frame: vertical, centered in XY, z 0..pin_len
    hull() {
        translate([-pin_w/2, -pin_d/2, 0.5]) cube([pin_w, pin_d, pin_len - 1]);
        translate([-pin_w/2 + 0.5, -pin_d/2 + 0.5, 0]) cube([pin_w - 1, pin_d - 1, pin_len]);
    }
}
module pin() { translate([0, pin_len, pin_d/2]) rotate([90, 0, 0]) pin_body(); }   // lies flat
module plug_top() {   // fills the empty top socket, flush (gray)
    hull() {
        translate([-pin_w/2, -pin_d/2, 0.4]) cube([pin_w, pin_d, top_depth - 0.5]);
        translate([-pin_w/2 + 0.4, -pin_d/2 + 0.4, 0]) cube([pin_w - 0.8, pin_d - 0.8, top_depth - 0.1]);
    }
}
module plug_side() {  // fills an empty side socket, flush (gray, print 2)
    linear_extrude(side_depth - 0.1) teardrop2d(peg_r);
}

// === ACCESSORY INTERFACE ===
// Üst aksesuar kuralı: aksesuarın altında pin yuvası (acc_socket) olmalı, alt yüzü z=0'da
// düz olmalı ve kafanın düz tepesine sığmalı (|x| <= top_flat_x, |y| <= top_flat_y).
top_flat_x = body_w/2 - top_rt;
top_flat_y = body_d/2 - top_rt;
hub_w = pin_w + pin_tol + 3.2;
hub_d = pin_d + pin_tol + 3.2;
hub_h = acc_sock_d + 1.2;

module acc_socket() {    // cutter: bottom-centred at origin, long axis X
    translate([-(pin_w + pin_tol)/2, -(pin_d + pin_tol)/2, -fudge])
        cube([pin_w + pin_tol, pin_d + pin_tol, acc_sock_d + fudge]);
}
module acc_hub(h = hub_h) { rbox(hub_w, hub_d, h, 1.5, 0, ef_chamfer); }
// flat-printed accessories: 2D drawn in (x, up), extruded t; socket in the bottom edge
module edge_socket(t) {
    translate([-(pin_w + pin_tol)/2, -fudge, t/2 - (pin_d + pin_tol)/2])
        cube([pin_w + pin_tol, acc_sock_d + fudge, pin_d + pin_tol]);
}
module top_use()   { translate([0, 0, shell_h]) children(); }
module flat_use(t) { translate([0, 0, shell_h]) multmatrix([[1, 0, 0, 0], [0, 0, -1, t/2], [0, 1, 0, 0], [0, 0, 0, 1]]) children(); }
module soft_extrude(h, ch = 1) {
    translate([0, 0, 0]) linear_extrude(0.3) offset(delta = -0.3) children();
    translate([0, 0, 0.3 - fudge]) linear_extrude(h - ch - 0.3 + fudge) children();
    for (i = [0:3]) translate([0, 0, h - ch + i*ch/4 - fudge])
        linear_extrude(ch/4 + fudge) offset(r = -(i + 1)*ch/4) children();
}
// 3D drop (ball with a 45° cone underneath) — support-free "ball" for tips/pompoms
module drop3d(r) {
    rotate_extrude($fn = 48) intersection() {
        teardrop2d(r);
        translate([0, -2*r]) square([r + 1, 4*r]);
    }
}
// ear sets: plate across the head top + centre hub with the pin socket
module ear_plate(len, wid = 9, t = 2.4) {
    rbox(len, wid, t, wid/2 - 0.5, 0, ef_chamfer);
    acc_hub();
}
module ear_set(len, wid = 9, t = 2.4) {   // plate + children (ears) − pin socket
    difference() { union() { ear_plate(len, wid, t); children(); } acc_socket(); }
}
// one ear standing in the XZ plane, thickness t (Y); children(0) = outline 2D, children(1) = front recess 2D
module ear_solid(t, recess = 0.8) {
    difference() {
        rotate([90, 0, 0]) linear_extrude(t, center = true) children(0);
        if ($children > 1)
            translate([0, -t/2 + recess, 0]) rotate([90, 0, 0]) linear_extrude(2) children(1);
    }
}

// === PLACEMENT (shell frame unless noted) ===
function z_base_of(ls) = ls == "sit" ? sit_h : leg_h;
module cup_use(s) {
    mirror([s < 0 ? 1 : 0, 0, 0])
        translate([body_w/2 + cup_t, 0, face_z])
            multmatrix([[0, 0, -1, 0], [-1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 0, 1]]) cup();
}
module band_use() { translate([0, band_w/2, 0]) rotate([90, 0, 0]) linear_extrude(band_w) band2d(); }
module pin_use()  { translate([0, 0, shell_h - top_depth + 0.3]) pin_body(); }
module plug_top_use() { translate([0, 0, shell_h - top_depth + 0.1]) plug_top(); }
module plug_side_use(s) {
    mirror([s < 0 ? 1 : 0, 0, 0]) translate([body_w/2 + 0.01, 0, face_z]) rotate([90, 0, -90]) plug_side();
}


BLACK = "#222"; GRAY = "#9a9a9a"; PINK = "#e87aa4"; RED = "#c0392b"; WHITE = "#eee"; GOLD = "#d4a017";

// Whole robot for previews. Children (if any) = top accessory in shell frame (use top_use / flat_use).
module robot(ex = 0, ls = "stand", er = false) {
    zb = z_base_of(ls);
    zs = zb + base_h;
    for (s = [-1, 1]) color(BLACK) translate([s*leg_x, 0, -ex]) { if (ls == "sit") leg_sit(); else leg(); }
    color(BLACK) translate([0, 0, zb]) base_full();
    translate([0, 0, zs + ex]) {
        color(GRAY) shell();
        if (er) color(BLACK) {
            for (s = [-1, 1]) translate([s*ex, 0, 0]) cup_use(s);
            translate([0, 0, ex]) band_use();
        } else color(GRAY) for (s = [-1, 1]) plug_side_use(s);
        if ($children == 0) color(GRAY) plug_top_use();
        else {
            color("#555") translate([0, 0, ex]) pin_use();
            translate([0, 0, 2*ex]) children();
        }
    }
}
