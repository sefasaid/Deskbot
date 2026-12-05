// === DESCRIPTION ===
// Pervaneli şapka: DeskBot üst aksesuarı. Kubbe bere ve tepesindeki mile takılan ayrı, dönen pervane.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: bere taban tablada dik; pervane düz yatık (iki ayrı STL). Pervane mile gevşek oturur ve döner; ters çevrilince düşmesin istersen milin ucuna bir damla yapıştırıcı.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
bc_r     = 14;
bc_h     = 10;
post_r    = 1.8;
post_h    = 5;
prop_len  = 28;    // pervane toplam boyu
prop_w    = 7;
prop_t    = 1.6;
prop_hub_r= 3.6;
prop_hub_h= 3.2;
prop_clear= 0.35;  // mil boşluğu (serbest dönsün)
assert(bc_r <= top_flat_y, "bere kafanın düz üstünden taşıyor");

// === MODULES ===
module pervaneli_sapka() {
    difference() {
        union() {
            rotate_extrude($fn = 96) intersection() {
                scale([1, bc_h/bc_r]) circle(r = bc_r, $fn = 96);
                square([bc_r + 1, bc_h + 1]);
            }
            translate([0, 0, bc_h - 1]) cylinder(r = post_r, h = post_h + 1, $fn = 32);
            translate([0, 0, bc_h - 1]) cylinder(r1 = post_r + 1.5, r2 = post_r, h = 2.5, $fn = 32);
        }
        acc_socket();
    }
}
module pervane() {   // separate part, printed flat
    difference() {
        union() {
            cylinder(r = prop_hub_r, h = prop_hub_h, $fn = 48);
            for (a = [0, 180]) rotate(a) hull() {
                translate([prop_hub_r - 1, 0, 0]) scale([1, prop_w/prop_hub_r/2, 1]) cylinder(r = prop_hub_r, h = prop_t, $fn = 32);
                translate([prop_len/2 - prop_w/2, 0, 0]) cylinder(r = prop_w/2, h = prop_t, $fn = 32);
            }
        }
        translate([0, 0, -fudge]) cylinder(r = post_r + prop_clear, h = prop_hub_h + 1, $fn = 32);
    }
}

module acc_use() { top_use() { pervaneli_sapka(); translate([0, 0, bc_h + 1.5 + 2*fudge]) pervane(); } }

// === RENDER ===
part = "pervaneli_sapka"; // "pervaneli_sapka", "pervane", "clash_pervane_sapka", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "pervaneli_sapka") pervaneli_sapka();
if (part == "pervane") pervane();
if (part == "clash_pervane_sapka") intersection() { pervaneli_sapka(); translate([0, 0, bc_h + 1.5 + 2*fudge]) pervane(); }
if (part == "view") robot(0, "stand", false) color("#2e86de") acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
