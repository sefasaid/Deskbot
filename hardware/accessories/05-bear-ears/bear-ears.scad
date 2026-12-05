// === DESCRIPTION ===
// Ayı kulakları: DeskBot üst aksesuarı. Tepede bant ve iki yuvarlak ayıcık kulağı.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: bant tablada, kulaklar dik.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
plate_len = 36;
ear_x     = 13;
ear_r     = 6.5;
ear_cz    = 3.5;   // kulak merkezinin bant üstünden yüksekliği (alt yarım 45° içinde kalsın)
ear_t     = 4;
plate_t   = 2.4;
assert(ear_x + ear_r <= top_flat_x, "kafanın düz üstünden taşıyor");
assert(asin(ear_cz/ear_r) < 45, "kulağın alt yarısı 45° den yatık");

// === MODULES ===
module ayi_kulaklari() {
    ear_set(plate_len, 9, plate_t)
    for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0])
        translate([ear_x, 0, plate_t - 0.3]) ear_solid(ear_t) {
            intersection() { translate([0, ear_cz]) circle(r = ear_r, $fn = 64); translate([-20, 0]) square(40); }
            translate([0, ear_cz + 0.5]) circle(r = ear_r - 2.8, $fn = 48);
        }
}

module acc_use() { top_use() ayi_kulaklari(); }

// === RENDER ===
part = "ayi_kulaklari"; // "ayi_kulaklari", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "ayi_kulaklari") ayi_kulaklari();
if (part == "view") robot(0, "stand", false) color(BLACK) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
