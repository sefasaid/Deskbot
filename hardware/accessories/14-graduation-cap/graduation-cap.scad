// === DESCRIPTION ===
// Mezuniyet kepi: DeskBot üst aksesuarı. Kare kep tablası, başlık ve köşeden sarkan püskül.
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: TERS basılır: kep tablası tablada, başlık yukarıda.

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
mk_board_s = 26;    // kep tablası kenarı
mk_board_t = 1.6;
mk_r   = 9.5;
mk_h   = 8;
tassel_l= 7;
assert(mk_r <= top_flat_y, "kep başlığı taşıyor");

// === MODULES ===
// printed UPSIDE DOWN: board on the bed, cap up, socket opens upward
module mezuniyet_kepi() {
    difference() {
        union() {
            translate([0, 0, 0]) rbox(mk_board_s, mk_board_s, mk_board_t, 1.5, 0, ef_chamfer);
            translate([0, 0, mk_board_t - fudge]) cylinder(r1 = mk_r - 0.8, r2 = mk_r, h = mk_h, $fn = 96);
            // tassel hanging from a corner (points up in print)
            tc = mk_board_s/2 - 2.5;
            translate([tc, -tc, mk_board_t - fudge]) {
                cylinder(r = 0.8, h = tassel_l - 3, $fn = 16);
                translate([0, 0, tassel_l - 4]) cylinder(r1 = 0.8, r2 = 1.8, h = 4, $fn = 16);
            }
        }
        translate([0, 0, mk_board_t + mk_h + fudge]) mirror([0, 0, 1]) acc_socket();
    }
}

module acc_use() { top_use() translate([0, 0, mk_board_t + mk_h]) mirror([0, 0, 1]) mezuniyet_kepi(); }

// === RENDER ===
part = "mezuniyet_kepi"; // "mezuniyet_kepi", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "mezuniyet_kepi") mezuniyet_kepi();
if (part == "view") robot(0, "stand", false) color(BLACK) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
