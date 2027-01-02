#!/bin/bash
# Linux yayın paketini Ubuntu 22.04 kökünde (glibc 2.35) derler: eski dağıtımlarda ve Steam Deck'te de açılsın.
# WSL içinde root olarak çalışır; sonuç paket/cikti altına kopyalanır:
#   MSYS_NO_PATHCONV=1 wsl.exe -u root bash "/mnt/c/.../DXBall-Recomp/araclar/derle-linux-jammy.sh"
# Kök (/opt/jammy) ve içindeki SDL 3.4.22 (/w/sdl) ortak: Pitfall-Recomp/runs/wsl-sdl.sh kurdu. Yalnız /w/dxb bizim.
set -euo pipefail
P="$(cd "$(dirname "$0")/.." && pwd)"; J=/opt/jammy; D=$J/w/dxb
[ -f $J/w/sdl/lib/libSDL3.so.0 ] || { echo "SDL yok: $J/w/sdl"; exit 1; }
rm -rf "$D"; mkdir -p "$D/ucuncu/sdl3" "$D/ceviri" "$D/paket/windows"
cd "$P"
cp -r src araclar boards CMakeLists.txt "$D/"
cp -r ucuncu/tinysoundfont ucuncu/generaluser-gs "$D/ucuncu/"; cp -r ucuncu/sdl3/licenses "$D/ucuncu/sdl3/"
cp -r ceviri/veri ceviri/diller "$D/ceviri/"
cp -r paket/lisanslar "$D/paket/"; cp paket/windows/recomplauncher.json "$D/paket/windows/"
find "$D" -name '*.sh' -exec sed -i 's/\r$//' {} +
chroot $J bash -c 'cd /w/dxb && export CMAKE_PREFIX_PATH=/w/sdl LD_LIBRARY_PATH=/w/sdl/lib && sh araclar/derle-linux.sh > derle.log 2>&1 || { tail -30 derle.log; exit 1; }; grep -c warning: derle.log || true; bash araclar/paketle-linux.sh; readelf -d build-linux/dxball | grep -E "NEEDED|RUNPATH|RPATH"; echo "en yeni glibc:"; objdump -T build-linux/dxball /w/sdl/lib/libSDL3.so.0 | grep -o "GLIBC_[0-9.]*" | sort -Vu | tail -1'
mkdir -p paket/cikti; cp "$D"/build-linux/*.zip paket/cikti/
