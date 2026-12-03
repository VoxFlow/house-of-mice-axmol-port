# Build validation

Checks run on a release build before it is handed out, and the results of the current build. The gameplay checks compare the
port with the unmodified original running in the oracle; the others check the package itself.

Only the core unit tests can be run from this repository. The gameplay and screen checks ran in the development tree with the
oracle and the comparison tools, which are kept outside this repository (see
[verification tools](../technical/verification-tools.md)); their results are reported here because they are what the release
rests on.

## Gameplay against the original

| Check | Tool | Pass condition | Current result |
|---|---|---|---|
| Core unit tests, including a float probe and libm golden values | `hom_core_tests` (included; `Port/build/win64/core/<config>/`, and `Tools/android_core_tests.ps1` on a device) | No failure; the float probe fails if a compiler fuses a multiply and an add | PASSED on Windows; PASSED on a 32-bit phone (Android 13) for armeabi-v7a; PASSED on a 64-bit tablet (Android 15) for both ABIs |
| All 80 levels, one recorded exercise input each | `compare_all` (development) | Every run IDENTICAL: bodies and solver lines bit for bit, random draws (tick, call site, value), sound calls in order | 80 of 80 IDENTICAL on the Windows x64 build |
| Targeted suite: living room levels 1 to 6, rails, cannons, warps, Tesla coils, magnets, fans, hit-test edges, same-tick and multi-move touches | `compare_lr1` (development) | Every case IDENTICAL over every oracle tick | 28 of 28 IDENTICAL |
| Input stress: every recorded oracle input and synthetic gestures on every touch target in the 80 levels, through the shipped input adapter | `hom_input_stress` (development) | No invariant broken, no tool error | 6,888 runs in 296 invocations, 0 failures |
| Save file | `save_check` (development) | `PlayData.dat` value-identical to the original's (keys, integers, reals as float bits), and the original's save read exactly | 2 of 2 in the last recorded run |

Every development check named the binary it ran and refused one older than its sources, because a check once passed on a binary
built before the change it was meant to test. The comparisons replay the oracle's reference traces, which are kept with the
development tree; running the oracle itself was needed only to record new references.

### Stripping the development code

The release repository is exported from the development tree with the oracle trace output, test drivers and development aids
removed. The release checklist requires, before the export is accepted: the development tree still 80 of 80 and 28 of 28
IDENTICAL; a per-tick state hash, from the core's public interface, equal between the development core and the stripped core on
every oracle input; and the export building from a clean copy on every target, with `hom_core_tests` passing and the PC build
playing a level with converted assets.

Results for this repository's export:

- Development tree after the stripping guards were added: 80 of 80 and 28 of 28 IDENTICAL.
- Development core against the stripped core: 108 of 108 runs (every oracle input of both suites), every per-tick state hash
  equal.
- Fresh configure and build of the export, with Axmol 2.11.5 from `AX_ROOT`: Windows x64 Release (app and `hom_core_tests`)
  succeeded and `hom_core_tests` PASSED; the Android release APK built with both ABIs (armeabi-v7a and arm64-v8a) and was
  signed with the public key. The compiler warnings in both builds are all in Axmol's bundled third-party libraries, none in
  the port's code. The x64 build reached the main menu with converted assets.
- The export's scan found no home-folder path, user or account name, e-mail, device model or serial, no development switch
  other than `HOM_SCREEN_FILL`, and no image other than Axmol's template launcher icons.

### What these results cover

A bit-exact comparison proves the behaviour its input exercises. One input per level reaches the win in only some levels; across
all recorded inputs, 67 of the 80 levels have a winning play compared with the original. The 13 others (ce10, ce13, ce15, kc03,
kc06, kc18, lr20, sw03, sw08, sw12, sw14, sw16, sw20) were won by hand in the port on Android but those plays were not recorded on
the oracle.

The comparisons take the order in which several objects are removed in one tick from the oracle's memory addresses. The shipped
game uses newest-created first instead, which matched the original in 71 of 80 level runs when it was measured; in the other 9,
debris and some obstacles move differently after a multi-object break (register P6, kept by decision).

## The application and screens

| Check | Method | Pass condition |
|---|---|---|
| Play mode equals scripted mode | `play_sweep` (development): the 80 inputs played in play mode at 75, 144 and 500 frames per second against scripted mode of the same build | Tick-for-tick identical (240 of 240 when measured) |
| Screens and menus | Oracle frame dumps paired with app captures and the scene-graph trace (development) | Differences reviewed and explained; the scripted runs used letterbox so the blurred fill did not affect them |
| Aim-path hint | `hom_rebase_check` and `hint_check` (development) | Rebased replays identical to the live game; drawn paths match the actual paths |

## The package

| Check | Method | Pass condition |
|---|---|---|
| Release builds | Build Windows x64 (Release and RelWithDebInfo) and the Android release APK | All succeed; no compiler warnings in the port's own code |
| Windows folder content | List `Port/dist/HouseOfMice-win64` | Only the executable, the engine DLLs, `axslc` and `Content/hom`; no PDB, logs, captures or saves |
| Android APK | `Tools/package_android.ps1` | Signed with the public port key, SHA-256 written to `sha256.txt`, both ABIs present |
| No development switches | Search the source | No test switch or development aid left; the only option is the PC letterbox (`--letterbox`, `HOM_SCREEN_FILL=letterbox`); the game opens no console |
| No personal data | Search the executable and the source tree for user paths | None (the Release PDB path is stored as a file name only) |
| First launch | Start with no save | Loading screen, logo, main menu; the intro plays on first entry |
| Device play | Install the APK and play | On a 32-bit phone (Android 13, armeabi-v7a): the whole game to the end, no visible fault. On a 64-bit tablet (Android 15, arm64-v8a): installs as arm64-v8a, starts and loads a save with every level cleared; not played through |

## Not covered

- arm64-v8a has not been played through; its core tests pass on a 64-bit tablet (both ABIs).
- Multi-touch hardware on Android: the port sets single touch, untested on a device beyond normal play.
- Frame pacing with real vsync at refresh rates other than 60 Hz and on variable-refresh displays.
- Video content: the oracle does not play video, so the intro, ending and Credits movies were checked in the app only.

## See also

- [Building from source](building-from-source.md)
- [Testing and validation](../quality/testing-and-validation.md)
- [Verification tools](../technical/verification-tools.md)
