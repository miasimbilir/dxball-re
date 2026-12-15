#!/bin/bash
# DX-Ball'u cmake olmadan clang ile derler. Kullanım: elle-derle.sh <proje kökü>
cd "$1" || exit 1
mkdir -p build-elle; rm -f build-elle/*.o build-elle/derleme.log
SDLP=$(brew --prefix sdl3)
F="-std=c11 -O2 -Wall -fno-strict-aliasing -I$SDLP/include -Isrc/plat -Isrc/oyun -Iucuncu/tinysoundfont"
hata=0
for f in src/plat/*.c src/oyun/*.c; do
  echo "== $f" >> build-elle/derleme.log
  clang $F -c "$f" -o "build-elle/$(basename "${f%.c}").o" 2>>build-elle/derleme.log || hata=1
done
echo "derleme hatasi=$hata"
[ $hata = 0 ] || exit 1
clang -o build-elle/dxball build-elle/*.o -L$SDLP/lib -lSDL3 -Wl,-rpath,$SDLP/lib \
  -framework AudioToolbox -framework CoreAudio -framework CoreFoundation -lm 2>>build-elle/derleme.log && echo "baglama tamam"
