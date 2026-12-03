# 12. Platforms

The port runs on Windows (64-bit) and Android (32-bit and 64-bit ARM). The game logic is the same code on all of them,
built so that floating-point arithmetic rounds exactly as on the original iPad's processor. The whole game has been played to the
end on a 32-bit Android phone; the 64-bit Android build passes the core tests on a 64-bit tablet and starts there, but has
not been played through.

## Summary

| Platform | Compiler | Status |
|---|---|---|
| Windows x64 | MSVC (Visual Studio 2022 Build Tools) | the reference build: every oracle comparison runs on it |
| Windows x86 | - | not built in this repository (see below) |
| Android armeabi-v7a | NDK r27d (clang) | played to the end on a device; core tests pass on the device |
| Android arm64-v8a | NDK r27d (clang) | core tests pass on a 64-bit tablet; installs, starts and loads a save there; not played through |
| iOS, macOS, Linux, Web, UWP | - | not built (see below) |

Build steps are in [building from source](../release/building-from-source.md).

## The float policy

The simulation is compared with the original bit for bit, so every platform must round floating-point operations the same way the
original's ARMv7 VFP code does: in single precision, one rounding per operation, with multiply and add as separate steps. Three
rules in the core enforce this (see [the simulation core](04-simulation-core.md)):

- **No fused multiply-add and no fast math.** MSVC builds the core with `/fp:precise`; clang with `-ffp-contract=off
  -fno-fast-math` (`core/CMakeLists.txt`). Compilers for ARM64 and clang fuse multiply-add by default, which would change results.
- **Transcendental functions through double.** `sinf`, `cosf`, `atan2f` and the others are computed as the double-precision function
  of the value, rounded to float, in both the oracle and the port. This makes the two agree on every platform. Square root, floor,
  ceiling and absolute value stay exact IEEE operations. It is a registered exception: what Apple's iOS 4 library returned exactly
  has not been measured (register E1).
- **A tripwire.** `hom_core_tests` includes a contraction probe (built with the core's flags, it must see the unfused result) and
  118 reference values of the math functions recorded on the verified Windows build. A toolchain that fuses, or a C library that
  rounds differently, fails these tests before any gameplay can drift.

## Windows

**x64** is built with MSVC from the CMake project (`Port/HouseOfMice/CMakeLists.txt`), in Release and RelWithDebInfo. The engine is
configured lean: Axmol's own physics (whose Box2D 2.4 and Chipmunk symbols clash with the vendored Box2D 2.1.2), 3D, Lua, the
editor extensions, HTTP and websockets are turned off. Axmol's stackable actions are disabled so moves behave as in cocos2d 1.0.
The Release executable carries no symbols; a PDB is written next to it for crash stacks, stays private, and the executable
records only its file name. The Windows console window, on by default in Axmol's template, is not opened: console writes caused
two start-up hangs in 480 test runs, and none in 351 runs after the change. (The development build can still open it with a
switch, register P12; that switch is not included in this repository.)

**x86** is not built in this repository. MSVC's 32-bit code does float arithmetic on the x87 unit and keeps intermediate results
in extended precision, so a multiply followed by an add behaves as if fused, and the contraction probe fails. During development
the gameplay core was built with clang-cl (SSE scalar instructions, one rounding per operation, like the x64 and ARM builds) and
linked into the MSVC app; all 80 level comparisons against the original were identical on that build. The release keeps
Windows x64 only.

The PC window and its keys are described in [controls](../start/controls.md) and
[rendering and screen shapes](07-rendering-and-screen-shapes.md).

## Android

The Android project is `Port/HouseOfMice/proj.android`, built with Gradle and the NDK.

| Setting | Value |
|---|---|
| ABIs | armeabi-v7a and arm64-v8a in one universal APK (`Tools/package_android.ps1`) |
| NDK | r27d (27.3), the LTS release; the older r23d is no longer downloadable |
| minSdk / targetSdk | 23 (Android 6.0) / 36 |
| Native libraries | stored uncompressed and loaded from the APK, so there is no second copy on the device |
| Assets | sounds, music, movies and fonts stored uncompressed |
| Release | minified, signed with the port's published key (`Signing/README.md`), so later builds signed with it update an installed copy without losing the save; another key can be passed on the command line |

Android-specific behaviour, each registered in the [compatibility register](../technical/compatibility-register.md):

- **One finger.** The original's view never enabled multiple touches, so iOS delivered only the first finger. `AppActivity`
  turns multi-touch off and the level takes the first touch until it ends (register P1). Multi-touch on hardware has not been tested
  beyond this setting.
- **Touch slop.** The door and level grids take a move only after the finger leaves an 8 dp slop. Android reports a resting
  finger's drift as moves, and the original grid turns any move into a drag that never activates, so taps on doors did nothing
  until this was added. A press drifting 2 pixels now opens a door; a swipe still pages. The PC build is unchanged. See
  [touch input](06-touch-input.md).
- **Repeated moves.** A move to the point the game already has is not delivered, as UIKit does not send one. A zero-length move
  turned the rail thumb into an invalid number and it vanished, which left sewer levels 9 and 10 stuck on the phone until this
  was fixed.
- **Lifecycle.** Going to the background saves the game, cancels the touch in progress and pauses audio; the view is refitted when
  the surface changes size (split screen, foldables; not yet tried on a device). The back key goes to level select.
- **Aim-path hint switch.** Three presses with three fingers, each within a second, toggle the hint. The game still receives the
  first finger of each press, which can fire a loaded cannon or press a button (known).
- **Diagnostics.** The development build adds logcat diagnostics (the invalid-number alarm, the hint's replay cost). They are
  development aids and are not included in this repository.

### What ran on which device

- **A 32-bit phone (Android 13, armeabi-v7a).** The universal release APK was installed and the owner
  played the whole game to the end with no visible bug. `hom_core_tests` (the float tripwire included) pass on the device for
  armeabi-v7a. Frame pacing showed no frame over 1.5 refresh periods, measured by hand and not saved. The
  aim-path hint replayed in 3.2 to 7.8 ms per prediction there.
- **A 64-bit tablet (Android 15, arm64-v8a).** The core tests pass for both ABIs (`Tools/android_core_tests.ps1`): ARM64 is the
  platform where a compiler is most likely to fuse multiply-add, and the float probe and libm golden values show it does not. The
  game installs there as arm64-v8a, starts, and loads a save with every level cleared; it has not been played through on 64-bit.
- The owner's plays on the phone were not recorded on the oracle, so they show the game works there, not that it is
  bit-identical; the bit-exact claim rests on the core tests passing on the devices and on the PC comparisons.

## Platforms that are not built

Axmol's project template also brings folders for iOS and macOS, Linux, the web and UWP. They were never built, packaged or tested
and are not included in this repository. The original was an iOS game, but an iOS build of the port has never been attempted.
`proj.win32` is used: it holds the Windows entry point and the icon resource.

## See also

- [Time and frame pacing](11-time-and-frame-pacing.md)
- [Building from source](../release/building-from-source.md)
- [Build validation](../release/build-validation.md)
- [Troubleshooting](../start/troubleshooting.md)
