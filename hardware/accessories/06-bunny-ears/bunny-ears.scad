// === DESCRIPTION ===
// Tavşan kulakları: DeskBot üst aksesuarı. Tepede bant ve iki uzun, hafif dışa eğik tavşan kulağı.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: bant tablada, kulaklar dik.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
plate_len = 32;
ear_x     = 8;
ear_a     = 5;     // yarı genişlik
ear_b     = 13;    // yarı yükseklik
ear_cz    = 10;    // elips merkezinin bant üstünden yüksekliği
ear_tilt  = 10;    // dışa eğim (derece)
ear_t     = 3.6;
plate_t   = 2.4;
assert(ear_x + ear_a + 4 <= top_flat_x, "kafanın düz üstünden taşıyor");

// === MODULES ===
module bunny2d(a, b) {
    intersection() {
        rotate(-ear_tilt) translate([0, ear_cz]) scale([a/b, 1]) circle(r = b, $fn = 64);
        translate([-20, 0]) square(60);
    }
}
module tavsan_kulaklari() {
    ear_set(plate_len, 9, plate_t)
    for (s = [-1, 1]) mirror([s < 0 ? 1 : 0, 0, 0])
        translate([ear_x, 0, plate_t - 0.3]) ear_solid(ear_t) {
            bunny2d(ear_a, ear_b);
            translate([0, 1.5]) bunny2d(ear_a - 2, ear_b - 3);
        }
}

module acc_use() { top_use() tavsan_kulaklari(); }

// === RENDER ===
part = "tavsan_kulaklari"; // "tavsan_kulaklari", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "tavsan_kulaklari") tavsan_kulaklari();
if (part == "view") robot(0, "stand", false) color(WHITE) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
