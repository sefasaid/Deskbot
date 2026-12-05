// Face packs: JSON files made in the web face designer (docs/designer or http://deskbot.local/designer).
// A pack replaces any of the 20 built-in expressions; missing ones keep the default look.
//
// {"format":"deskbot-face","version":1,"name":"My face","color":"#E4F1FF",
//  "faces":{"happy":{"eyes":[{"w":30,"h":30,"kind":"normal","dy":0,"brow":0,"browAngle":0}, {...}],
//                    "mouth":{"w":56,"curve":1,"open":0,"round":0,"x":0,"tilt":0,"wave":0},
//                    "blush":0,"sweat":0,"tears":0}, ...}}
#pragma once
#include <Arduino.h>

namespace facepack {
bool begin();                               // mounts the FAT partition, loads /face.json if present
bool apply(const char* json, size_t len, String* err = nullptr);   // validate + use (not saved)
bool save(const char* json, size_t len, String* err = nullptr);    // validate, use and keep
void reload();                              // drop unsaved changes (a preview): use /face.json again
void reset();                               // back to the built-in faces, deletes /face.json
bool active();
uint32_t color();                           // the pack's colour, 0 = none
String name();                              // name of the loaded pack ("" = built-in)
String read();                              // the stored pack JSON ("" if none)
}  // namespace facepack
