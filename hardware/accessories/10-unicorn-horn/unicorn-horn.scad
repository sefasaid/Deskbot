// === DESCRIPTION ===
// Unicorn boynuzu: DeskBot üst aksesuarı. Burgulu, sivri unicorn boynuzu ve yuvarlak taban.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: taban tablada, dik. Gökkuşağı/ipek PLA çok yakışır.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
ub_r   = 8;
ub_h   = 3;
horn_r   = 5.5;
horn_h   = 22;
twist    = 540;    // burgu açısı
tip_scale= 0.12;
assert(ub_r <= top_flat_y, "taban taşıyor");

// === MODULES ===
module horn2d() { for (i = [0:2]) rotate(i*120) translate([horn_r*0.35, 0]) circle(r = horn_r*0.68, $fn = 32); }
module tek_boynuz() {
    difference() {
        union() {
            cylinder(r1 = ub_r - ef_chamfer, r2 = ub_r, h = ef_chamfer, $fn = 64);
            translate([0, 0, ef_chamfer - fudge]) cylinder(r1 = ub_r, r2 = ub_r - 1.5, h = ub_h - ef_chamfer, $fn = 64);
            translate([0, 0, ub_h - fudge])
                linear_extrude(horn_h, twist = twist, scale = tip_scale, slices = 120) horn2d();
        }
        acc_socket();
    }
}

module acc_use() { top_use() tek_boynuz(); }

// === RENDER ===
part = "tek_boynuz"; // "tek_boynuz", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "tek_boynuz") tek_boynuz();
if (part == "view") robot(0, "stand", false) color("#f7d6ff") acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
