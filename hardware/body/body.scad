// === DESCRIPTION ===
// Gövde: DeskBot'un sabit parçaları — gri kafa kabuğu (shell), siyah alt gövde (base),
// üst aksesuar bağlantı pimi (pin), boş yuvalar için gri tıpalar (plug_top, plug_side).
// Tüm ölçüler ve açıklamalar: ../lib/desk_bot_lib.scad

// === PRINT SETTINGS ===
// shell: gri PLA, açık alt tablada. base: siyah PLA, taban tablada.
// pin x2 + plug_top + plug_side x2: plate_kucuk (küçük parçalar), gri.
// Supports: gerekmez. Köprü ayarları açık olmalı (tavan ve ekran penceresi).

include <../lib/desk_bot_lib.scad>

module plate_kucuk() {
    for (i = [0:1]) translate([i*12 - 6, 0, 0]) pin();
    translate([20, 4, 0]) plug_top();
    for (i = [0:1]) translate([32 + i*10, 4, 0]) plug_side();
}

// === RENDER ===
part = "shell"; // "shell", "base", "base_butonsuz", "pin", "plug_top", "plug_side", "plate_kucuk", "view", "explode", "clash_shell_base", "clash_pin_shell", "clash_plugtop_shell", "clash_plugside_shell", "test_board"
if (part == "shell")       shell();
// Quick fit test (~20 min): only the front of the head with the window and the screen rails.
// Print it like the shell (open side down) and slide the board in from below before printing the whole head.
if (part == "test_board")  intersection() { shell(); translate([-body_w/2 - 1, -body_d/2 - 1, -1]) cube([body_w + 2, 1 + wall + 12, board_z1 + board_tol + cap_h + 2]); }
if (part == "base")        base_full();
if (part == "base_butonsuz") base_full(false);   // hands-free: no talk button hole
if (part == "pin")         pin();
if (part == "plug_top")    plug_top();
if (part == "plug_side")   plug_side();
if (part == "plate_kucuk") plate_kucuk();
if (part == "view")        robot();
if (part == "explode")     robot(15, "stand", true);
if (part == "clash_shell_base")     intersection() { translate([0, 0, base_h + 2*fudge]) shell(); base_full(); }
if (part == "clash_pin_shell")      intersection() { shell(); pin_use(); }
if (part == "clash_plugtop_shell")  intersection() { shell(); plug_top_use(); }
if (part == "clash_plugside_shell") intersection() { shell(); for (s = [-1, 1]) plug_side_use(s); }
