// === DESCRIPTION ===
// Saksıda çiçek: DeskBot üst aksesuarı. Küçük saksı, sapı ve yaprağıyla papatya; düz basılır.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: arka yüz tablada, düz yatık. Saksı/çiçek renkleri için katman yüksekliğinde renk değişimi kullanılabilir.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
pot_t    = 6.6;   // saksı kalınlığı (pim yuvası burada)
stem_t   = 3.4;
petal_t  = 4;
center_t = 5.6;
flower_z = 25;    // çiçek merkezi yüksekliği
petal_r  = 4.4;
petal_d  = 5.6;   // yaprak merkez uzaklığı
assert(petal_d + petal_r <= top_flat_x, "çiçek çok geniş");

// === MODULES ===
module pot2d() {
    polygon([[-6, 0], [6, 0], [7.5, 9], [-7.5, 9]]);
    translate([0, 10]) rrect(17, 3, 1);
}
module cicek_saksi() {
    difference() {
        union() {
            soft_extrude(pot_t) pot2d();
            soft_extrude(stem_t) {
                translate([-1, 11]) square([2, flower_z - 11]);
                translate([4, 17]) rotate(35) scale([1, 0.45]) circle(r = 5, $fn = 32);
            }
            soft_extrude(petal_t) for (a = [0:60:359])
                translate([0, flower_z] + petal_d*[cos(a), sin(a)]) circle(r = petal_r, $fn = 32);
            soft_extrude(center_t) translate([0, flower_z]) circle(r = 3.6, $fn = 32);
        }
        edge_socket(pot_t);
    }
}

module acc_use() { flat_use(pot_t) cicek_saksi(); }

// === RENDER ===
part = "cicek_saksi"; // "cicek_saksi", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "cicek_saksi") cicek_saksi();
if (part == "view") robot(0, "stand", false) color("#ffd32a") acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
