// === DESCRIPTION ===
// Oturan bacaklar: uyluklar öne uzanır, uçta yukarı bakan botlar. İki adet basılır; kare pimleri tabanın altındaki yuvalara girer.
// Ölçüler: ../../lib/desk_bot_lib.scad (sit_h, thigh_out, foot_len, foot_h)

// === PRINT SETTINGS ===
// Material: siyah PLA. Taban tablada, pim yukarı. 2 adet. Supports: gerekmez.

include <../../lib/desk_bot_lib.scad>

// === RENDER ===
part = "oturan"; // "oturan", "plate_oturan", "view", "clash_leg_base"
if (part == "oturan")      leg_sit();
if (part == "plate_oturan") for (s = [-1, 1]) translate([s*12, 0, 0]) leg_sit();
if (part == "view")        robot(0, "sit", true);
if (part == "clash_leg_base") intersection() { translate([0, 0, z_base_of("sit") + 2*fudge]) base_full(); for (s = [-1, 1]) translate([s*leg_x, 0, 0]) leg_sit(); }
