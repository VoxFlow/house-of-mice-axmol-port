# House of Mice: Axmol C++ port (Windows and Android)

> **Notice.** House of Mice is the property of its rights holders; the game's boot screens show the Outfit7 and Delusion
> Studio logos. This repository is an unofficial, non-commercial preservation and research project and is not affiliated with or
> endorsed by the rights holders. It includes the original game's assets so that it builds as it is; they remain the rights holders' property. See the
> [disclaimer](docs/start/disclaimer.md). The documentation was produced with AI assistance and reviewed by the maintainer;
> treat it as a technical record that may contain errors.

This project rebuilds the iPad game House of Mice HD 1.0.3 (cocos2d-iphone 1.0.0, Box2D 2.1.2) as a native C++ program on
the Axmol 2.11.5 engine, for Windows (64-bit) and Android (32-bit and 64-bit ARM). The original was an iOS 4 era
physics puzzle game of 80 levels in four stages; it no longer runs on current iPads.

The guiding rule throughout was fidelity to the shipped game. The gameplay is a platform-free C++ core rebuilt from the
original's code and checked against the original itself: the original runs in a patched iOS emulator (the *oracle*) that
records every physics body, random number and sound call of every tick, and the port must produce the same records bit for bit.
Every place where the port differs from the original is recorded with its reason and evidence.

## Playing

Ready-made Windows x64 and Android packages are on the [releases page](../../releases). See
[download and run](docs/start/download-and-run.md) and [controls](docs/start/controls.md).

## Building from source

The repository builds with CMake (Windows: Visual Studio 2022) and Gradle with NDK r27d
(Android). Axmol 2.11.5 is not included: clone it into `Vendor/axmol` and set `AX_ROOT` to that folder for the build shell. See
[building from source](docs/release/building-from-source.md).

## Repository contents

| Here | What it is |
|---|---|
| `Port/HouseOfMice/core` | The platform-free gameplay core and its unit tests (`hom_core_tests`) |
| `Port/HouseOfMice/Source` | The Axmol app: drawing, menus, sound, saves, input, the aim-path hint |
| `Port/HouseOfMice/third_party`, `proj.win32`, `proj.android`, `cmake` | The game's Box2D 2.1.2 copy, the Windows and Android projects, the CMake modules |
| `Tools` | Asset and icon conversion, packaging for Windows and Android, the Android core-test runner |
| `Signing` | The port's public Android signing key (published on purpose) |
| `Original/HD_1.0.3` | The original game's assets (art, sound, maps, levels, video), as shipped; not the executable |
| `ORIGINAL_MANIFEST.sha256` | Hashes of the original bundles, to check those files |
| `docs` | This documentation |

Deliberately not here: the original executable, Apple's HelveticaNeue font, Axmol, and the development harness and records. The
port was verified with an oracle (the original running in a patched emulator), comparison tools, reference traces and project
records that are kept outside this repository; the documentation describes how they were used and what they showed. See the
[code map](docs/technical/code-map.md).

## Documentation

| Section | Contents |
|---|---|
| [Start here](docs/start/what-is-this.md) | What the project is, download and run, controls, disclaimer, credits, glossary, troubleshooting |
| [How it works](docs/how-it-works/01-overview.md) | The pipeline and each subsystem: the original game, the oracle, the simulation core, levels and objects, touch input, rendering, menus, sound, saves, timing, platforms |
| [Fidelity](docs/fidelity/shipped-behaviour-kept.md) | Original behaviour that was verified and kept, and every place the port differs |
| [History](docs/history/project-phases.md) | Project phases and claims that were later corrected |
| [Quality](docs/quality/testing-and-validation.md) | How the port was tested, the failure ledger, lessons learned, working with AI agents |
| [Release](docs/release/building-from-source.md) | Build instructions, validation matrix, release notes |
| [Technical](docs/technical/code-map.md) | Code map, compatibility register, oracle formats, verification tools, data sources, open questions |
| [Reusable notes](docs/knowledge/porting-cocos2d-iphone-to-axmol.md) | Techniques that apply to other cocos2d-iphone era ports |

## Scope

- **Platforms:** Windows 10/11 (x64); Android 6.0 (API 23) and later (armeabi-v7a and arm64-v8a). The other platforms of the
  Axmol project template are not built and their folders are not included.
- **Content:** the full game as shipped in HD 1.0.3: all 80 levels of the living room, kitchen, cellar and sewer, the tutorial,
  menus, extras, intro and credits movies, sound and saves.
- **Not included:** online features of the original (Facebook, Game Center, score servers, the publisher's news and promotion
  feeds, store links). The game contacts no server; the result screen's Facebook button opens the game's
  Facebook page in the browser.
