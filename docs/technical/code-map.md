# Code map

Where everything in this repository sits and what it is for. The port has two halves: a platform-free gameplay core that was
compared bit for bit with the original, and an Axmol app that draws it, plays its sounds and turns mouse or touch input into the
core's touch events. Around them sit the build and packaging scripts and the signing key. The oracle, the verification tools, the
analysis records and the development records are not in this repository; they are listed at the end.

Paths below are relative to the repository root.

## Gameplay core: `Port/HouseOfMice/core`

Engine-independent C++ with no Axmol, rendering or audio. It runs headless, which is how every gameplay change was judged against
the oracle during development. See [the simulation core](../how-it-works/04-simulation-core.md).

| Path | What it is | Explained in |
|---|---|---|
| `core/CMakeLists.txt` | Targets `hom_box2d`, `hom_core` and `hom_core_tests`; the float compile policy (`hom_float_policy`) | [Building from source](../release/building-from-source.md), register P5 |
| `core/include/hom/game.h`, `core/src/game.cpp` | The game: every entity class the 80 shipped levels use, the level timeline, touch handling, the snapshot the app reads, the rebase record for the aim-path hint | [Simulation core](../how-it-works/04-simulation-core.md), [levels and objects](../how-it-works/05-levels-and-objects.md) |
| `core/include/hom/actions.h`, `core/src/actions.cpp` | The timing part of cocos2d-iphone 1.0 actions (interval stepping, sequences, instant callbacks, the action-manager pass) | [Time and frame pacing](../how-it-works/11-time-and-frame-pacing.md) |
| `core/include/hom/apple_random.h`, `core/src/apple_random.cpp` | Apple Libc `rand()` and `random()` (Park-Miller and the additive generator), as the oracle fork uses | Register O4, N1 |
| `core/include/hom/hom_math.h`, `core/include/hom/box2d_prefix.h` | Float math policy: transcendental float functions in double, rounded once; a forced include routes Box2D's calls through it | Register P4, E1 |
| `core/include/hom/level_file.h`, `core/src/level_file.cpp` | The shipped `.lvl` text format, read with the original's `scanf` formats | [Levels and objects](../how-it-works/05-levels-and-objects.md) |
| `core/include/hom/ref_table.h`, `core/src/ref_table.cpp` | The entity type table (the original's `EntityRefData` records) | [Data sources](data-sources.md) |
| `core/include/hom/sprite_sizes.h`, `core/src/sprite_sizes.cpp` | Entity sprite frame sizes for hit tests | [Touch input](../how-it-works/06-touch-input.md) |
| `core/include/hom/score.h` | Score and high-score rules shared by the core and the app's save | [Saves and progression](../how-it-works/10-saves-and-progression.md) |
| `core/include/hom/touch_adapter.h` | The input adapter (`hom::TouchAdapter`): one finger, whole points, no zero-length moves | [Touch input](../how-it-works/06-touch-input.md), register P1 |
| `core/src/float_probe.cpp` | A multiply-add contraction probe compiled with the core's flags, used by `hom_core_tests` | Register P5 |
| `core/src/world_image.h`, `core/src/world_image.cpp` | The allocation state an empty Box2D world keeps, captured for the aim-path hint's rebase | Register A5 |
| `core/generated/ref_table.inc`, `core/generated/sprite_sizes.inc` | Generated data (committed): the type table from an oracle dump, sprite sizes from the shipped atlases. Never edited by hand | [Data sources](data-sources.md) |
| `core/tests/hom_core_tests.cpp` | Unit tests with expected values from independent sources (published reference values, the oracle dump, IEEE definitions), including the float probe and 118 golden maths values | [Verification tools](verification-tools.md) |

## Box2D: `Port/HouseOfMice/third_party/Box2D_2_1_2`

Box2D 2.1.2 as cocos2d-iphone 1.0.0 bundled it. `BOX2D_FILES.sha256` pins the 72 files as bundled; `HOM_DEVIATIONS.md` lists the
two constants the game's own copy changed (`b2_velocityThreshold` 0, `b2_maxPolygonVertices` 12) and the private members the
rebase code reaches without editing the sources. See [porting cocos2d-iphone to Axmol](../knowledge/porting-cocos2d-iphone-to-axmol.md).

## App: `Port/HouseOfMice/Source`

The Axmol front end. It reads the core's snapshot and never changes game state.

| File | What it is | Explained in |
|---|---|---|
| `AppDelegate.*` | Start-up, frame interval, background handling, screen-fill installation | [Platforms](../how-it-works/12-platforms.md) |
| `PlayScene.*` | One level: the frame loop, touches into the core, ticks, presenter, hint hooks | [Time and frame pacing](../how-it-works/11-time-and-frame-pacing.md), [touch input](../how-it-works/06-touch-input.md) |
| `Presenter.*` | Visuals and sounds per entity class, from the core's events | [Rendering](../how-it-works/07-rendering-and-screen-shapes.md), [sound](../how-it-works/09-sound.md) |
| `Ribbon.*` | Native port of the game's `CCMotionStreak` / `CCRibbon` (the bomb's paw track) | [Rendering](../how-it-works/07-rendering-and-screen-shapes.md) |
| `GameUI.*`, `Guides.*` | HUD, pause menu, result screen; tutorial guides | [Menus, UI and movies](../how-it-works/08-menus-ui-and-movies.md) |
| `Menus.*` | Logo, main menu, options, stage and level select, extras, movies, loading screens | [Menus, UI and movies](../how-it-works/08-menus-ui-and-movies.md) |
| `Document.*` | `CDocument`: the `PlayData.dat` save, records, unlocks, scores | [Saves and progression](../how-it-works/10-saves-and-progression.md) |
| `Audio.*` | `SimpleAudioEngine` stand-in over Axmol's audio engine | [Sound](../how-it-works/09-sound.md) |
| `HomActionManager.h` | Axmol's action manager with cocos2d 1.0's pass order | Register P9 |
| `DrawSmoother.h` | Draws between the last two ticks at any refresh rate (enhancement) | Register P8 |
| `FrameClock.*` | The time step of each tick, as cocos2d 1.0's director computed it on a 60 Hz clock; shared by the play scene and the aim-path hint | [Time and frame pacing](../how-it-works/11-time-and-frame-pacing.md) |
| `ScreenFill.h` | Letterbox and blurred fill for screens that are not 3:4 (the blurred fill is an enhancement) | Register P2 |
| `UiUtil.h` | Sprite-frame helpers, cocos2d 1.0 fade and repeat semantics | Register A1 |
| `AimHint.*` | The aim-path hint (opt-in player aid, enhancement) | Register A5 |

## Platform projects

| Path | What it is |
|---|---|
| `Port/HouseOfMice/CMakeLists.txt`, `cmake/` | The Axmol project build: how Axmol is found, lean engine options, the icon and PDB settings |
| `Port/HouseOfMice/proj.win32/` | Windows entry point (`main.cpp`) and icon resource |
| `Port/HouseOfMice/proj.android/` | Gradle project: `app/build.gradle` (packaging, signing, icon source), `AppActivity.java` (single touch, the three-finger hint toggle), `app/jni/main.cpp` |

The game's converted assets go to `Port/HouseOfMice/Content/hom/` and the generated icons to `Port/HouseOfMice/icons/`; both are
made on the builder's machine and are kept out of the repository by `.gitignore`. Build steps:
[building from source](../release/building-from-source.md).

## Tools

| Path | What it is | Explained in |
|---|---|---|
| `Tools/prepare_assets.py` | Converts the builder's copy of the original into `Content/hom/` (PVR to PNG, CgBI decoding, CAF to WAV, the Credits cut) | [Building from source](../release/building-from-source.md), [the original game](../how-it-works/02-the-original-game.md) |
| `Tools/prepare_icons.py` | Makes the Windows and Android icons from the original's artwork | [Building from source](../release/building-from-source.md) |
| `Tools/package_pc.ps1` | Collects the Windows x64 Release build and the assets into a standalone folder | [Building from source](../release/building-from-source.md) |
| `Tools/package_android.ps1` | Builds the universal release APK and collects it with its private symbols | [Building from source](../release/building-from-source.md) |
| `Tools/android_core_tests.ps1` | Builds `hom_core_tests` with the NDK for each Android ABI and runs it on a connected device | [Verification tools](verification-tools.md) |
| `Tools/core_only_cmake/` | A top-level CMake wrapper that builds the core alone (used by `android_core_tests.ps1`) | [Verification tools](verification-tools.md) |

## Other files

| Path | What it is |
|---|---|
| `Signing/` | The port's public Android signing key and its README, published on purpose (register P14) |
| `Original/HD_1.0.3/` | The original HD 1.0.3 assets as shipped (atlases, maps, levels, sounds, music, videos, bitmap fonts (`.fnt`)); the executable and the entitlement files are left out |
| `ORIGINAL_MANIFEST.sha256` | Hashes of the original bundles (all three builds), to check those files |
| `README.md`, `docs/` | The front page and this documentation |

## Not included

These were used to build and verify the port and are kept outside this repository:

- The original executable, the iPhone 1.0.2 and Lite 1.0.4 builds, the IDA databases and the reference source trees (cocos2d-iphone, upstream Box2D, touchHLE).
- The oracle: the touchHLE fork patch, its runner, the recorded input scripts, batch lists and guest saves, and the oracle
  reference traces. See [oracle and traces](oracle-and-traces.md).
- The verification tools: the comparison drivers and judges, the coverage maps, the mechanics matrix and method ledger, the
  solvers, mutation runners, screen and scene-graph comparisons, the stale-binary guard, and the core's development tools
  (`hom_trace_cli`, `hom_input_stress`, `hom_rebase_check`). See [verification tools](verification-tools.md).
- The development aids in the app (the aim assist, the scripted-run driver and its test switches, the scene-graph trace, the
  invalid-number alarm, the developer console) and the trace output in the core.
- The analysis records (source contracts, subsystem specifications, the sound map) and the binary-reading aids.
- The development records: the full compatibility register, the blocker ledger, the branch table, the list of disproved
  hypotheses, the gate files and the run reports. These pages carry them in reader form:
  [compatibility register](compatibility-register.md), [failure ledger](../quality/failure-ledger.md),
  [open questions](open-questions.md), [corrected claims](../history/corrected-claims.md).
- The Axmol project template's unused platform folders and sample files.
- Axmol itself: the builder clones it (see [building from source](../release/building-from-source.md)).

Comments in the source still cite these records where a rule or value came from: contract numbers (`C019`), register
entries (`A5`, `P8`), subsystem specifications (`SourceTruth/...`), development tools (`Tools/port/...`, `core/tools/...`) and
run reports (`Reports/...`). Those paths are not in this repository; the register entries are in the
[compatibility register](compatibility-register.md), and the pages above describe the rest.

## See also

- [Verification tools](verification-tools.md)
- [Oracle and traces](oracle-and-traces.md)
- [Building from source](../release/building-from-source.md)
