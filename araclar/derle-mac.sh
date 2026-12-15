#!/bin/sh
# DX-Ball recomp'u macOS'ta derler. Gerekenler: Xcode komut satırı araçları, CMake, SDL3.
#   xcode-select --install          (yoksa)
#   brew install cmake sdl3
# Kullanım:  sh araclar/derle-mac.sh
# Çıktı:     build-mac/dxball
# Çalıştırma: build-mac/dxball indirilen/dxball-1.09
set -e
cd "$(dirname "$0")/.."
command -v cmake >/dev/null 2>&1 || { echo "CMake bulunamadı: brew install cmake"; exit 1; }
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release
cmake --build build-mac -j "$(sysctl -n hw.ncpu 2>/dev/null || echo 4)"
echo
echo "Tamam: build-mac/dxball"
echo "Çalıştırmak için: build-mac/dxball indirilen/dxball-1.09"
