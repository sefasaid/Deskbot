// === DESCRIPTION ===
// Kedi kulakları: DeskBot üst aksesuarı. Tepede ince bir taç bandı ve iki üçgen kedi kulağı.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: bant tablada, kulaklar dik.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
plate_len = 36;   // bant boyu (X)
ear_x     = 12;   // kulak taban merkezi
ear_base  = 13;   // kulak taban genişliği
ear_h     = 14;   // kulak yüksekliği
ear_lean  = 2.5;  // uç dışa kayması
ear_t     = 4;
plate_t   = 2.4;
assert(plate_len/2 <= top_flat_x && ear_x + ear_base/2 <= top_flat_x, "kafanın düz üstünden taşıyor");
assert(atan((ear_base/2 + ear_lean)/ear_h) < 45, "iç kenar 45° den yatık");

// === MODULES ===
module cat2d(sc = 1) {
    hull() {
        translate([-ear_base/2*sc, 0]) square([ear_base*sc, 0.01]);
        translate([ear_lean, ear_h*sc - 1.6]) circle(r = 1.6, $fn = 24);
    }
}
module kedi_kulaklari() {
    ear_set(plate_len, 9, plate_t)
    for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0])
        translate([ear_x, 0, plate_t - 0.3]) ear_solid(ear_t) {
            cat2d();
            translate([0, 2]) cat2d(0.6);
        }
}

module acc_use() { top_use() kedi_kulaklari(); }

// === RENDER ===
part = "kedi_kulaklari"; // "kedi_kulaklari", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "kedi_kulaklari") kedi_kulaklari();
if (part == "view") robot(0, "stand", false) color(BLACK) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
