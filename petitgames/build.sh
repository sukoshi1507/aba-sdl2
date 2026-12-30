#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
w=$(cd "$1" && pwd)
out="$w/petitgames-mister"
mkdir -p "$out"
docker run --network none --rm -u "$(id -u):$(id -g)" -v "$here:/src:ro" -v "$w/runtime:/r:ro" -v "$out:/out" pinedra-arm \
    arm-linux-gnueabihf-g++ -std=c++17 -O3 -Wall -Wextra -Werror -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard \
    -static-libstdc++ -static-libgcc -I/r/include -I/r/sdl2/include/SDL2 /src/main.cpp \
    -L/r/lib -Wl,-rpath-link,/r/lib -lSDL2 -lm -s -o /out/petitgames
cp "$here/"{sinecircus.sh,maztic.sh,skizone.sh,darumatron.sh,run.sh,LICENSE.txt,LICENSE-libstdc++.txt,VERSION,buttons.txt} "$out/"
