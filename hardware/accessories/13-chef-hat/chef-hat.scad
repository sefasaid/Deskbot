// === DESCRIPTION ===
// Aşçı şapkası: DeskBot üst aksesuarı. Pileli bant ve kabarık tepe; kabarma 45° açıyla desteksiz.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: bant tablada, dik.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
hband_r = 10;
hband_h = 8;
puff_r  = 13;
puff_h  = 7;
pleats  = 16;
assert(puff_r <= top_flat_y, "şapka taşıyor");

// === MODULES ===
module asci_sapkasi() {
    difference() {
        union() {
            cylinder(r1 = hband_r - ef_chamfer, r2 = hband_r, h = ef_chamfer, $fn = 96);
            translate([0, 0, ef_chamfer - fudge]) cylinder(r = hband_r, h = hband_h - ef_chamfer + 0.2, $fn = 96);
            translate([0, 0, hband_h - fudge]) cylinder(r1 = hband_r, r2 = puff_r, h = puff_r - hband_r + 0.2, $fn = 96);
            translate([0, 0, hband_h + puff_r - hband_r - 2*fudge])
                rotate_extrude($fn = 96) intersection() {
                    scale([1, puff_h/puff_r]) circle(r = puff_r, $fn = 96);
                    square([puff_r + 1, puff_h + 1]);
                }
        }
        // pleats on the band
        for (i = [0:pleats - 1]) rotate(i*360/pleats)
            translate([hband_r, 0, 1.5]) rotate(45) translate([-0.45, -0.45, 0]) cube([0.9, 0.9, hband_h - 2]);
        acc_socket();
    }
}

module acc_use() { top_use() asci_sapkasi(); }

// === RENDER ===
part = "asci_sapkasi"; // "asci_sapkasi", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "asci_sapkasi") asci_sapkasi();
if (part == "view") robot(0, "stand", false) color(WHITE) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
