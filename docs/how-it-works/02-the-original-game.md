# 2. The original game

House of Mice is a physics puzzle for iPhone and iPad from Delusion Studio and Outfit7, whose logos open the game. The player
launches mice with a swipe through the rooms of a house to reach the cat, eating cheese on the way; the code calls the mouse a
bomb. This chapter describes the builds the project
had, the engine they were made with, the formats of their files and the online services they called.

## Three builds

| Build | Executable | Levels | Role in the port |
|---|---|---|---|
| **HD (iPad) 1.0.3** | thin ARMv7 | 80 (four stages of 20) | **Baseline.** Every rule, constant and asset comes from this build |
| iPhone 1.0.2 | fat ARMv6 + ARMv7 | 80 | Sibling. Phone layout (320x480); an older cocos2d revision; two classes the HD build lacks |
| Lite 1.0.4 | ARM | 18 (two stages) | Sibling. The newest code, but a cut-down game; kept for a later class-by-class diff |

Why HD 1.0.3: it is the newest complete build, it has all 80 levels, the highest-resolution atlases and videos, and a newer engine
revision than 1.0.2. The newest version number is not the most complete build: Lite 1.0.4 has 18 levels and its own ending video.

What differs, and how strong the evidence is:

- **Levels.** The 80 `.lvl` files are byte-identical between iPhone 1.0.2 and HD 1.0.3, and Lite's 18 are a subset with identical
  bytes (**proven** by hashes). The level design is therefore the same in the full builds; what changes is layout and art.
- **Engine revision.** HD 1.0.3 and Lite 1.0.4 carry the cocos2d-iphone 1.0.0 line, iPhone 1.0.2 a release-candidate revision
  before 1.0.0 (**supported**; see below).
- **iPhone-only code.** 1.0.2 contains `Layer_GameEndless` and `VRope`, an endless mode. Static analysis **proves** it is dead
  code: nothing outside those classes refers to them, the game scene always creates the normal game layer, and the mode is a stub
  (a random level on a menu background, no score, no menu entry).
- **Phone layout.** The HD executable still contains the iPhone layout branches next to the iPad ones. The port uses only the iPad
  layout; the phone layout is deferred (see [rendering and screen shapes](07-rendering-and-screen-shapes.md)).
- **Lite's fixes.** Whether Lite 1.0.4 fixes game code that 1.0.3 has is not known; the diff of the game classes has not been made.

`House of Mice.ipa` and `HouseOfMice_v1.0.2_os30.ipa` turned out to be the same file (identical SHA-256).

## Engine identification

All three executables embed source paths of `libs/cocos2d/CC*.m`, `CocosDenshion/*.m` and `libs/Box2D/...`, and the bundles use
cocos2d's file types (`.pvr.ccz` atlases with `.plist` frame lists, `.tmx` tile maps, `.fnt` bitmap fonts). The engine family is
**proven**: cocos2d-iphone (Objective-C, OpenGL ES 1.1), the CocosDenshion sound library and Box2D.

No binary contains a cocos2d version string, so the exact revision was found by fingerprints instead: an instance variable
introduced in 1.0.0 (`CCAccelDeccelAmplitude.rate_`) and a method removed in 1.0.1 (`-[CCAnimation initWithName:]`). Both put
HD 1.0.3 and Lite 1.0.4 at 1.0.0 (**supported**; a function-by-function comparison would make it proven). The game's copy is
not always the published 1.0.0 source: its `-[CCMotionStreak update:]` uses the streak's own position rather than world space, so
the bomb's paw-print track scrolls with the map. That was found by playing and confirmed on oracle frames, after a port built from
the published source had it wrong. The rule since then: engine classes are ported from the game's binary, not from a source tree.

**Box2D** is version 2.1.2 as cocos2d-iphone 1.0.0 bundled it, but the game built its own copy (`HouseOfMiceTrunk/libs/Box2D`)
with two constants changed (**proven** by bit-exact traces and the instructions that use them):

| Constant | Stock | Game | Effect |
|---|---|---|---|
| `b2_velocityThreshold` | 1.0 | 0.0 | Restitution applies to every approaching contact point, however slow. The contact solver compares with zero as an immediate, which is why a check of constant pools missed it |
| `b2_maxPolygonVertices` | 8 | 12 | Polygon shapes are larger in memory; one loop bound in time-of-impact changes |

The port carries both in its vendored copy (`Port/HouseOfMice/third_party/Box2D_2_1_2/HOM_DEVIATIONS.md`); see
[the simulation core](04-simulation-core.md).

## Assets and how they are converted

The port loads the shipped data in its original formats where it can. Static data is converted once, at build time, by
`Tools/prepare_assets.py`; nothing is converted while the game runs.

| Format | What it really is | In the port |
|---|---|---|
| `.lvl` (80) | Text: a header (level id, stage, name, map, bomb count) and one line per object | Read as shipped, with the original's `scanf` formats; see [levels and objects](05-levels-and-objects.md) |
| `-hd.tmx` | Tiled maps for the retina/iPad resolution; on iPad a second `-ipad_frame-hd.tmx` frame map is drawn under the level map | Loaded as shipped; the map size used by the physics comes from the TMX |
| `.pvr.ccz` + `.plist` | Texture atlases: zlib-compressed PVR v2, RGBA8888, premultiplied alpha; frame rectangles written without spaces | Converted to PNG with the alpha un-premultiplied; frame lists used as shipped |
| `.png` | 19 of the 83 PNGs are Apple "CgBI" files (BGRA, premultiplied, raw deflate), as Xcode's PNG crusher writes them: fonts, notifications, the mouse track, icons | Decoded to standard PNG. A copied CgBI font page made the first in-game UI build crash at start |
| `.fnt` | Bitmap fonts whose pages are named without `-hd`; cocos2d 1.0 adds the suffix when it loads them | Page names rewritten to the `-hd` files |
| `.caf` (45) | Not Core Audio Format: AIFF, 16-bit big-endian PCM, mono, 20,990 to 22,050 Hz | Converted to WAV at the original sample rate, lossless |
| `.mp3` (2) | Music, 22.05 kHz | Music; see [sound](09-sound.md) |
| `.mp4` | H.264 768x1024 with AAC: the intro and the ending with credits | Copied; the Credits screen, which starts the ending video at 18 seconds, uses a copy cut frame-accurately at that point |

The entity type table (33 records describing each object's sprite, physics shape, hit points and sounds) is not read from a file:
the original builds it in code. The port's table was generated from a dump of the running original, so no value in it was typed by
hand. Sprite sizes used for hit tests and box shapes are generated from the shipped atlases in the same way.

One font is not in the bundle: the "Grand Total" and "Area Total" labels use the iPad's system HelveticaNeue-Bold. The port uses
that face when a copy is supplied locally (it is Apple-licensed and not in the repository) and falls back to a system bold face.
See [menus, UI and movies](08-menus-ui-and-movies.md).

## Online services

The original was built around services that no longer exist or have no equivalent off iOS. None of them affects gameplay: the
oracle runs offline too, and the traces are bit-identical on that path.

| Service | What the original does | In the port |
|---|---|---|
| cocoslive (score server) | Linked, but no method of its classes was called in any of 98 instrumented oracle runs (80 levels, rails, UI paths, next level) | Not ported (**proven** unused at run time) |
| Game Center | Signs in at launch; on the main menu and level select shows a rank label when available; submits a new total score | Takes the original's own "Game Center not available" path: no rank label, no submission |
| Facebook | A session set up at launch; on a new best score the result screen shows a Facebook button that posts the score | The button appears under the same rule and opens the game's Facebook page in the browser; the old posting interface is shut down. Twitter and "Buy full version" callbacks exist in the code but have no button in HD 1.0.3, so none is built |
| Flurry (analytics) | Started by the app delegate | Omitted |
| Outfit7 news and promotion | A cross-promotion "apps grid" button and news on the main menu | Omitted (the button is not visible in the offline oracle's frames either) |

Behaviour with these services reachable was never observable (the emulator has no network), so it is untested on both sides. Each
row is an entry in the [compatibility register](../technical/compatibility-register.md) (S1 to S4).

## See also

- [Divergences](../fidelity/divergences.md) and [shipped behaviour kept](../fidelity/shipped-behaviour-kept.md).
- [Data sources](../technical/data-sources.md): what was used from where.
- [Sound](09-sound.md) and [menus, UI and movies](08-menus-ui-and-movies.md) for the converted audio and video.
