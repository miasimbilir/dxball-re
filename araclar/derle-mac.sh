#!/bin/sh
# DX-Ball recomp'u macOS'ta derler. Gerekenler: Xcode komut satırı araçları, CMake, SDL3.
#   xcode-select --install          (yoksa)
#   brew install cmake sdl3
# Kullanım:  sh araclar/derle-mac.sh
# Yayın:     SDL3_SRC=<SDL kaynak klasörü> sh araclar/derle-mac.sh
#            SDL3'ü de kaynaktan, macOS 11 hedefiyle derler. Homebrew'un SDL3'ü yalnız derlendiği macOS ve üstü içindir.
# Çıktı:     build-mac/dxball
# Çalıştırma: build-mac/dxball indirilen/dxball-1.09
set -e
cd "$(dirname "$0")/.."
command -v cmake >/dev/null 2>&1 || { echo "CMake bulunamadı: brew install cmake"; exit 1; }
N="$(sysctl -n hw.ncpu 2>/dev/null || echo 4)"
SDL3_ARG=
if [ -n "${SDL3_SRC:-}" ]; then
  ONEK="$PWD/build-mac-sdl/install"
  cmake -S "$SDL3_SRC" -B build-mac-sdl -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
    "-DCMAKE_INSTALL_PREFIX=$ONEK" -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
  cmake --build build-mac-sdl --target install -j "$N"
  SDL3_ARG="-DSDL3_DIR=$ONEK/lib/cmake/SDL3"   # önceki derlemeden hatırlanan Homebrew SDL3'ün yerine geçer
fi
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 ${SDL3_ARG:+"$SDL3_ARG"}
cmake --build build-mac -j "$N"
echo
echo "Tamam: build-mac/dxball"
echo "Çalıştırmak için: build-mac/dxball indirilen/dxball-1.09"
