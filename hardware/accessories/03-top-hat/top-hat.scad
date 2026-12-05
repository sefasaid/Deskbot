// === DESCRIPTION ===
// Silindir şapka: DeskBot üst aksesuarı. Klasik silindir şapka; kenar tablada basılır.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: kenar (brim) tablada, dik.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
hat_brim_r = 15;
hat_brim_t = 2;
hat_r      = 10.5;
hat_h      = 17;
hat_band_h = 4;
assert(hat_brim_r <= top_flat_y, "şapka kenarı kafanın düz üstünden taşıyor");

// === MODULES ===
// === HAT / ŞAPKA (top hat, brim on bed) ===
module silindir_sapka() {
    difference() {
        union() {
            rotate_extrude($fn = 96) polygon([[0, 0], [hat_brim_r - 0.4, 0], [hat_brim_r, 0.4],
                [hat_brim_r, hat_brim_t - 0.5], [hat_brim_r - 0.5, hat_brim_t], [0, hat_brim_t]]);
            translate([0, 0, hat_brim_t - fudge]) cylinder(r1 = hat_r, r2 = hat_r + 1, h = hat_h - 1 + fudge, $fn = 96);
            translate([0, 0, hat_brim_t + hat_h - 1 - fudge]) cylinder(r1 = hat_r + 1, r2 = hat_r, h = 1 + fudge, $fn = 96);
            translate([0, 0, hat_brim_t - fudge]) cylinder(r = hat_r + 0.8, h = hat_band_h, $fn = 96);   // hat band
        }
        acc_socket();
    }
}

module acc_use() { top_use() silindir_sapka(); }

// === RENDER ===
part = "silindir_sapka"; // "silindir_sapka", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "silindir_sapka") silindir_sapka();
if (part == "view") robot(0, "stand", false) color(BLACK) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
