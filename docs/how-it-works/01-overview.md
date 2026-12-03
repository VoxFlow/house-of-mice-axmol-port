# 1. Overview: the porting pipeline

The port is a hand-written C++ reimplementation of the iPad game House of Mice HD 1.0.3 on the Axmol engine. Every gameplay
rule is taken from the original's machine code, and the result is checked against the original itself, running in an emulator,
until the two produce the same physics bit for bit.

## Inputs

| Input | Contents |
|---|---|
| The original (HD 1.0.3) | The iPad build: one thin ARMv7 executable (not encrypted, Objective-C method names intact, about 70 game classes), 80 levels, the high-resolution atlases, sounds and videos. This is the baseline; see [the original game](02-the-original-game.md) for why |
| Sibling builds | iPhone 1.0.2 (phone layout, same 80 level files) and Lite 1.0.4 (18 levels, newest code). Used for comparison only |
| The engine sources | cocos2d-iphone 1.0.0 and the Box2D 2.1.2 it bundled, read alongside the binary. The game's own copies differ from these in places, so the binary always decides |

## Stages

1. **Static analysis.** The ARMv7 executable is loaded into IDA databases (auto-analysis only; the databases are never edited).
   Each class the game uses is read method by method and written down as a source contract or a per-subsystem specification
   (the analysis records, kept outside this repository): numbered contracts (physics step, level format, bomb launch, removal
   order and so on) and longer specifications for the cannon, warps, rotating spikes, visuals, sounds, menus, the in-game interface and the
   tutorial guides. Constants are read from the instruction bits, never from decompiler text. A **method ledger** lists all 626
   game methods of HD 1.0.3 and classifies each one (cited by the port, implemented, trivial, engine code, unreachable, out of
   scope); no method is unclassified, and the ledger re-checks that every "implemented" claim still points at port code.
2. **The oracle.** The unmodified original runs in a patched copy of the touchHLE iOS emulator with a virtual clock and scripted
   touches, and writes a trace of every physics body at every tick, plus its random-number draws, sound calls, method coverage
   and frame dumps. It is the reference for everything that follows. See [the oracle](03-the-oracle.md).
3. **The core.** `Port/HouseOfMice/core` is platform-free C++: the game rules, a vendored copy of Box2D 2.1.2 with the game's two
   changes, Apple's `rand()`, and a fixed float policy. It has no engine, window or audio. During development a headless runner
   (`hom_trace_cli`, not included in this repository) replayed an oracle input script and wrote the oracle's trace format, so the
   core could be judged without drawing anything.
   See [the simulation core](04-simulation-core.md).
4. **The app.** `Port/HouseOfMice/Source` is the Axmol front end: menus, the HUD, drawing, sound, saves and the platform adapters
   (input, screen shape, frame pacing). It reads the core's state each frame and turns platform input into the core's touch
   events. It adds no game rules.
5. **The verification loop.** Every change to the core is judged by replaying recorded inputs on both sides and comparing the
   traces. The judges are themselves tested: each compared field has a planted fault that must make the comparison fail, and
   mutated builds of the port must be caught. See [testing and validation](../quality/testing-and-validation.md).

## The verification loop in practice

The oracle, the headless runner and the judges below are development tools; they are kept outside this repository (see
[verification tools](../technical/verification-tools.md)).

1. An input script (touches timed in frames after the level layer appears) is replayed on the original in the oracle, which
   writes the reference trace.
2. The same script is replayed on the core by `hom_trace_cli`, starting from the oracle's `rand()` state, which writes the port
   trace in the same format.
3. `trace_diff.py`, `rand_diff.py` and `sound_diff.py` compare the two and report IDENTICAL or the first tick, body and field
   that differ. The current state, from the project's records:

- **Proven.** The core runs all 80 levels and every object class the level files use. The latest full check made 405 oracle
  comparisons plus the 28 cases of the targeted suite, all IDENTICAL: body positions, angles and velocities as raw float bits, contact
  solver values, the `rand()` stream and the sound calls in order.
- **Proven.** 54 of 54 object interaction cells (hit, destroyed, warp travel, cannon shot, rail drag and so on) have at least
  one identical run, and 67 of the 80 levels have a winning run recorded on the original and matched by the port. See
  [levels and objects](05-levels-and-objects.md).
- **Supported.** Screens and menus were compared with the oracle's frame dumps and with a scene-graph trace that walks the
  original's drawn nodes tick by tick. The original's video playback cannot be observed in the emulator.

What the oracle cannot see is listed honestly as well: the original's video, sound as heard, and anything that depends on the
real device's maths library (see [open questions](../technical/open-questions.md)).

## Repository layout

| Folder | Contents |
|---|---|
| `Port/HouseOfMice/core` | The platform-free gameplay core: `include/hom` (game, actions, level file, type table, Apple random, float policy, input adapter), `src`, `generated` (type table and sprite sizes produced from the original's data), `tests` (`hom_core_tests`) |
| `Port/HouseOfMice/third_party/Box2D_2_1_2` | Box2D 2.1.2 as cocos2d-iphone 1.0.0 bundled it, with a hash manifest and `HOM_DEVIATIONS.md` |
| `Port/HouseOfMice/Source` | The Axmol app: `PlayScene`, `Presenter`, `GameUI`, `Menus`, `Document` (saves), `Audio`, the aim-path hint, frame pacing |
| `Port/HouseOfMice/proj.win32`, `proj.android`, `cmake` | Platform projects (Windows x64, Android) and the CMake modules |
| `Tools` | Asset and icon preparation, the Windows and Android packaging scripts, the Android core-test runner |
| `Signing` | The port's public Android signing key and its README |
| `Original/HD_1.0.3` | The original HD 1.0.3 assets the build converts (not the executable) |
| `ORIGINAL_MANIFEST.sha256` | Hashes of the original package, to check those files |

Kept outside this repository: the original executable and the sibling builds, the IDA databases, the analysis records (source contracts, subsystem
specifications, the method ledger), the oracle and its patch, the comparison drivers and judges, the run outputs and reference
traces, and the development records (the full compatibility register, blocker ledger and branch table, which these pages carry
in reader form). See [code map](../technical/code-map.md).

## Why Axmol

Axmol is a maintained C++ descendant of cocos2d-x, which itself grew out of cocos2d-iphone. It keeps the same model of nodes,
actions, scheduler, tile maps and bitmap fonts, so the game's classes map onto it closely. C++ also allows the original's
Box2D 2.1.2 to be compiled unchanged; Axmol's own physics (a newer Box2D and Chipmunk) is switched off because its symbols clash.
Unity 6 was considered and rejected (the actions, scheduler, maps and fonts would all need re-implementing, and Box2D 2.1 a C#
port). Running the original binary in a compatibility layer was also considered: it is not a port, but it became the oracle.

Where Axmol's behaviour differs from cocos2d-iphone 1.0 in a way the game depends on (fades, repeated actions, the order in
which actions are stepped, move actions), the port reproduces the 1.0 behaviour and records it; see [rendering and screen
shapes](07-rendering-and-screen-shapes.md) and the [compatibility register](../technical/compatibility-register.md).

## Guiding rule

Fidelity first. Every behaviour comes from the original's code, data or engine semantics, and a behaviour counts as faithful only
when an oracle run or frame shows it, not because the code was read a certain way. When the port differs from the original, the
difference is entered in the [compatibility register](../technical/compatibility-register.md) with the evidence for the original
behaviour, the reason data alone cannot reproduce it, how it was verified and how to reverse it. Additions the original does not
have (the blurred screen fill, the aim-path hint) are registered the same way and can be switched off. Paths the core has not
ported stop the level with an error instead of being approximated.

## Where to go next

- [The original game](02-the-original-game.md): builds, engine, assets, dead services.
- [The oracle](03-the-oracle.md) and [the simulation core](04-simulation-core.md): the two halves of every comparison.
- [Code map](../technical/code-map.md) and [verification tools](../technical/verification-tools.md).
- [Failure ledger](../quality/failure-ledger.md): what went wrong on the way, and how it was found.
