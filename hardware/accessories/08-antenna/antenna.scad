// === DESCRIPTION ===
// Anten: DeskBot üst aksesuarı. İki yana eğik, uçları toplu çift anten (uzaylı/arı).
// Kafanın tepesindeki yuvaya hardware/body/body-pin.stl (bağlantı pimi) ile takılır.
// Ölçüler ve ortak modüller: ../../lib/desk_bot_lib.scad
// Değiştirmek için aşağıdaki PARAMETERS bloğu. Kafanın düz tepesi: |x| ≤ top_flat_x (20), |y| ≤ top_flat_y (16).

// === PRINT SETTINGS ===
// Material: PLA. Layer 0.16 mm, 3 duvar, %15 gyroid. Supports: gerekmez.
// Orientation: taban tablada, dik. Toplar renkli basılabilir (renk değişimi).

include <../../lib/desk_bot_lib.scad>

// === PARAMETERS ===
hub_r     = 7;
hub_ht    = 6;
stalk_r   = 1.4;
stalk_len = 16;
stalk_tilt= 22;    // dikeyden açı (≤45)
ball_r    = 3;
assert(stalk_tilt <= 40, "anten çok yatık");
assert(sin(stalk_tilt)*stalk_len + 3 + ball_r <= top_flat_x, "kafanın düz üstünden taşıyor");

// === MODULES ===
module anten() {
    difference() {
        union() {
            cylinder(r1 = hub_r, r2 = hub_r - 1.5, h = hub_ht, $fn = 48);
            for (s = [-1, 1]) {
                p0 = [s*3, 0, hub_ht - 1];
                p1 = p0 + [s*sin(stalk_tilt)*stalk_len, 0, cos(stalk_tilt)*stalk_len];
                hull() { translate(p0) sphere(r = stalk_r, $fn = 16); translate(p1) sphere(r = stalk_r, $fn = 16); }
                translate(p1 + [0, 0, ball_r*0.6]) drop3d(ball_r);
            }
        }
        acc_socket();
    }
}

module acc_use() { top_use() anten(); }

// === RENDER ===
part = "anten"; // "anten", "view", "clash_acc_shell", "clash_pin_acc"
if (part == "anten") anten();
if (part == "view") robot(0, "stand", false) color(BLACK) acc_use();
if (part == "clash_acc_shell") intersection() { shell(); translate([0, 0, 2*fudge]) acc_use(); }
if (part == "clash_pin_acc")   intersection() { pin_use(); translate([0, 0, 2*fudge]) acc_use(); }
