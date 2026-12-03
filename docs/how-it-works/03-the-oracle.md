# 3. The oracle

The oracle is the original game, unmodified, running in an iOS emulator on a PC, and set up so that the same input always gives
the same result. It answers the question every change to the port raises: what would the original have done here? The port is
judged by comparing its output with the oracle's, tick by tick.

The oracle was the project's development instrument. It, its patch, its input scripts and its reference traces are kept outside
this repository; this chapter describes how it was built and what it records.

## Why an emulator

A hand-written port can be wrong in ways a reader of the code does not notice: an operand order, a truncation instead of a
rounding, a callback that runs one tick later, an engine detail the game relies on without saying so. Checking the port against
the translator's own reading would repeat those mistakes. Checking it against the original running is independent of them.

A real device would not do: it gives neither a virtual clock nor scripted touches nor a per-tick dump of its physics. touchHLE
runs the game's ARM code with its own implementations of the iOS frameworks, and because those implementations are source code,
all three could be added.

The released touchHLE could not run this game (it stopped at a missing C library function and then at a missing Objective-C
method that cocos2d 1.0 calls on every scheduled object). After the second gap of the same kind the project stopped patching the
game binary and forked the emulator instead. The game binary is never modified: the runner copies the app for each run, refuses
any executable whose hash is not the original's, and resets the emulator's saved data between runs.

## What the fork adds

The fork is kept as one patch against a pinned touchHLE commit (about 30 files; not included in this repository). Its changes
fall into three groups.

**Emulator fixes**, each faithful to Apple's behaviour or stopping loudly where something is not modelled. About twenty were
needed: `methodForSelector:` and related calls; running the C++ constructors and destructors of Objective-C++ objects (the game's
level layer holds a C++ set that was left zeroed); case-insensitive sorted directory listings as on HFS+ (the game takes its level
order from the listing, and the emulator's hash-ordered listing loaded a different level per run); rectangle strings without
spaces (every atlas sprite was invisible until this was fixed); AIFF audio decoding (the game's `.caf` files are AIFF, and without
them the game re-requested sound sources it would have held on iOS, which changed its sound calls); an affine transform product
that no longer aborts on a NaN operand; XML property-list writing for the save file; and smaller APIs.

**Determinism.**

| Addition | What it does |
|---|---|
| Virtual clock | Every time source the game can read advances by a constant 16,667 microseconds per frame. A 1/60 s clock in whole microseconds alternates 16,666 and 16,667, so two runs whose level started a frame apart diverged at tick 2; the constant step removed that |
| Apple `rand()` and `random()` | touchHLE used a different generator. The fork implements Apple Libc's algorithms (Park-Miller for `rand()`, the TYPE_3 generator for `random()`), the same algorithms the port uses |
| Float library | The single-precision maths functions (`sinf`, `cosf`, `atan2f` and others) are computed in double precision and rounded once, as in the port. Apple's own results are not available; see [the simulation core](04-simulation-core.md) |
| Fast mode | The emulator's own waits run on a virtual host clock, so a run completes about 3.5 times faster (measured: 45 s to 13 s, traces identical) |

**Input and output.**

| Output or input | Contents |
|---|---|
| Input replay | Touch scripts with one event per line: `L+n D\|M\|U\|C x y`, where `n` counts frames after the level layer appears, `D`, `M`, `U` are down, move and up, `C` is a system cancel, and `x y` are iPad points (768x1024, top-left origin). Anchoring to the level layer, not to absolute frames, keeps scripts valid however long the menus and loading take. A record mode writes a played session in the same format |
| Body trace | One `T` line per scheduler tick (tick, frame, virtual time, game state, body count, a hash of the state) and one `B` line per Box2D body in the world's list order: class, position, angle and velocities as raw float bits |
| Contact lines | Per tick, every Box2D contact: bodies, flags, point count, accumulated impulses and manifold |
| `rand()` log | Every draw with the caller's return address, so a draw at the wrong call site is caught, not only a wrong value |
| Sound log | Every sound call (effects, looped sources with their fade, stops, music) with its tick, read from the ARM registers at the call |
| Coverage log | The first message sent to each class and method, plus every method fetched for direct calls by the scheduler and callbacks (which bypass normal message sends) |
| Event log | Selected method calls by tick, for reading timelines; context only |
| Frame dumps and scene trace | Rendered frames, and a walk of the drawn cocos2d node tree per frame (positions, frames, opacity), compared with the port's own walk |
| Touch cancel | The `C` line ends a touch with UIKit's cancelled phase and `touchesCancelled:withEvent:`, which upstream touchHLE never sends. Without it no cancel on any touch receiver could be compared |
| Save file | The original's `PlayData.dat` after the run, and a save can be installed before launch |

The trace format is described in [oracle and traces](../technical/oracle-and-traces.md). Every change to the reference emulator
is registered in the [compatibility register](../technical/compatibility-register.md) like a port adapter (the O rows), because a
change there changes what "the original" means.

## Determinism proof

- **Proven.** Two runs of living room level 1 whose level started on different frames are bit-identical over 1,163 ticks.
- Every oracle comparison is a replay of a stored recording; recordings of the same input made with a rebuilt fork were checked
  against the older ones (for example after the cancel support: identical on all 1,362 shared ticks).
- One known source of run-to-run variation remains in the original itself: when several objects are removed in one tick, the
  original destroys them in the order of their heap addresses, which depends on its memory allocator. The harness hands the port
  the original's addresses so that comparisons are exact; the product uses a fixed order (see
  [the simulation core](04-simulation-core.md)).

## Planted-fault checks

A comparison that cannot fail proves nothing. Each judge was shown to fail before its passes were counted:

- **Proven.** A single bit flipped in a copy of a trace is reported at the exact tick, body and field (tick 600, body 0, y).
- Moving only the end point of a swipe by one pixel diverges at the launch; moving the whole swipe by one pixel correctly does
  not, because the game uses only the swipe's direction.
- A crashed run must not pass as a shorter identical one: traces need an `END` line, and the runner's exit code is checked.
- An independent review with planted faults found judges that passed real differences (a missing body, sound order, an empty
  `rand()` stream, the shipped removal order never judged). All were fixed; re-running them then exposed two real port faults.
- Mutation runs change the port on purpose (a sign, an operand, a comparison, a dropped call) and require the comparisons to catch
  each mutant. A mutant that survives is either proven equivalent or gets a new oracle input chosen to tell it apart.

See [oracle A/B testing](../knowledge/oracle-ab-testing.md) for the method in general terms.

## Batches

Inputs are grouped in batch files that the comparison driver (`compare_all.py`) replays on both sides:

| Batch | Purpose |
|---|---|
| All levels | One exercise input per level (one to three swipes), 80 runs |
| Wins | Winning inputs found by the port's solvers and recorded on the original; 67 of 80 levels |
| Plays | Sessions played by hand with the development aim assist and recorded |
| Rails, cannon at cat, next level, UI | Targeted paths: rail-thumb drags, a cannon bomb against the cat, next level from the result screen and the pause menu, pause and result touches |
| Mutant hunts | Inputs chosen to kill surviving mutants |
| Shapes | Unusual touch streams (cancels, holds, jumps, off-screen points) on each receiver; see [touch input](06-touch-input.md) |
| Saves | Runs that compare the saved file value by value |

The input coverage report reads 440 identical runs across these batches. Before an input file is used, its events must be in time
order: the oracle replays a file as a queue, and an unsorted rail-drag file once made the original receive a whole drag in one
burst.

## Status of the fork

The fork is local tooling. It is not shipped with the port, not included in this repository, and never submitted upstream: touchHLE's contribution rules do
not accept AI-generated code. Some of its fixes are general emulator gaps; they stay in this patch. The fork does not play video
(touchHLE stubs the movie player), so the original's movies have no oracle reference, and its frame dumps lag the trace by one to
two ticks.

## Where to go next

- [Oracle and traces](../technical/oracle-and-traces.md): the trace format line by line.
- [Verification tools](../technical/verification-tools.md): the judges and drivers.
- [Testing and validation](../quality/testing-and-validation.md): what has been compared, with numbers.
