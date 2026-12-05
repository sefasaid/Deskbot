// === DESCRIPTION ===
// Taç: DeskBot üst aksesuarı. Altıgen prenses/kral tacı: altı sivri uç, uçlarda top, önde elmas süsler.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: taban tablada, dik. Altın/sarı PLA önerilir.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
crown_r   = 11;    // altıgen köşe yarıçapı
crown_wall= 1.8;
cr_band_h    = 7;
point_h   = 7;
cr_floor   = 1.6;
assert(crown_r <= top_flat_y, "taç kafanın düz üstünden taşıyor");

// === MODULES ===
face_w = crown_r;                   // altıgen kenar uzunluğu = köşe yarıçapı
apo    = crown_r*cos(30);           // merkez-kenar mesafesi
module tac() {
    difference() {
        union() {
            cylinder(r = crown_r, h = cr_band_h, $fn = 6);
            for (i = [0:5]) rotate(i*60 + 30)
                translate([apo - crown_wall/2, 0, cr_band_h - fudge]) rotate([90, 0, 90])
                    linear_extrude(crown_wall, center = true)
                        hull() {
                            translate([-face_w/2 + 0.3, 0]) square([face_w - 0.6, 0.01]);
                            translate([0, point_h - 1.4]) circle(r = 1.4, $fn = 20);
                        }
        }
        // hollow inside, keep a floor
        translate([0, 0, cr_floor]) cylinder(r = (apo - crown_wall)/cos(30), h = cr_band_h + 1, $fn = 6);
        acc_socket();
        // diamond gems on each face
        for (i = [0:5]) rotate(i*60 + 30)
            translate([apo + 0.5, 0, cr_band_h/2]) rotate([0, 90, 0]) rotate(45) cube([2.6, 2.6, 1.6], center = true);
    }
    difference() { acc_hub(); acc_socket(); }
}

module acc_use() { top_use() tac(); }

// === RENDER ===
part = "tac"; // "tac", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "tac") tac();
if (part == "view") robot(0, "stand", false) color(GOLD) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
