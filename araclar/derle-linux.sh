#!/bin/sh
# DX-Ball RE'yi Linux'ta derler (Windows'ta WSL2 Ubuntu'da da çalışır).
# Gerekenler: build-essential cmake pkg-config libsdl3-dev   (Ubuntu 25.04+; eskilerde SDL3 kaynaktan)
# Kullanım: sh araclar/derle-linux.sh   ->  build-linux/dxball
set -e
cd "$(dirname "$0")/.."
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux -j "$(nproc 2>/dev/null || echo 4)" --target dxball
echo "Tamam: build-linux/dxball"
