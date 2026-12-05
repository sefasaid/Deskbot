// === DESCRIPTION ===
// Ayakta duran bacaklar (ayakkabılı). İki adet basılır; kare pimleri tabanın altındaki yuvalara girer.
// Ölçüler: ../../lib/desk_bot_lib.scad (leg_*, sole_*, toe)

// === PRINT SETTINGS ===
// Material: siyah PLA. Taban tablada, pim yukarı. 2 adet. Supports: gerekmez.

include <../../lib/desk_bot_lib.scad>

// === RENDER ===
part = "ayakta"; // "ayakta", "plate_ayakta", "view", "clash_leg_base"
if (part == "ayakta")      leg();
if (part == "plate_ayakta") for (s = [-1, 1]) translate([s*12, 0, 0]) leg();
if (part == "view")        robot(0, "stand", true);
if (part == "clash_leg_base") intersection() { translate([0, 0, z_base_of("stand") + 2*fudge]) base_full(); for (s = [-1, 1]) translate([s*leg_x, 0, 0]) leg(); }
