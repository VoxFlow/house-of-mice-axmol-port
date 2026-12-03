# Where the port differs

The port differs from the shipped game in four ways, listed below from "invisible by design" to "chosen by the player". Each item
names its entry in the [compatibility register](../technical/compatibility-register.md), which holds the evidence, the measured
cost and the retirement condition for every entry. Original behaviours that look like defects but were kept are in
[shipped behaviour kept](shipped-behaviour-kept.md). A fifth group, the development aids, existed only in the development build
and is not included in this repository (section 5).

The register's own classes are used here: source-faithful bridge, platform adapter, enhancement or option (the user chose it),
and dev aid. The register has no entry of the class "intentional shipped-bug correction": no gameplay defect of the original was
corrected.

## 1. Source-faithful bridges

These change the mechanism, not the result. They exist because Axmol, a modern compiler or a modern CPU would otherwise behave
differently from cocos2d-iphone 1.0 on an iPad. A player should not be able to notice them; if one could, it would be a defect.

| Register | What the port does | Why | How to reverse |
|---|---|---|---|
| P4, O5, E1 | Float sine, cosine, arctangent and the other transcendental functions are computed in double precision and rounded to float, in the port and in the oracle alike | Apple's iOS 4 maths library results are not available, and each platform's float library differs. This makes the port and the oracle agree bit for bit on every platform. Not proven to equal the iPad's own results | Remove the forced include (P4) and the oracle hunk (O5) together |
| P5 | No fused multiply-add: MSVC `/fp:precise`, clang `-ffp-contract=off` | The iPad's ARMv7 code multiplies and adds separately; modern compilers fuse by default. A probe in the core tests fails if fusion comes back | Change the compiler flags |
| P13 | (Development only, not in this repository.) A Windows x86 build linked a gameplay core built with clang-cl | MSVC x86 code uses extended-precision x87 intermediates | - |
| P9 | An ordered action manager replaces Axmol's | cocos2d 1.0 visits animated nodes in the order they were added; Axmol uses a hash map, which put the cat's and the cheese's animation frames out of step | Install Axmol's own manager in `AppDelegate` |
| P11 | A zero-time animation step after the core's events | In cocos2d 1.0 an animation started during the action pass takes its first step in the same pass | Remove the `update(0)` call in the Presenter |
| P7 | The random-number state and two timers are carried from one level to the next | In the original they are process-wide, so a level depends on what was played before it | Per-level values only |
| A1, A2 | Axmol's action semantics set to cocos2d 1.0: absolute move actions, endless loops that drop the leftover time, absolute fades, every sound preloaded | Axmol's defaults differ (relative moves, fades from the current opacity, sounds loaded on first use) | Per item, in `Source/UiUtil.h` and the build options |

## 2. Platform adapters

These replace what a Windows PC or an Android phone does not have, or does differently.

| Register | What a player notices | Why | How to reverse |
|---|---|---|---|
| P1 | Mouse on PC, touch on Android, both delivered through the original's touch path. Touches arrive in whole points, one finger at a time; losing window focus cancels a touch in progress; a move to the point already delivered is dropped | The iPad sent whole points, one finger, a cancel on interruption, and moves only when the finger moved. Without the last rule the rail thumbs vanished on Android (B36) | The adapter is one class, `hom::TouchAdapter` in `core/include/hom/touch_adapter.h` |
| P1 | On Android, the door and level grids accept a press that drifts by less than 8 dp as a tap | Android reports a resting finger's drift as movement; the original grid turns any movement into a drag, so real taps did nothing | Remove the slop in `Menus.cpp`; the PC build never uses it |
| P2 | On a screen that is not 3:4, the 768x1024 canvas is drawn unchanged and centred. Layout, HUD and camera limits are the iPad's | The original drew only the iPad canvas and has no art outside it | Letterbox is the bridge; the blurred bars are an option, see section 4 |
| P3 | Progress is saved in `PlayData.dat` in the platform's writable folder, with the original's file name, keys and layout | Platform storage path. A save from the original loads in the port, and the port's save matches the original's value for value | None needed |
| P6 | When several objects are removed in one tick, the port removes the newest first | The original's order follows memory addresses and is not repeatable even between its own runs. With the port's order, 71 of 80 exercise runs match the oracle exactly; in 9, debris (and in 3 of them an obstacle the debris hits) moves differently. The user chose to keep this order | No toggle. The comparison harness uses the oracle's addresses instead (H4); reproducing the original would need a model of its memory allocator |
| P8 | The game still steps 60 times per second, and on faster displays the picture is drawn between the last two steps. Except on 60 Hz displays, drawing runs one step (about 17 ms) behind | The display's refresh rate is not the iPad's. Stepping faster would change the physics | Remove `DrawSmoother` (`Source/DrawSmoother.h`) and its calls in `PlayScene.cpp` |
| S1-S4 | No Game Center ranks or submissions, no analytics, no cross-promotion button or news. The result screen's Facebook button opens the game's Facebook page in a browser | Those services and their servers no longer exist. The port takes the original's own offline paths | Add a service if one is wanted |
| A2 | Score totals use HelveticaNeue-Bold from a Mac font file if present, otherwise Arial Bold. Esc on PC and Back on Android open level select (the original has no back key). Movies are played by the app; Credits plays a copy of the video cut at 18 seconds | Fonts and services differ by platform; the emulator plays no video, so movies have no oracle reference | Per item, in `Menus.cpp`, `GameUI.cpp` and `PlayScene.cpp` |
| P12 | No console window opens with the game | The Axmol template opened one on every launch, and console writes caused two start-up hangs | Restore the template's console code in `proj.win32/main.cpp` |
| P14 | Packaging: native libraries stored uncompressed on Android, unused engine modules left out, the game's icon when generated from the original's files | Build settings | The settings themselves |

## 3. Quality fixes

None of the original's gameplay behaviour was corrected. The fixes a player could notice are all on the port's side of the
boundary and are registered as adapters: the Android grid slop and the dropped zero-length moves (P1), the pre-cut Credits video
instead of a seek that first showed a still frame (A2), and no console window (P12). The PC window can be resized
and switched to full screen with F11 or Alt+Enter.

## 4. Enhancements and options

These were requested or chosen by the user. Neither is needed to run the original. The aim-path hint can be turned off in the game; the blurred fill can be replaced by
letterbox on the PC only (Android always uses it). The draw
smoother (P8, section 2) is the third enhancement kept in this repository; it changes only how a tick is drawn, never what a tick
computes.

| Register | What it does | Default | How to reverse |
|---|---|---|---|
| P2 (enhancement part) | The bars beside the canvas show a blurred, darkened copy of the canvas instead of black. They show nothing the canvas does not | On | `--letterbox` or `HOM_SCREEN_FILL=letterbox` on PC (Android always uses the blurred fill). The development build's comparison runs always used letterbox |
| A5 | Aim-path hint, a player aid: while aiming, a line shows where the bomb would go if released now (red, green when it reaches the cat). A second copy of the gameplay core replays the level on a worker thread to predict it | Off. Toggle: tap the Options logo five times, H on PC, three presses with three fingers on Android | Toggle in game; delete `AimHint.*` and its hooks to remove it. Known: the first finger of the three-finger press reaches the game as a touch |

The aim-path hint makes the game easier. It never ran in the scripted comparison runs, so the oracle checks do not cover it; its
predictions were checked separately (0.00 pt between the drawn prediction and the actual path in the recorded checks, and 116 of
116 restarted games identical to the live game). See [testing and validation](../quality/testing-and-validation.md).

## 5. Development aids (removed from this repository)

The development build carried aids for testing and recording, each inert unless a test switch turned it on: the aim assist
used to record winning plays (A3), the scripted-run mode and its animation timing (P10, A4), the developer console (P12's
switch), diagnostic logs and the invalid-number alarm (P15), and the app's scene-graph trace (O12). None of them was part of
normal play, and none is included in this repository: the code and its switches are stripped from the source, and the only
switch left is the letterbox option above. The register keeps their rows so that the evidence that depended on them stays
traceable.

The oracle-side changes to the emulator (O1 to O13) change the reference, not the game, and are described in
[the oracle and its traces](../technical/oracle-and-traces.md).

## Not yet verified

- Multi-touch behaviour on Android hardware (single touch is set but was not tested on a device).
- The arm64-v8a Android build has not been played through: its core tests (the float tripwires included) pass on a 64-bit tablet
  (Android 15, arm64-v8a), where the game installs as arm64-v8a, starts and loads a save with every level cleared.
- Real vsync and variable-refresh displays (P8 was measured with a software frame limiter).

See [open questions](../technical/open-questions.md).
