#!/bin/sh
# Builds the native simulator against the Arduino-installed LovyanGFX (SDL platform headers).
set -e
cd "$(dirname "$0")"
LGFX="${LGFX:-$HOME/Documents/Arduino/libraries/LovyanGFX/src}"
SDL_CFLAGS=$(sdl2-config --cflags)
SDL_LIBS=$(sdl2-config --libs)
mkdir -p build
SRCS="$(ls $LGFX/lgfx/v1/*.cpp $LGFX/lgfx/v1/panel/*.cpp $LGFX/lgfx/v1/platforms/sdl/*.cpp $LGFX/lgfx/utility/*.c $LGFX/lgfx/Fonts/efont/*.c $LGFX/lgfx/Fonts/IPA/*.c $LGFX/lgfx/v1/lv_font/*.c 2>/dev/null || true)"
# compile library once (cached objects)
for f in $SRCS; do
  o="build/$(echo "$f" | sed "s#$LGFX/##; s#/#_#g").o"
  [ "$o" -nt "$f" ] && continue
  case "$f" in
    *.c) clang -O2 -c -DLGFX_SDL $SDL_CFLAGS -I"$LGFX" "$f" -o "$o" ;;
    *)   clang++ -std=c++17 -O2 -c -DLGFX_SDL $SDL_CFLAGS -I"$LGFX" "$f" -o "$o" ;;
  esac
done
clang++ -std=c++17 -O2 -Wall -Wno-unused-function -DLGFX_SDL $SDL_CFLAGS -I"$LGFX" \
  sim.cpp ../deskbot/anim.cpp ../deskbot/face_render.cpp build/*.o $SDL_LIBS -o deskbot_sim
echo "built: $(pwd)/deskbot_sim"
