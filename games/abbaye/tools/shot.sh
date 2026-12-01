#!/bin/sh
# Builds the game for the PC with the board's SDL stand-in and saves a frame:
#   tools/shot.sh <out.png> [key:frames]...   (see tools/shot.cpp)
set -e
cd "$(dirname "$0")/.."
dir="${TMPDIR:-/tmp}/abbaye-shot"
mkdir -p "$dir"
for c in src/abbaye/*.c src/Sdl.c src/Loading.c src/Assets.c; do
    o="$dir/$(basename "$c" .c).o"
    [ "$o" -nt "$c" ] || gcc -O2 -w -I src -I src/sdl -I src/abbaye -c "$c" -o "$o"
done
g++ -std=c++17 -O2 -w -I src -I src/sdl -I src/abbaye -o "$dir/shot" tools/shot.cpp "$dir"/*.o -lz
"$dir/shot" "$@"
