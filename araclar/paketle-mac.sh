#!/bin/bash
# DX-Ball recomp'u macOS uygulama paketine (DX-Ball.app) çevirir. Önce: sh araclar/derle-mac.sh
# Kullanım:  bash araclar/paketle-mac.sh
# Çıktı:     build-mac/DX-Ball.app   (oyun dosyaları İÇİNE KONMAZ; ilk açılışta oyuncu
#            DX-Ball 1.09 klasörünü seçer, yol ~/Library/Application Support/DXBall-Recomp/DX-Ball/oyun_yolu.txt)
# İçerik:    Contents/MacOS/dxball, Contents/Frameworks/libSDL3*.dylib,
#            Contents/Resources/{tr/METINLER.TXT (Türkçe metinler), GeneralUser-GS.sf2, DXBall.icns, Lisanslar/}
# SDL_GetBasePath paket içinde Contents/Resources/ döndürür: program "tr" ve ses bankasını orada bulur.
set -euo pipefail
cd "$(dirname "$0")/.."
SURUM="${SURUM:-$(tr -d '\r' < src/oyun/surum.h | sed -n 's/^#define DXB_SURUM *"\([^"]*\)".*/\1/p')}"   # tek kaynak: src/oyun/surum.h (CRLF olabilir: \r atılır)
case "$SURUM" in ''|*[!0-9.]*) echo "Sürüm okunamadı ya da geçersiz: '$SURUM'"; exit 1 ;; esac
B=build-mac
APP="$B/DX-Ball RE.app"
C="$APP/Contents"
[ -x "$B/dxball" ] || { echo "Önce derle: sh araclar/derle-mac.sh"; exit 1; }

rm -rf "$APP"
mkdir -p "$C/MacOS" "$C/Frameworks" "$C/Resources/Lisanslar"
cp "$B/dxball" "$C/MacOS/dxball"

# --- SDL3 kitaplığı pakete
SDL_YOL=$(otool -L "$C/MacOS/dxball" | awk '/libSDL3/ {print $1; exit}')
[ -n "$SDL_YOL" ] || { echo "dxball SDL3'e bağlı görünmüyor"; exit 1; }
SDL_GERCEK="$SDL_YOL"
case "$SDL_YOL" in
  @rpath/*)  # programın kendi rpath'lerinden çöz: bağlandığı SDL3 neyse pakete o girer
    SDL_GERCEK=
    while IFS= read -r r; do
      if [ -f "$r/$(basename "$SDL_YOL")" ]; then SDL_GERCEK="$r/$(basename "$SDL_YOL")"; break; fi
    done < <(otool -l "$C/MacOS/dxball" | sed -n '/LC_RPATH/,/path/s/^ *path \(.*\) (offset [0-9]*)$/\1/p')
    [ -n "$SDL_GERCEK" ] || { echo "SDL3 kitaplığı bulunamadı: $SDL_YOL"; exit 1; } ;;
esac
SDL_GERCEK=$(python3 -c 'import os,sys;print(os.path.realpath(sys.argv[1]))' "$SDL_GERCEK")
SDL_AD=$(basename "$SDL_YOL")
cp "$SDL_GERCEK" "$C/Frameworks/$SDL_AD"
chmod u+w "$C/Frameworks/$SDL_AD"
install_name_tool -id "@rpath/$SDL_AD" "$C/Frameworks/$SDL_AD"
install_name_tool -change "$SDL_YOL" "@rpath/$SDL_AD" "$C/MacOS/dxball"
# Derleme ortamından kalan rpath'leri (ör. CMake'in eklediği /opt/homebrew/lib) sil: yoksa
# Homebrew'u olan Mac'lerde paketteki değil Homebrew'daki SDL3 yüklenir.
otool -l "$C/MacOS/dxball" | sed -n '/LC_RPATH/,/path/s/^ *path \(.*\) (offset [0-9]*)$/\1/p' | sort -u | while IFS= read -r r; do
  [ "$r" = "@executable_path/../Frameworks" ] || install_name_tool -delete_rpath "$r" "$C/MacOS/dxball"
done
install_name_tool -add_rpath "@executable_path/../Frameworks" "$C/MacOS/dxball" 2>/dev/null || true

# --- gereken en eski macOS: recomplauncher.json'da söz verilenden yeni olamaz
minos() { otool -l "$1" | awk '/LC_BUILD_VERSION/ {f=1} f && $1=="minos" {print $2; exit}'; }
MINOS="$(printf '%s\n' "$(minos "$C/MacOS/dxball")" "$(minos "$C/Frameworks/$SDL_AD")" | sort -t. -k1,1n -k2,2n | tail -1)"
SOZ="$(python3 -c "import json; print(json.load(open('paket/windows/recomplauncher.json'))['system']['macos']['version'])")"
if [ "$MINOS" != "$SOZ.0" ] && [ "$(printf '%s\n' "$SOZ" "$MINOS" | sort -t. -k1,1n -k2,2n | tail -1)" != "$SOZ" ]; then
  echo "Paket macOS $MINOS istiyor, recomplauncher.json ise $SOZ diyor: SDL3_SRC ile derle (araclar/derle-mac.sh)"; exit 1
fi

# --- kaynaklar
# Oyundan türeyen yazı tipi/resimler pakete girmez: ilk açılışta oyuncunun dosyalarından kurulur (ek_katman.c)
mkdir -p "$C/Resources/tr"
cp ceviri/veri/METINLER.TXT "$C/Resources/tr/"
for d in fr es; do mkdir -p "$C/Resources/$d"; cp ceviri/diller/$d/METINLER.TXT "$C/Resources/$d/"; done
mkdir -p "$C/Resources/boards"; cp boards/dx-ball-re.bds "$C/Resources/boards/"
cp ucuncu/generaluser-gs/GeneralUser-GS.sf2 "$C/Resources/"
cp paket/lisanslar/*.txt "$C/Resources/Lisanslar/"
[ -f ucuncu/sdl3-LICENSE.txt ] && cp ucuncu/sdl3-LICENSE.txt "$C/Resources/Lisanslar/SDL3-zlib.txt" || \
  cp "$(brew --prefix sdl3)/share/licenses/SDL3/LICENSE.txt" "$C/Resources/Lisanslar/SDL3-zlib.txt" 2>/dev/null || \
  cp "$(brew --prefix sdl3)/LICENSE.txt" "$C/Resources/Lisanslar/SDL3-zlib.txt" 2>/dev/null || \
  echo "UYARI: SDL3 lisans dosyası bulunamadı (zlib lisansı; elle ekle)"

# --- simge
IS=$(mktemp -d)/DXBall.iconset
mkdir -p "$IS"
for b in 16 32 128 256 512; do
  sips -z $b $b paket/mac/simge_1024.png --out "$IS/icon_${b}x${b}.png" >/dev/null
  sips -z $((b*2)) $((b*2)) paket/mac/simge_1024.png --out "$IS/icon_${b}x${b}@2x.png" >/dev/null
done
iconutil -c icns "$IS" -o "$C/Resources/DXBall.icns"

# --- Info.plist
cat > "$C/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>DX-Ball RE</string>
  <key>CFBundleDisplayName</key><string>DX-Ball RE</string>
  <key>CFBundleIdentifier</key><string>com.miasimbilir.dxball-recomp</string>
  <key>CFBundleExecutable</key><string>dxball</string>
  <key>CFBundleIconFile</key><string>DXBall</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>$SURUM</string>
  <key>CFBundleVersion</key><string>$SURUM</string>
  <key>CFBundleDevelopmentRegion</key><string>tr</string>
  <key>LSMinimumSystemVersion</key><string>$MINOS</string>
  <key>LSApplicationCategoryType</key><string>public.app-category.arcade-games</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>NSHumanReadableCopyright</key><string>Recomp: MiAsimBilir. DX-Ball (c) 1996-1998 Michael P. Welch; oyun dosyaları pakette değildir.</string>
</dict>
</plist>
PLIST

# --- imza (yerel, ad-hoc) ve denetim
codesign --force --sign - "$C/Frameworks/$SDL_AD"
codesign --force --sign - "$APP"
codesign --verify --strict "$APP"
echo "Bağlantılar:"; otool -L "$C/MacOS/dxball" | sed 1d
echo "Mimari: $(lipo -archs "$C/MacOS/dxball")"
du -sh "$APP"
echo "Tamam: $APP  (açmak için: open "$APP")"
# Yayın zip'i: __MACOSX/._* (com.apple.provenance) kayıtları girmesin diye --norsrc --noextattr (Mac dönüş 12)
ZIP="$B/DX-Ball-RE-$SURUM-macos-arm64.zip"
rm -f "$ZIP"
# RecompLauncher: zip'in kökünde .app ve yanında recomplauncher.json (DEVELOPERS.md)
SAH=$(mktemp -d)
ditto --norsrc --noextattr "$APP" "$SAH/$(basename "$APP")"
cp paket/windows/recomplauncher.json "$SAH/"
ditto -c -k --norsrc --noextattr "$SAH" "$ZIP"
rm -rf "$SAH"
shasum -a 256 "$ZIP"
