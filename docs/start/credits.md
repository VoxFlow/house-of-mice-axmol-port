# Credits

## Original game

House of Mice HD 1.0.3 for iPad (2011). All original content belongs to its rights holders. The game's boot sequence shows the
Outfit7 loading screen and the Delusion company logo; the HD build's bundle identifier is
`com.outfit7.delusionstudio.houseofmiceipad` and the iPhone build's `net.delusionstudio.houseofmice`. The game's Facebook page is
`facebook.com/houseofmice`.

The original was built with cocos2d-iphone 1.0.0, Box2D 2.1.2 (the copy bundled with cocos2d-iphone 1.0.0, with two constants
changed by the game) and CocosDenshion. Those libraries, as shipped inside the game, are part of the original and remain under
their own terms.

## Port

The port, its tools and this documentation were produced by the project maintainer with AI assistance (Claude Code). Fresh-context
AI reviewers audited claims, verification tools and code at several points; every finding was checked against the original
binary or the oracle before it was accepted.

## Third-party software in the port

| Software | Version | Use | Shipped |
|---|---|---|---|
| Axmol | 2.11.5 (tag commit `6c0dce6d`) | Target engine (MIT license) | Yes |
| Box2D | 2.1.2 as bundled with cocos2d-iphone 1.0.0, plus the game's two constant changes (`Port/HouseOfMice/third_party/Box2D_2_1_2/HOM_DEVIATIONS.md`) | Physics, compiled into the gameplay core (zlib license) | Yes |
| Axmol's prebuilt third-party libraries | As fetched by the Axmol 2.11.5 build | OpenAL, curl, OpenSSL, zlib, ANGLE and others, as the engine links them | Yes, as DLLs on Windows |

## Tools used to make the port

| Software | Version | Use | Shipped |
|---|---|---|---|
| touchHLE | Source at commit `ca1de89c`, plus a local patch (not included in this repository) | The oracle: runs the unmodified original with a virtual clock, scripted touches and traces (MPL-2.0). Local tooling only; the patch is never submitted upstream, because touchHLE's contribution rules exclude AI-generated code. | No |
| Boost | 1.81.0 headers | touchHLE build dependency | No |
| IDA Pro | 9.4 (idalib) | Read-only analysis of the original ARMv7 binary | No |
| cocos2d-iphone | 1.0.0-rc3, 1.0.0, 1.0.1 source | Reference for engine behaviour and version identification | No |
| Box2D (upstream) | 2.1.2 (commit `b2f45a8b60`) | Reference baseline | No |
| Microsoft Visual C++ | MSVC 19.44 (Visual Studio 2022 Build Tools) | Windows app build | No |
| Android NDK | r27d (27.3.13750724) | Android build | No |
| CMake, Ninja, Gradle | CMake 4.x, Gradle 9.7.1 | Build systems | No |
| ffmpeg | As installed | Lossless audio conversion and the frame-accurate cut of the Credits video at build time | No |
| Python | With NumPy and Pillow | Asset conversion and verification tools | No |
| Xcode 3.2.6 and iOS SDK 4.3 | - | Identifying the original toolchain; a matching rebuild was deferred | No |

The original's score labels use Apple's HelveticaNeue-Bold. That font is Apple-licensed and is not in the repository; the asset
script uses it only if the builder supplies it from a Mac (`Original/MacFonts/`), and Arial bold otherwise.

Algorithms of Apple's open-source Libc `rand()` and `random()` were reimplemented from their source (BSD license) so that the
port draws the same random numbers as the original.

## See also

- [Disclaimer](disclaimer.md)
- [Data sources](../technical/data-sources.md)
