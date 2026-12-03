# Compatibility register

Every place where the port's code differs from what the original did, or adds something the original did not have, with its
class and status. The identifiers are those of the development register (a record kept outside this repository; this page is
its reader form) and are cited in code comments and throughout this documentation.

A player-facing summary of the deliberate differences is in [where the port differs](../fidelity/divergences.md). This page is the
full list.

## Classes

| Class | Meaning |
|---|---|
| Source-faithful | Reproduces the original's behaviour where the target engine, compiler or platform would otherwise change it |
| Platform adapter | Replaces something that cannot exist on Windows or Android (touch screen, iOS services, the iPad's display) with the closest equivalent, at the boundary where the original met it |
| Modern visual enhancement | A visual addition the original did not have; reversible, never used in comparison runs |
| Gameplay assist | An opt-in player aid that shows information the original does not; off by default, never in comparison runs |
| Debug only | Development and test code: inert in normal play, or not part of the release at all |
| Oracle adapter | A change to the reference emulator rather than to the port. Registered like port code because it changes the reference |

No entry is an intentional correction of a shipped bug. Original defects are kept (see [shipped behaviour kept](../fidelity/shipped-behaviour-kept.md)).

## Status values

| Status | Meaning |
|---|---|
| Required production bridge | Needed by the release; kept until the platform or service gap it bridges goes away |
| Required production bridge (oracle) | Needed by the comparison setup, not by the release |
| Protected validated exception | A working route without a full source derivation, kept because every comparison agrees with it, never generalised beyond its scope |
| Accepted enhancement | A port addition the owner chose; reversible |
| Temporary bridge | To be removed when the missing piece is ported |
| Diagnostic only | Development aid |
| Retired | No longer in the code, or the gap it covered is closed |

## Entries: the release

These differences are in the game as players run it.

| ID | Difference | Class | Status |
|---|---|---|---|
| S1 | Score service (cocoslive): not ported. HD 1.0.3 never uses it at run time: no score-server class received a message in any of 98 coverage runs | Platform adapter | Retired |
| S2 | Game Center: the port takes the original's own "Game Center not available" path: no rank label, no score submission | Platform adapter | Required production bridge |
| S3 | Facebook: the result screen's Facebook button (shown after a new best score) opens the game's Facebook page instead of posting through Facebook's 2011 interface, which is shut down. Twitter and "buy the full version" have no button in HD 1.0.3, as in the original | Platform adapter | Required production bridge |
| S4 | Flurry analytics and the publisher's news and cross-promotion button: omitted | Platform adapter | Required production bridge |
| P1 | Pointer input: mouse (PC) and touch (Android) feed the original touch path through one input adapter (`hom::TouchAdapter`): one finger, positions in whole points, no move to the point already delivered, a cancel when the window loses focus. On Android the door and level grids take moves only after an 8 dp touch slop. Touches are ignored by the game while the pause menu or result screen is open | Platform adapter | Required production bridge |
| P2 | Screen shapes: the original's 768 x 1024 canvas is drawn unchanged and centred. Letterbox is the bridge; the default fill shows a blurred, darkened copy of the canvas in the bars. On the PC the player chooses letterbox with `--letterbox` or `HOM_SCREEN_FILL=letterbox` (Android always uses the blurred fill); the development build's comparison runs used letterbox | Platform adapter (policy); modern visual enhancement (blurred bars) | Required production bridge (letterbox); accepted enhancement (blur) |
| P3 | Save storage: `PlayData.dat` at the platform's writable location, same name, keys and layout as the original, written atomically, saved on level clear, on background and on quit | Platform adapter | Required production bridge |
| P4 | Float library functions (`sinf`, `cosf`, `atan2f` and others) computed in double and rounded once to float, in the core and in vendored Box2D (through a forced include, the Box2D files unchanged) | Platform adapter | Protected validated exception (E1) |
| P5 | Float compile policy: no fused multiply-add, no fast math (`/fp:precise`; clang `-ffp-contract=off -fno-fast-math`), as the original's ARMv7 code multiplies and adds separately | Source-faithful | Required production bridge |
| P6 | Order in which entities destroyed in the same tick are removed: newest created first. The original's order is its heap-address order, which depends on its memory allocator. Measured against the oracle: 71 of 80 level runs identical; in 9 the debris (and in 3 of those an obstacle it hits) differs | Platform adapter | Protected validated exception (owner's decision: keep newest first) |
| P7 | State that outlives a level in the original's process (the `rand()` state, the bomb-tail and cannon-ignition accumulators) is handed from each level to the next; `rand()` is seeded once at launch from the clock | Platform adapter | Protected validated exception |
| P8 | Frame pacing: the game steps 60 ticks per second of real time and draws between the last two ticks at the display's rate (DrawSmoother); a 60 Hz display draws the newest tick | Platform adapter | Required production bridge (real-time ticks); accepted enhancement (drawing between ticks) |
| P9 | Action manager: actions are stepped in cocos2d 1.0's order (targets in first-added order, a target added during the pass stepped in it); Axmol's manager uses hash order | Platform adapter | Required production bridge |
| P11 | Actions the presenter or HUD start from events of the action pass get a shared zero-time step, as cocos2d 1.0 steps an action started inside the pass | Platform adapter | Required production bridge |
| P13 | Windows x86 (development only; this repository builds Windows x64 only): the gameplay core was built with clang-cl (SSE, one rounding per operation) and linked into the MSVC app, because MSVC's x86 code keeps extended-precision intermediates | Source-faithful | Development only |
| P14 | Packaging: Android native libraries stored uncompressed, engine modules the game does not use left out (networking included), the game's icon when generated from the original's files, the public signing key, a Windows build with a private debug-symbol file | Platform adapter | Required production bridge |
| A1 | The app layer: the Axmol scene graph presents the core's snapshot. Includes native ports of the game's own engine classes where Axmol differs (the paw track's `CCMotionStreak` and `CCRibbon`, cocos2d 1.0 fade semantics, the cannon-hit ripple), atlases and Xcode-crushed PNGs converted to standard PNG, and a level that reaches an unported path stops with the core's reason instead of guessing | Platform adapter | Required production bridge |
| A2 | Menus and UI: loading screens show only while a texture is still loading, as in the original; the "Grand Total" and "Area Total" labels use Helvetica Neue Bold from a Mac font file when present (Arial Bold otherwise); no Game Center rank label; Esc or Android Back opens level select (the original has no back key); the menus draw from their own random generator; the intro, ending and credits movies play (the Credits copy is cut at 18.0 s, where the original starts it); Axmol's engine semantics set to cocos2d 1.0 where they differ (absolute move actions, loops that drop the leftover time, every sound preloaded so it starts on time) | Platform adapter | Required production bridge |
| A5 | Aim-path hint: while aiming (or with a loaded cannon) a line shows where the bomb would go, computed by a second copy of the core replaying the session. Off by default; toggled in Options (five taps on the logo), with H on PC, or with three three-finger presses on Android; stored outside the game's save | Gameplay assist | Accepted enhancement |
| N1 | `rand()` call sites: every draw of the original is made at its original call site, including draws whose result is only visual, so the stream stays aligned | Source-faithful | Retired (closed: draw streams identical) |

### Protected validated exception E1

| Field | Value |
|---|---|
| Route | Float library results computed as `(float)f((double)x)`, the same in the oracle (O5) and the port (P4) |
| Scope | Transcendental float functions only; `sqrtf`, `floorf`, `ceilf` and `fabsf` stay exact IEEE |
| Why kept | It makes oracle and port agree bit for bit on every platform; the level-1 trace was identical before and after |
| Not to be generalised to | "The iPad returned these exact values". Evidence class: corroborated only |
| Missing derivation | Apple's iOS 4 ARM libm results for these functions |
| Retirement test | Compare with values computed by Apple's libm on a device or from its binary; replace both sides if they differ |

### Enhancements kept in this repository

The release repository strips everything that is not the game, except three enhancements the owner chose to keep: the aim-path
hint (A5), the blurred screen fill with its letterbox option (P2), and the draw smoother (P8). The letterbox option is the only
switch left in the code.

## Development and oracle entries (not included in this repository)

> These entries change the reference emulator, serve the comparison harness, or are development aids. None of them affects normal
> play, and none is included in this repository: the oracle and the harness are kept outside it, and the development aids are
> stripped from the source.

### Comparison harness

| ID | Difference | Class | Status |
|---|---|---|---|
| H1 | Level timeline given to the harness as input (build and spawn ticks, map size); replaced by the ported timeline and the map file | Debug only | Retired |
| H2 | Bomb hit test that accepted every touch; replaced by the original's hit test and generated sprite sizes | Debug only | Retired |
| H3 | `rand()` state at level start taken from the oracle trace (the menus draw 40 to 45 values before a level, and the harness has no menus) | Debug only | Temporary bridge |
| H4 | Removal order taken from the oracle's own object addresses, so the harness can match the original's heap order exactly | Debug only | Protected validated exception (harness only) |

### Development aids in the app (removed from this repository)

The development build carried these aids, each inert unless a test switch turned it on. They are stripped from this repository,
together with their switches; behaviour without a switch is what the release does.

| ID | Difference | Class | Status |
|---|---|---|---|
| P10 | Scripted runs: one tick per frame at 60 frames per second, the oracle's time step, no pause in the background, no smoother | Debug only | Required production bridge (oracle); removed from the release |
| A4 | Scripted action clock: in scripted runs Axmol's actions advance by exactly the oracle's frame time, so app animation is comparable tick for tick | Debug only | Required production bridge (oracle); removed from the release |
| P12 | Windows console window: off. Console writes caused two start-up hangs in 480 harness runs, none in 351 after the change. The release opens no console; the development build's opt-in switch is removed | Debug only | Diagnostic only; switch removed from the release |
| P15 | Diagnostic logs (the hint's replay cost), window size and zoom for screen-shape tests, a forced hint switch, and the invalid-number alarm with its report | Debug only | Diagnostic only; removed from the release |
| A3 | Aim assist: a shot preview for recording winning plays of the levels the solver did not win; recordings are replayed on the oracle and count only when identical | Debug only | Diagnostic only; removed from the release |
| O12 (port half) | Scene-graph trace writer, read-only | Debug only | Diagnostic only; removed from the release |

### Oracle (touchHLE fork) and its bring-up

| ID | Difference | Class | Status |
|---|---|---|---|
| O1 | A binary patch that removed two `freopen` calls from a copy of the original, so the stock emulator could boot it. Every run since uses the unmodified binary | Debug only | Retired |
| O2 | The touchHLE fork as a whole: emulator fixes, each faithful to Apple behaviour or stopping loudly where not modelled, and the instrumentation (inactive unless enabled) | Debug only | Required production bridge (oracle) |
| O3 | Virtual clock (constant 16,667 microseconds per frame from a fixed epoch) and scripted touch replay relative to the level's creation | Debug only | Required production bridge (oracle) |
| O4 | Apple's `rand()` and `random()` algorithms replace the emulator's generator | Source-faithful | Required production bridge (oracle) |
| O5 | Float library functions computed in double and rounded once, as in the port | Platform adapter | Protected validated exception (E1) |
| O6 | `CGAffineTransformConcat` without the emulator's check that panicked on a NaN or infinity in the unused third row (iOS never fails there) | Oracle adapter | Protected validated exception |
| O7 | Sound-call log: every sound call the game makes, read at the message send | Oracle adapter | Protected validated exception |
| O8 | AIFF decoding and the frame-count property for the game's `.caf` files, so sound sources load and are held as on iOS | Oracle adapter | Protected validated exception |
| O9 | Method-coverage log: the first send of each class and selector, and every method fetched for direct calls | Oracle adapter | Protected validated exception |
| O10 | Fast mode: the emulator's own waits run on a virtual host clock (about 3.5 times faster; traces identical) | Oracle adapter | Protected validated exception |
| O11 | Rail debug probe | Debug only | Diagnostic only |
| O12 (oracle half) | Scene-graph trace: a read-only walk of the running cocos2d scene from its node fields | Debug only | Diagnostic only |
| O13 | Touch cancel: a `C` line in an input script ends the touch with the cancel phase and `touchesCancelled:withEvent:` (stock touchHLE never cancels a touch) | Oracle adapter | Required production bridge (oracle) |
| D1 | Texture-upload log; it consumed GL errors and could change guest behaviour while on | Debug only | Retired |
| D2 | CPU-error dump: guest registers and stack before the emulator's existing panic | Debug only | Diagnostic only |

The fork's file formats and patch groups: [oracle and traces](oracle-and-traces.md).

## What each entry also records

Each entry in the development register also records the source file and call sites, the scope (build time, start-up, per scene, per frame),
the evidence for the original behaviour, why data alone cannot fix it, the measured cost (or that it is unmeasured), the
alternatives tested, the acceptance tests, how to reverse it, and what remains to do. Those details are summarised in the
[How it works](../how-it-works/01-overview.md) chapters.

## See also

- [Where the port differs](../fidelity/divergences.md)
- [Open questions](open-questions.md)
- [Fidelity rules](../knowledge/fidelity-rules.md)
