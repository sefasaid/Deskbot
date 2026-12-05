// === DESCRIPTION ===
// Kulaklık: DeskBot yan aksesuarı. İki kulaklık (cup) kafanın yanındaki damla yuvalara
// pimleriyle takılır; bant (band) uçları kulaklıkların üst yuvalarına yapıştırılır.
// Bant kafanın tepesinden geçtiği için üst aksesuarlarla birlikte takılmaz; bandsız
// sadece kulaklıklar (cup) üst aksesuarla kullanılabilir.
// Ölçüler ve modüller: ../../lib/desk_bot_lib.scad (cup_*, band_*, peg_*)

// === PRINT SETTINGS ===
// Material: PLA siyah. cup x2: dış yüz tablada, pim yukarı. band: düz yatık. Supports: gerekmez.

include <../../lib/desk_bot_lib.scad>

module kulaklik_parts() {
    for (s = [-1, 1]) translate([s*15, 0, 0]) cup();
    translate([0, -cup_r - 22, 0]) band();
}

// === RENDER ===
part = "kulaklik_parts"; // "kulaklik_parts", "cup", "band", "view", "clash_cup_shell", "clash_band_shell", "clash_band_cup"
if (part == "kulaklik_parts") kulaklik_parts();
if (part == "cup")  cup();
if (part == "band") band();
if (part == "view") robot(0, "stand", true);
if (part == "clash_cup_shell")  intersection() { shell(); for (s = [-1, 1]) translate([s*2*fudge, 0, 0]) cup_use(s); }
if (part == "clash_band_shell") intersection() { shell(); band_use(); }
if (part == "clash_band_cup")   intersection() { band_use(); union() for (s = [-1, 1]) cup_use(s); }
