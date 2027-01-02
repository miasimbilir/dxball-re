![DX-Ball RE](images/banner.png)

# DX-Ball RE

DX-Ball (1996–1998, Michael P. Welch) on today's PCs. The game's machine code was translated to C and rebuilt for
Windows, macOS and Linux, so it runs natively without DirectX 5 or compatibility tricks. It plays exactly like version 1.09.

![Title screen](images/intro.png)

## What it adds

- **Sharp scaling** to any window size or full screen, with optional side decorations for wide screens.
- **CRT filter** (scanlines, curved glass, glow). When it is on, the music and sound go through an old TV speaker too.
- **Board packs:** pick another set of boards on the settings screen. 12 new boards come with it, and your own `.bds`
  files work too (see below). Each pack has its own high scores.
- **Ball light** (off by default): the ball, explosions, shots and capsules light up the bricks around them, and bricks cast shadows.
- **F9** saves a clean screenshot, without the side art or the CRT filter.
- **Settings screen** before the game: display, language, boards, side decorations, CRT, ball light, pause menu, sound and music volume.
- **Pause menu** on Esc or right click: continue, save and quit, main menu, quit.
- **Continue** from the level where you saved and quit.
- **Steady 60 frames** on fast screens, as the game expects.
- **Translations:** Turkish, French and Spanish on every screen, with their letters drawn in the game's own fonts.
  The game starts in your system's language (English if it isn't one of these); you can change it on the settings screen.
  French and Spanish still want a native speaker's eye: corrections are welcome in the issues.
- **Game settings in RecompLauncher:** display, CRT, ball light, sides, language, Esc menu, sound and music.

![Turkish](images/intro-tr.png)

| | |
| --- | --- |
| ![Settings](images/settings.png) | ![Main menu](images/menu.png) |
| ![Playing](images/game.png) | ![CRT filter](images/crt.png) |
| ![New boards](images/boards.png) | ![Ball light](images/light.png) |

## How to play

**There are no game files in this download.** You bring your own copy of DX-Ball 1.07 or 1.09, whichever you have:

- the folder where DX-Ball is installed,
- a `.zip` of that folder,
- or the original setup file `dxball19.exe`, or the `dxball.zip` that holds it. Version 1.09 is free on the
  [Internet Archive](https://archive.org/details/DX-Ball_game). The setup file is opened, never run.

**With [RecompLauncher](https://recomplauncher.com):** add this page's address with **Add a Recomp**, point it at your copy, press Play.

**By hand on a Mac:** download `DX-Ball-RE-…-macos-arm64.zip`, unpack it, open **DX-Ball RE** and choose the folder of your DX-Ball when it asks.

**By hand on Linux (x86-64):** download `DX-Ball-RE-…-linux-x64.zip`, unpack it, run `./dxball --prepare --game=<your copy>` once, then `./dxball`.

**By hand (Windows):**

1. Download `DX-Ball-RE-…-windows-x64.zip` from [Releases](https://github.com/miasimbilir/dxball-re/releases) and unpack it anywhere.
2. Start `dxball.exe` and choose the folder of your DX-Ball when it asks. Or run once
   `dxball.exe --prepare --game=<your copy>` to copy the game's files next to the program.

The translated fonts and pictures are made from your copy the first time you play, so none of the game's pictures are in the download.

## Your own boards

DX-Ball's own board editor still works: Ctrl+F1 in the main menu. A board file (`.bds`) is 400 bytes per board (20 × 20 bricks), 1 to 50 boards.
Put yours in the `boards` folder of the saves (with RecompLauncher: **Open Boards Folder**), then pick it next to **BOARDS**
on the settings screen. If you save in the editor while a pack is picked, the change goes to your copy of that pack.

## Good to know

- Windows 10 or 11 (64-bit), macOS on Apple silicon, or 64-bit Linux (SDL3 is included). The Mac app isn't signed by Apple: the first time, right-click it and choose Open.
- Your copy is only read, never changed. With RecompLauncher everything goes in the `recompdata` folder next to the program.
- Music: with the CRT filter off, the music plays through your system's MIDI synthesizer like in 1996 (on Linux, which has none, always through the software synth below). With it on, it is played by
  [TinySoundFont](https://github.com/schellingb/TinySoundFont) with the [GeneralUser GS](https://github.com/mrbumpy409/GeneralUser-GS) sound bank.

## Source and license

The full source is here; see [BUILDING.md](BUILDING.md). The game logic in `src/oyun/p1_…p7_` is DX-Ball 1.09's own code,
translated to C: it is Michael P. Welch's work and is shared only so the recomp can be built, studied and fixed. The
game's data (pictures, sounds, music, boards, the tables and texts inside `DXBALL.EXE`) is never in this repository
(the banner at the top is DX-Ball's own title logo, shown only to name the game): the program reads it from your copy. Everything else (the SDL3 platform layer in `src/plat`, the boards in `boards`, the additions `ek_*`, the
tools in `araclar` and the art in `paket`) is ours and under the [MIT License](LICENSE).

## Thanks

- **Michael P. Welch** for DX-Ball, and **Seumas McNally** for its 3D graphics.
- [SDL3](https://libsdl.org) (zlib), TinySoundFont by Bernhard Schelling (MIT), GeneralUser GS by S. Christian Collins. Their licenses are in the download.

Recomp and translations: MiAsimBilir. DX-Ball © 1996–1998 Michael P. Welch. This is a fan project and is not affiliated with the author.
