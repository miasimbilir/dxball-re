#!/bin/bash
# Linux yayın paketi: build-linux/DX-Ball-RE-<sürüm>-linux-x64.zip
# İçerik: dxball, libSDL3.so.0 (programın yanında, RPATH=$ORIGIN), tr|fr|es/METINLER.TXT, GeneralUser-GS.sf2,
# Lisanslar/, recomplauncher.json, README.txt. Oyun dosyaları ve oyundan türeyen dosyalar GİRMEZ.
set -euo pipefail
cd "$(dirname "$0")/.."
SURUM="$(tr -d '\r' < src/oyun/surum.h | sed -n 's/^#define DXB_SURUM *"\([^"]*\)".*/\1/p')"
case "$SURUM" in ''|*[!0-9.]*) echo "Sürüm okunamadı: '$SURUM'"; exit 1 ;; esac
B=build-linux
[ -x "$B/dxball" ] || { echo "Önce derle: sh araclar/derle-linux.sh"; exit 1; }
SAH=$(mktemp -d)
D="$SAH/DX-Ball-RE"
mkdir -p "$D/tr" "$D/Lisanslar"
cp "$B/dxball" "$D/"
strip "$D/dxball"
SDL=$(ldd "$B/dxball" | awk '/libSDL3\.so/ {print $3; exit}')
[ -n "$SDL" ] || { echo "dxball SDL3'e bağlı görünmüyor"; exit 1; }
cp -L "$SDL" "$D/$(basename "$SDL")"
cp ceviri/veri/METINLER.TXT "$D/tr/"
for d in fr es; do mkdir -p "$D/$d"; cp ceviri/diller/$d/METINLER.TXT "$D/$d/"; done
mkdir -p "$D/boards"; cp boards/dx-ball-re.bds "$D/boards/"
cp ucuncu/generaluser-gs/GeneralUser-GS.sf2 "$D/"
cp paket/lisanslar/*.txt "$D/Lisanslar/"
for l in ucuncu/sdl3/licenses/SDL3/LICENSE.txt /usr/share/doc/libsdl3*/copyright; do [ -f "$l" ] && cp "$l" "$D/Lisanslar/SDL3-zlib.txt" && break; done
cp paket/windows/recomplauncher.json "$D/"
cat > "$D/README.txt" <<TXT
DX-Ball RE $SURUM (Linux x86-64)
You need your own copy of DX-Ball 1.07 or 1.09. No game files are included.
With RecompLauncher: add the recomp, point it at your copy, press Play.
By hand: ./dxball --prepare --game=<your copy>   once, then ./dxball
https://github.com/miasimbilir/dxball-re
TXT
ZIP="$PWD/$B/DX-Ball-RE-$SURUM-linux-x64.zip"
rm -f "$ZIP"
(cd "$D" && zip -qr -X "$ZIP" .)
rm -rf "$SAH"
sha256sum "$ZIP"
