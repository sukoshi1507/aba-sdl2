#!/bin/bash
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
export PND_VSYNC=0 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ASAN_OPTIONS=detect_leaks=0
for unit in test_maztic test_darumatron check main; do
    clang++ -std=c++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all "$src/$unit.cpp" $(pkg-config --cflags --libs sdl2) -o "$unit"
done
./test_maztic
./test_darumatron
./check
mkdir bin
cp "$src"/*.sh bin/
cp main bin/petitgames
for game in sinecircus maztic skizone darumatron; do
    mkdir "$game"
    pnd_data="$tmp/$game" "bin/$game.sh" --check
    cmp "$game/frame45.bmp" "$game/frame65.bmp"
done
if cmp -s sinecircus/frame28.bmp maztic/frame28.bmp; then exit 1; fi
