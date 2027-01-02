# Building DX-Ball RE

You need your own copy of DX-Ball 1.07 or 1.09 to run what you build. No game files are in this repository.

## What is where

- `src/oyun/` — the game: DX-Ball 1.09's code (0x401000–0x40dbf0 in `DXBALL.EXE`) translated function by function to C
  (`p1_…p7_`, named `sub_XXXXXX` after their original addresses), plus our additions (`ek_*`: settings screen, pause
  menu, continue, board packs, ball light, translations, RecompLauncher setup step). The game's tables and texts are not in the code: at start
  they are read from the player's own `DXBALL.EXE` (`mem.c`, SHA-256 checked; 1.07 is turned into the 1.09 data image
  with the small delta in `fark_107.h`).
- `src/plat/` — the platform layer on SDL3 that stands in for DirectDraw, DirectSound and the MIDI stream: 8-bit surfaces,
  scaling, CRT filter, mixer, MIDI player (Windows MIDI, Apple DLS synth, or TinySoundFont).
- `ceviri/veri/METINLER.TXT` — the Turkish texts. The Turkish fonts and pictures are built from the player's copy on first
  start (`ek_katman.c`, deltas in `katman_fark.h`).
- `boards/` — the board pack that comes with DX-Ball RE, drawn in `araclar/make_boards.py`.
- `araclar/` — build, packaging and analysis tools (Python 3, sh). Comments are in Turkish.

## Windows (Visual Studio 2022)

1. Put the SDL3 development package for VC (3.4 or later) in `ucuncu/sdl3` (`include/`, `lib/`, `cmake/`, `bin/`).
2. `cmake -S . -B build && cmake --build build --config Release`, or `sh araclar/derle.sh` from Git Bash.
3. Run `build/Release/dxball.exe <your DX-Ball folder>`.

## macOS (Apple silicon)

1. `brew install cmake sdl3`
2. `sh araclar/derle-mac.sh` → `build-mac/dxball`.
3. To package it, build with SDL3 from source: `SDL3_SRC=<SDL source folder> sh araclar/derle-mac.sh`, then
   `bash araclar/paketle-mac.sh` → `build-mac/DX-Ball RE.app` and its zip. Homebrew's SDL3 needs the macOS version it was built on,
   so the packaging script stops if the result would need more than macOS 11.

## Linux (x86-64)

1. Ubuntu 25.04 or later: `sudo apt install build-essential cmake pkg-config libsdl3-dev` (older systems: build SDL3 from source).
2. `sh araclar/derle-linux.sh` → `build-linux/dxball`; `bash araclar/paketle-linux.sh` → the zip with `libSDL3.so.0` next to the program.
   SDL 3.4 or later is needed. The release is built on Ubuntu 22.04 (`araclar/derle-linux-jammy.sh`), so it also starts on older systems.

## Music with the CRT filter

Put `GeneralUser-GS.sf2` (GeneralUser GS 2.0.3 by S. Christian Collins, https://github.com/mrbumpy409/GeneralUser-GS)
in `ucuncu/generaluser-gs/`. Without it the music always uses the system MIDI synthesizer.
