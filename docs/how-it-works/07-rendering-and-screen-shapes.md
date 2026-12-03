# 7. Rendering and screen shapes

The original draws a single portrait picture, 768 by 1024 points, on an iPad. The port draws the same picture with Axmol, from
the same artwork, in the same order. On screens of another shape, the canvas stays unchanged and centred, and the space around it
is filled with a blurred copy of the canvas, or with black bars on request.

## How the original draws

House of Mice HD 1.0.3 uses cocos2d-iphone 1.0 on OpenGL ES 1.1. The director runs from the display link at 1/60 s, in portrait,
at content scale 1: the iPad build uses the high-resolution (`-hd`) atlases on a non-Retina iPad. Everything is a cocos2d scene
graph: nodes with a position, rotation, scale and opacity, drawn in z order and then in the order they were added.

The game scene (`Scene_Game`) holds these layers, from back to front:

| Node | z | Contents |
|---|---|---|
| `Layer_Game` | 0 | the level: the tiled map and everything on it |
| `UserInterfaceLayer` | 1 | the HUD and the tutorial guides |
| `UII_MainMenu`, `UII_Result` | 2 | the pause menu and the result screen |
| sprite batch node | 6 | the shared interface atlas |
| white colour layer (tag 0x400) | 100 | the level flash |

Inside `Layer_Game`, the level is a TMX tiled map. On the iPad a second map, the level's `-ipad_frame-hd` map, sits under it at
x = -64 and adds the decorative frame at the sides: the playfield is 640 points wide inside the 768-point screen. Every game
object is a node on the map, with a z by class: warps 1; the bomb, obstacles, walls, fans, magnets, Tesla coils, rails and spikes 2;
the cat and cannons 3; cheese 4. The aim trace, the bomb tracks and the bomb-tail fireworks sit at z 1, the cannon ignition sparks
at z 5. The bomb's death burst is a separate sprite on `Layer_Game` at z 100, fixed in screen space where the bomb died.

After each physics step, `-[Layer_Game update:]` copies every moving body's position to its sprite (body position times 64 on the
iPad) and turns non-bomb objects to the body angle, truncated to whole degrees. The bomb's rotation comes from its heading, not the
body. The camera is the map's position: x is fixed at 64 on the iPad, y follows the bomb at most 800 pixels per second, is clamped
to the map, and is truncated to whole pixels. The camera code has a small source bug (it multiplies the horizontal and vertical
offsets where it should square one of them); on the iPad the horizontal offset is always zero, so the bug has no effect there, and
the port keeps it.

Artwork comes from four PVR atlases (RGBA8888, premultiplied alpha) and 83 PNG files, 19 of which are Apple's crushed CgBI
variant. The default blend is premultiplied (`ONE`, `ONE_MINUS_SRC_ALPHA`).

### Effects that needed their own treatment

- **Bomb track.** Each roll and each solid bounce starts a new `CCMotionStreak`: a ribbon 80 points wide whose texture repeats
  every 80 points and whose points fade over 13 seconds; a point is added after 3 points of movement. Old streaks stop growing and
  fade. The game links a cocos2d revision whose streak takes its own position rather than its world position, so the points live
  in map space and the track scrolls with the map. The vendored cocos2d 1.0.0 source does the opposite; a port that followed the
  source left the track fixed on screen while the map scrolled, which test-play and oracle frames both showed (**proven**).
- **Tesla coils.** The beam is a blue sprite (60, 100, 225) with additive blending that blinks 15 times a second while the coil
  fires; the tips spark while it charges. The lightning is drawn every frame by a recursive midpoint-displacement routine seeded
  with a fresh `rand()` value on each draw. Each final segment is two strokes: 5 pixels of translucent blue, then 2 pixels of white.
- **Level flash.** Every level load and retry fades the white layer in over 1/12 s, loads the level, and fades it out over 1/12 s.

## How the port draws it

The app (`Port/HouseOfMice/Source`) builds the same tree in Axmol. The **Presenter** (`Presenter.cpp`) reads the core's snapshot
once per tick (entities, running actions, events) and creates and moves the matching nodes. It never changes game state, so nothing
it does can affect the verified simulation (see [the simulation core](04-simulation-core.md)).

- **Same tree, same z.** The map, the frame map under it, objects at their class z, the trace and tracks at z 1, the burst on the
  game layer, the flash layer at z 100, the HUD and menus as in the original. An early version drew the frame map as a sibling on
  top; the scene-graph comparison found it and it now sits under the map's layers as in `buildMap:`.
- **Same animation semantics.** cocos2d 1.0 and Axmol differ in small ways that change pictures: cocos2d's `CCFadeIn`/`CCFadeOut`
  set absolute opacity, `CCMoveTo` and `CCMoveBy` are absolute and the game rounds them to whole points, `CCRepeatForever` drops the
  leftover time of each loop, and the action manager visits targets in the order they were added. The port uses small action
  classes with the 1.0 rules, disables Axmol's stackable actions, and installs an ordered action manager
  (`HomActionManager.h`). See the [compatibility register](../technical/compatibility-register.md), rows A1, P9 and P11.
- **Bomb track.** `Ribbon.cpp` is a native port of the game's `CCMotionStreak`, `CCRibbon` and `CCRibbonSegment` as the binary has
  them: 50 points per segment, alpha falling linearly with age, linear filtering with the texture repeated along the length, points
  in map space.
- **Lightning.** Drawn as lines with the original's recursion, the same constants, and the seed the core draws from its `rand()`
  stream at the original's call site, so the random sequence stays the original's.
- **Textures.** A build-time script (`Tools/prepare_assets.py`) converts the PVR atlases to PNG and decodes the CgBI files.
  Axmol premultiplies PNG files when it loads them, so the script stores the colour un-premultiplied; the round trip is exact for
  fully opaque and fully transparent pixels and rounded in between (visual only). The atlas data files are used as shipped.
- **Pixels.** The map is drawn on whole physical pixels to avoid tile seams. In play builds the scene is drawn between the last two
  ticks; see [time and frame pacing](11-time-and-frame-pacing.md).

## How the pictures were compared

Two methods, both against the original running in the oracle (see [the oracle](03-the-oracle.md)). The capture and comparison
scripts are development tools, kept outside this repository.

1. **Screen pairs.** The oracle dumps frames; the app captures the same level tick. A script pairs them (the oracle's dump lags one
   to two ticks, so the best of three neighbouring ticks is taken) and every pair was reviewed by eye. Eleven gameplay runs across
   all four stages reached a mean difference of at most 9 of 255; the rest is the emulator's texture filtering. This review found
   the missing level flash, the aim trace layout, the track's tiling and start, mirrored Tesla coils, the tip sparks, the beam's
   blink and colour, and the lightning recursion (**supported**: pictures judged by eye).
2. **Scene-graph trace.** Both sides write, each tick, every drawn node in visit order with its frame, transform, opacity and
   colour (the app's writer is a development aid, register O12, not included in this repository); `sg_diff.py` compares them with a 0.05-pixel tolerance. Sweeps over all 80 levels and three menu runs found
   faults screenshots had scored as noise: action start ticks, rounding, cheese timing, streak counts, wall squash, Tesla and
   cannon details. After the fixes, a full sweep had 990 level differences and 4,642 menu differences in 44 groups, and the
   next sweep found a subset of those groups and nothing new (**proven** per sampled tick; the oracle is sampled every third
   frame).

Residual differences:

| Residual | Cause |
|---|---|
| Debris fragments in some levels | the original's removal order follows heap addresses; see [divergences](../fidelity/divergences.md) (P6) |
| Level-start colour layers | the test harness opens levels directly and skips the loading fade |
| "Area Total" and "Grand Total" text a few pixels larger | TrueType font metrics; the emulator substitutes another face, so it is no reference for this font |
| Cannon fire frames, a warp overlay frame | single findings, open |
| One track tile behind the streak start; the last print where a bomb dies can differ by a point | track details |

## Screen shapes other than 4:3

The original only ever drew the iPad's 768 by 1024 canvas. No build has art for longer phones or for monitors: the frame maps
exist only for the iPad, and the only other layout is the iPhone's 2:3 one.

The port's policy (`ScreenFill.h`, register row P2):

- **Blurred fill (default).** The view covers the whole screen, with the canvas drawn unchanged and centred. Each frame the scene
  is drawn into a 768 by 1024 texture, halved four times to 48 by 64, blurred there (five taps across, then down), enlarged with
  linear filtering, darkened and shown only in the bars. The bars therefore show nothing the canvas does not. Layout, HUD and camera
  limits are unchanged. This is a port addition chosen by the owner, classed as a modern visual enhancement.
- **Letterbox.** The canvas with black bars. Selected on the PC with `--letterbox` or `HOM_SCREEN_FILL=letterbox`; a player cannot set
  either on Android, which always uses the blurred fill.
  Every scripted comparison run in the development build used letterbox, so oracle checks saw the original's screen.

The canvas offset is applied by moving the scene's camera, and gameplay touches are shifted by the same offset. One fault came
from this: Axmol's render-texture pass resets every scene camera to the window centre after the frame is drawn, so every menu tap
missed in blur mode until the camera was re-centred after drawing as well as before (B34). The view is refitted when the PC window
is resized and when an Android surface changes (split screen, foldables); the Android case has not been tried on a device.

Cost: one extra scene visit and six small render-texture passes per frame. It was not saved as a measurement; a hand measurement
on a 32-bit phone (Android 13, armeabi-v7a) showed no frame over 1.5 refresh periods in the menu and level 1-1. In blur mode the
scene-graph check finds one extra difference: full-window colour layers are 1,025 points tall instead of 1,024.

Rejected: extending the iPad frame maps to fill the screen (a prototype; not faithful outside the iPad) and a single-step blur
(blocky).

**Windows.** The PC window opens at 0.8 of the canvas (about 614 by 819, so it fits a 1080p screen), can be resized, and switches
to full screen with F11 or Alt+Enter. See [controls](../start/controls.md).

### The iPhone layout (deferred)

The HD 1.0.3 binary contains the iPhone layout too. Every layout decision goes through five helpers (size, height and width
factors, two point converters) and 32 explicit `isiPad()` branches in 17 functions: menu layers, the loading screens, the result
screen, the map build and the camera clamp (x 0 and a 480-point view on the iPhone, x 64 and 1024 on the iPad), and the level
reader. The iPad atlases match the iPhone Retina atlases frame for frame; only three iPhone backgrounds are missing from the HD
bundle and exist in Lite 1.0.4.

On a tall phone screen (9:20) the iPad layout fills 60% of the height; the iPhone layout would fill 67.5% with a playfield
20% wider. On a 1920 by 1080 monitor the iPad layout is wider (810 against 720 pixels). The iPhone layout is therefore
a phone option, not a full-screen fill. The estimate is about three rounds of work: a device profile in the core with an oracle
run in iPhone mode and an 80-level trace check, about 207 position lines in the app re-read from the binary, and a screenshot
comparison. Whole-point roundings at size factor 1 may differ, which the trace check would decide (**inferred**). It is deferred.

## Source-faithful or adapter

| Part | Status |
|---|---|
| Scene tree, z order, animation and action semantics, track, Tesla visuals, level flash, camera rules | source-faithful, compared with the oracle |
| Asset conversion (PVR to PNG, CgBI decoding, un-premultiplied colour) | build-time adapter; visual only |
| Drawing between ticks | platform adapter (P8) |
| Letterbox for non-4:3 screens | platform adapter (P2) |
| Blurred bars | port enhancement (P2), switchable |

## See also

- [Menus, UI and movies](08-menus-ui-and-movies.md)
- [Time and frame pacing](11-time-and-frame-pacing.md)
- [Platforms](12-platforms.md)
- [Testing and validation](../quality/testing-and-validation.md)
