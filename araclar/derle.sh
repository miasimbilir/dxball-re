#!/bin/sh
# DX-Ball recomp'u Windows'ta derler (Git Bash'ten, VS 2022 BuildTools ile).
set -e
cd "$(dirname "$0")/.."
CM="/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
"$CM" -S . -B build -G "Visual Studio 17 2022" -A x64
"$CM" --build build --config Release
