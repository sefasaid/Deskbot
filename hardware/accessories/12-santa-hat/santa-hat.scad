// === DESCRIPTION ===
// Noel şapkası: DeskBot üst aksesuarı. Kıvrık uçlu noel baba şapkası, kalın kürk bandı ve ponpon.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: bant tablada, dik. Bant ve ponponu beyaz yapmak için renk değişimi (M600) kullanılabilir.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
band_r  = 12;
band_ht = 6;
cone_r0 = 9.5;
cone_h  = 20;
lean    = 7;     // uç yana kayması
pom_r   = 3.4;
assert(band_r + 1 <= top_flat_y, "şapka taşıyor");

// === MODULES ===
function cpt(t) = [lean*t*t, 0, band_ht - 1 + cone_h*t];
function crr(t) = cone_r0*(1 - t) + 1.4*t;
module noel_sapkasi() {
    difference() {
        union() {
            // fur band
            rotate_extrude($fn = 96) hull() {
                square([band_r, 0.01]);
                square([0.01, band_ht]);
                translate([band_r - 1.4, band_ht - 2.4]) circle(r = 2.4, $fn = 32);
            }
            // bent cone
            intersection() {
                for (i = [0:9]) hull() {
                    translate(cpt(i/10)) sphere(r = crr(i/10), $fn = 32);
                    translate(cpt((i + 1)/10)) sphere(r = crr((i + 1)/10), $fn = 32);
                }
                translate([-30, -30, 1]) cube([60, 60, 60]);
            }
            translate(cpt(1) + [0, 0, pom_r*0.7]) drop3d(pom_r);
        }
        acc_socket();
    }
}

module acc_use() { top_use() noel_sapkasi(); }

// === RENDER ===
part = "noel_sapkasi"; // "noel_sapkasi", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "noel_sapkasi") noel_sapkasi();
if (part == "view") robot(0, "stand", false) color(RED) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
