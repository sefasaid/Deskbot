// === DESCRIPTION ===
// Fiyonk: DeskBot üst aksesuarı. Önden bakınca kurdele fiyonk; düz basılır, düğümün altında pim yuvası var.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: arka yüz tablada, düz yatık.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
bow_t      = 5;    // kanat kalınlığı
knot_t     = 7;    // düğüm kalınlığı
knot_w     = 12;
knot_h     = 15;
bow_cz     = 8;    // kanat merkezi yüksekliği
bow_lobe_x = 11;
bow_lobe_r = 6;
assert(bow_lobe_x + bow_lobe_r <= top_flat_x, "fiyonk kafanın düz üstünden taşıyor");
assert(bow_cz - 3 - (bow_lobe_r - 1.5) > 0, "fiyonk kanatları kafaya değiyor");
assert(acc_sock_d + 0.6 < knot_h && pin_w + pin_tol + 2 < knot_w, "pim yuvası düğüme sığmıyor");

// === MODULES ===
// === BOW / FİYONK (print flat, back face on bed) ===
module bow2d_lobes() {
    for (s = [-1, 1]) hull() {
        translate([s*4, bow_cz]) circle(r = 2.5);
        translate([s*bow_lobe_x, bow_cz + 3]) circle(r = bow_lobe_r);
        translate([s*(bow_lobe_x + 0.5), bow_cz - 3]) circle(r = bow_lobe_r - 1.5);
    }
}
module bow2d_knot() { translate([0, knot_h/2]) rrect(knot_w, knot_h, 3); }
module fiyonk() {
    difference() {
        union() {
            soft_extrude(bow_t) bow2d_lobes();
            soft_extrude(knot_t) bow2d_knot();
        }
        // fold lines on the lobes
        for (s = [-1, 1], e = [[bow_lobe_x + 2, bow_cz + 5], [bow_lobe_x + 2, bow_cz - 4]])
            hull() {
                translate([s*(knot_w/2 + 1), bow_cz, bow_t - 0.6]) cylinder(d = 0.9, h = 2, $fn = 12);
                translate([s*e[0], e[1], bow_t - 0.6]) cylinder(d = 0.9, h = 2, $fn = 12);
            }
        // pin socket in the knot's bottom edge
        edge_socket(knot_t);
    }
}

module acc_use() { flat_use(knot_t) fiyonk(); }

// === RENDER ===
part = "fiyonk"; // "fiyonk", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "fiyonk") fiyonk();
if (part == "view") robot(0, "stand", false) color(PINK) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
