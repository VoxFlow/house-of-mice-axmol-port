# Release notes

## 1.0.0 (first release)

**Base:** House of Mice HD 1.0.3 for iPad (cocos2d-iphone 1.0.0, Box2D 2.1.2).
**Target:** Axmol 2.11.5, C++. Windows x64; Android 6.0 or later, armeabi-v7a and arm64-v8a in one APK.
**Packages:** `HouseOfMice-win64-1.0.0.zip` (Windows x64) and `HouseOfMice-1.0.0.apk` (Android, both ABIs), on the
[releases page](../../../../releases). They contain the original game's assets; a system font (Arial on Windows) stands in for
Apple's HelveticaNeue-Bold in the score labels, because Apple's font is not redistributed. To build them yourself, see [building from source](building-from-source.md).

### Included

- The complete game: all 80 levels in the four stages, the tutorial guides, the HUD, pause menu and result screen, the menus,
  options, extras and the intro, ending and Credits movies.
- Gameplay reimplemented from the original binary and compared bit for bit with the original on every recorded input: one
  exercise input for each of the 80 levels (IDENTICAL on Windows x64) and a 28-case targeted suite (IDENTICAL).
- The original's save format: `PlayData.dat` written and read as the original does, so an original save loads.
- Mouse and touch input through the original's touch handling; `F11` / `Alt+Enter` fullscreen and `Esc` / Android back to level
  select. See [controls](../start/controls.md).
- Smooth motion at any display refresh rate: the game still advances 60 ticks per second and is drawn between ticks.
- A resizable PC window and any phone shape: the original canvas centred, with a blurred fill around it (on the PC, letterbox on
  request with `--letterbox` or `HOM_SCREEN_FILL=letterbox`, the only start-up option).
- An optional aim-path hint, off by default.
- The core's unit tests (`hom_core_tests`, and `Tools/android_core_tests.ps1` for a device).

### Not in this repository

The oracle, the comparison harness and its reports, the development aids (aim assist, scripted-run driver and test switches,
scene-graph trace, invalid-number alarm, developer console) and the development records are kept outside this repository. The
documentation describes them as the way the port was built and verified.

### Last changes before this release

- The aim-path hint asks for a new prediction on every tick its worker is free (previously every fourth tick), and restarts its
  replay at each retry or next level, so its update rate no longer falls the longer the game runs.
- Android: taps on the door and level grids work again; a finger's slight drift no longer turns a tap into a drag.
- Android: the bounce rail thumb no longer vanishes when slid (sewer 9 and 10). Moves to the point the finger is already on are
  dropped, as iOS does.
- Touch input passes through one input adapter shared by the game and the stress tests; an interruption cancels a touch in
  progress, including an aim.
- Android release packaging: universal APK, uncompressed native libraries, the public signing key, private crash symbols.
- The packaged Windows game no longer opens a console window.

### Known differences from the original

- Online services are gone: no score service, Game Center rank, analytics, news or cross-promotion. The result screen's Facebook
  button opens the game's Facebook page instead of posting through Facebook's 2011 interface.
- On screens that are not 3:4 the area outside the canvas shows a blurred copy of it; the original had no art there. The iPhone
  layout of the original is not used.
- When several objects break in one tick, the removal order is newest first; the original's order depended on its memory
  allocator. Debris can move differently after such breaks in a few levels (9 of 80 recorded runs).
- The menus' random effects (the marching shadows, the search light) use their own random sequence, so they differ in detail.
- Score totals use Arial bold unless Apple's HelveticaNeue-Bold was supplied at build time.
- On displays that are not 60 Hz, drawing runs up to one tick behind.
- `Esc` and the Android back key go to level select from a level; the original had no back key.

All differences are listed in [where the port differs](../fidelity/divergences.md) and the
[compatibility register](../technical/compatibility-register.md).

### Known limits

- The build was played through on a 32-bit phone (Android 13, armeabi-v7a) only. On a 64-bit tablet (Android 15, arm64-v8a) the
  core tests pass for both ABIs and the game installs as arm64-v8a, starts and loads a save, but it has not been played through
  there.
- 13 levels have no winning play compared with the original yet (they were won by hand in the port).
- On Android, the first finger of the three-finger hint toggle reaches the game as a touch.

## Reporting an issue

Open an issue describing what happened, what the original does (a recording of the original is the best evidence), and the
platform with its version and, on Android, the ABI. See [troubleshooting](../start/troubleshooting.md).
