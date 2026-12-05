// === DESCRIPTION ===
// Parti şapkası: DeskBot üst aksesuarı. Konik parti şapkası, V-oluk çizgiler ve tepede ponpon.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: taban tablada, dik.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
cone_r  = 11;
cone_h  = 22;
tip_r   = 1.6;
pom_r   = 3.5;
grooves = [5, 10, 15];   // oluk yükseklikleri
assert(cone_r + 0.6 <= top_flat_y, "şapka taşıyor");

// === MODULES ===
function rz(z) = cone_r + (tip_r - cone_r)*z/cone_h;
module parti_sapkasi() {
    difference() {
        union() {
            rotate_extrude($fn = 96) polygon([[0, 0], [cone_r + 0.6 - ef_chamfer, 0], [cone_r + 0.6, ef_chamfer],
                [cone_r + 0.6, 2], [rz(2.6), 2.6], [tip_r, cone_h], [0, cone_h]]);
            translate([0, 0, cone_h + pom_r*0.7]) drop3d(pom_r);
        }
        // V grooves (45°, support-free)
        for (z = grooves) rotate_extrude($fn = 96)
            translate([rz(z) + 0.2, z]) rotate(45) square(1.1, center = true);
        acc_socket();
    }
}

module acc_use() { top_use() parti_sapkasi(); }

// === RENDER ===
part = "parti_sapkasi"; // "parti_sapkasi", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "parti_sapkasi") parti_sapkasi();
if (part == "view") robot(0, "stand", false) color("#ff9f43") acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
