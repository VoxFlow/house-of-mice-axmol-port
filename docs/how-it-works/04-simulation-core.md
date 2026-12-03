# 4. The simulation core

The core is the game itself without any engine: the rules of every object, the physics, the level timeline and the random numbers,
in plain C++ under `Port/HouseOfMice/core`. Because it has no window, sound or engine, it can run headless in a test harness and be
compared with the original bit for bit; the Axmol app then draws what it computes.

## What is in it

| Part | Contents |
|---|---|
| `hom_box2d` | Box2D 2.1.2, vendored with a hash manifest, plus the game's two constant changes |
| `hom_core` | The game rules (`game.h`, `game.cpp`), the timing model of cocos2d 1.0 actions (`actions.h`), the level-file reader, the entity type table and sprite sizes (both generated from the original's data), Apple's `rand()`, the float policy, the input adapter, the world image and restart point the aim-path hint uses |
| `hom_core_tests` | Unit tests, including the float-policy probes |

During development the core also built three headless tools: `hom_trace_cli` (loads a level, replays an oracle input script and
writes a trace in the oracle's format), `hom_input_stress` (stress replay of unusual touch streams) and `hom_rebase_check` (the
check for the aim-path hint's restart points). They, and the trace output in the core that served them, are not included in this
repository; see [verification tools](../technical/verification-tools.md).

Every rule in the core names its source contract in the analysis records (kept outside this repository). What is ported is
recorded in the method ledger, not in code comments: an early header comment that listed "not ported" methods went stale and was
proven wrong, which is why the ledger is the record.

## The tick contract

The original runs one cocos2d scheduler tick per display frame (the director's interval is 1/60 s). The core reproduces one tick
as the original orders it (**proven** by the traces):

1. Touches the run loop delivered since the last frame are handled first, before the tick.
2. The action pass: every running cocos2d action is stepped by the frame's `dt`, in the order cocos2d 1.0's action manager visits
   its targets. Actions added during the pass are stepped in the same pass.
3. `-[Layer_Game update:]`: while the game state is "playing" and the map exists, one `b2World::Step` with a **fixed** time step of
   0.03 s, 8 velocity iterations and 1 position iteration. The physics step never uses the frame `dt`. Then the bodies' positions
   are copied to the entities, the bomb's position and rolling state are updated, and the camera follows the bomb.
4. The other scheduled updates (bombs, cannons, active Tesla coils) in the order they were scheduled.
5. `callback_cleanupEntities:`: entities registered for removal in this tick are destroyed.
6. After the tick, the frame is drawn. Drawing is not free of side effects in the original: each visible Tesla lightning bolt draws
   one `rand()` per rendered frame, so the core models that draw too.

The frame `dt` comes from the device clock (`gettimeofday`) and drives actions, timers, the camera and the level clock. On the
oracle's virtual clock it is a fixed sequence, and the core is fed the same sequence. In the development build's scripted runs the app also
ran one tick per frame; in normal play it runs 60 ticks per second of real time and draws between ticks, without changing what a tick computes.
See [time and frame pacing](11-time-and-frame-pacing.md).

## Box2D and its deviations

The vendored Box2D is 2.1.2 exactly as cocos2d-iphone 1.0.0 bundled it (72 files, hashes in `BOX2D_FILES.sha256`), with only the
changes the game's own copy is **proven** to have, listed in `Port/HouseOfMice/third_party/Box2D_2_1_2/HOM_DEVIATIONS.md`:

- `b2_velocityThreshold` 0 instead of 1. Found when three levels gave different impulses on a new contact although every solver
  input matched; replaying the single step in isolation and reading the contact solver's constructor in full showed a compare with
  zero. The three levels were bit-identical after the change, and a mutant with the stock value is caught.
- `b2_maxPolygonVertices` 12 instead of 8, read from an assertion string, a structure size and a loop bound in the binary.

The aim-path hint needs to restart a shadow game at a level load. For that the core reads and writes some private members of
Box2D's world, broad-phase and tree through standard C++ member pointers, so the vendored files stay unchanged and a renamed
member breaks the build instead of the game. Axmol's own physics is not built.

## Float policy and why

The original's arithmetic is ARMv7 VFP single precision: one rounding per operation, multiply and add done separately. A port that
computes even one intermediate differently drifts, and in a physics puzzle a drift of one bit grows into a different outcome. The
policy:

- **No fused multiply-add.** Compilers on ARM64 and clang fuse `a*b+c` by default, which rounds once instead of twice. Every
  gameplay target is built with `/fp:precise` (MSVC) or `-ffp-contract=off -fno-fast-math` (clang). A probe compiled with the same
  flags in `hom_core_tests` fails if a toolchain fuses (an unfused result of 0 against a fused 2^-24).
- **The maths library.** The original called Apple's iOS 4 ARM `sinf`, `cosf`, `atan2f` and others. Those exact results are not
  available, and the host libraries differ between Windows and Android. Both the oracle and the port therefore compute these
  functions in double precision and round once to float (`hom_math.h`; Box2D's calls are routed through it by a forced include).
  This makes oracle and port agree on every platform, but it is **inferred**, not proven, to match the real device; the retirement
  test is a comparison with Apple's library. `sqrtf`, `floorf`, `ceilf` and `fabsf` are exact and need no policy. 118 golden values
  recorded on the verified Windows build are checked by `hom_core_tests` on each platform, so a library that rounds differently is
  caught before any gameplay drifts.
- **Windows x86 (not built here).** Microsoft's 32-bit compiler uses the x87 unit, whose intermediates have extended precision,
  and fails the contraction probe. A 32-bit Windows core would have to be built with clang-cl (SSE scalar maths, one rounding
  per operation); the development tree did so, and this repository builds Windows x64 only.
- **Constants.** Float constants are written as the bit patterns read from the instructions, never as decimals; every integer
  conversion is checked against the instruction's rounding mode.

Status: the core tests pass on Windows, on an armeabi-v7a Android phone, and for both armeabi-v7a and arm64-v8a on a 64-bit
Android tablet: no fused multiply-add and the same libm results on ARM64 as on the iPad's rules. Whether
iOS 4 ran with flush-to-zero set is unknown; it would only matter for denormal numbers, and no trace has diverged on one.

## Apple `rand()`

The game seeds `rand()` once at launch from the time and draws from it for fragments, the bomb's and the cat's idle behaviour,
cheese animation delays and sounds; cocos2d's particles use `random()`. The core implements both exactly as Apple's Libc does
(`apple_random.h`: Park-Miller with Schrage's method for `rand()`, the TYPE_3 table for `random()`), checked by a unit test and by
identical draw streams in every comparison. Each draw is made at its original call site, also where the result only affects the
picture, because skipping one would shift every later draw.

The menus draw 40 to 45 values before a level starts. The harness starts each run from the oracle's state at the level layer's
creation; the app keeps one stream for the whole process, as the original does, and carries it and two firework accumulators
(function-level statics in the original) from one level to the next.

## Entity model

Each object in a level becomes one `Entity` with a kind (boundary, cat, bomb, cheese item, obstacle, fragment, wall, brick, Tesla
coil, warp, cannon, spike, rail, fan, magnet), a reference to its type record, its level-file instance and its Box2D body, plus the
fields its class needs. The original's class hierarchy is flattened, but the order of everything that affects results is kept:

- **Creation order.** Map boundaries first, then the level file's objects in file order; bombs are spawned later by the timeline.
- **Type records.** The 33 records the original builds in code (sprite, shape, hit points, sensor flag, density, sounds) come
  from a dump of the running original, so no value was typed by hand.
- **Contacts.** Box2D's begin-contact events are dispatched to the two entities' handlers as the original's collision handler
  does; each handler returns the original's result record (remove the bomb, remove the other object, end of flight).
- **Touch receivers.** A list of targeted touch delegates in the original dispatcher's order, plus the level layer's own handler
  for camera drags; see [touch input](06-touch-input.md).
- **Actions.** Only what decides *when* things happen is modelled: interval stepping, sequences, callbacks and the action
  manager's pass. What an action does to a sprite is drawing, and is the app's job.
- **Removal order.** The original keeps entities to remove in a set ordered by memory address, so several removals in one tick
  run in allocation order. That order changes Box2D's proxy reuse and therefore later contact order: the port's first version gave
  different fragments on two identical runs. The harness sorts by the original's addresses taken from the oracle trace; the shipped
  game uses newest-created first, which matched the original in 71 of 80 level runs (the rest differ in debris). The choice was
  confirmed by the project owner.

The app reads a snapshot (sprites, map position, bombs left), a queue of one-shot visual events and the sound calls, all at the
original's call sites. It never changes the core's state except through touches and the pause, retry and next-level calls.

## Traces and state hashes (development build)

In the development tree the core writes the oracle's trace format after every tick: a `T` header with the tick, frame, virtual
time, game state, body count and an FNV-64 hash, one `B` line per body in Box2D's list order (newest first) with raw float bits,
and `C` lines for contacts. The `rand()` draws and sound calls go to their own lines. Manifold fields beyond a contact's point
count are masked in comparisons: they are uninitialised memory Box2D never reads. With `--events`, the runner also writes marks
(hit, sensor, destroyed, warp exit, cannon shot and others) that the mechanic matrix uses to tell which interactions a run
exercised; they do not affect the simulation.

This trace output is removed from the core in this repository; only the code that changes or reads game state for play is kept.
Before the export, a development-only tool replayed every oracle input against both cores (with and without the trace code) and
compared a per-tick state hash from the public interface; the release checklist requires all hashes to be equal.

## The invalid-number alarm (development build)

A NaN is silent in the original and in the port: a sprite at an invalid position is simply not drawn. That hid a real fault on
Android for a day (a rail thumb that vanished; see [touch input](06-touch-input.md)). The development build therefore scans every
live entity's fields, every body's transform and velocities, the camera, the bomb position and the level clock after each tick,
and names the first non-finite value. It is read-only. It found nothing in 440 oracle comparisons and 6,888 stress runs; on raw,
unadapted touch streams it reproduces the rail NaN, which is what it was built to catch. It is a development aid (register P15)
and is not included in this repository.

## See also

- [The oracle](03-the-oracle.md) and [oracle and traces](../technical/oracle-and-traces.md).
- [Code map](../technical/code-map.md).
- [Compatibility register](../technical/compatibility-register.md): P4, P5, P6, P7, P13 and E1 cover this chapter.
