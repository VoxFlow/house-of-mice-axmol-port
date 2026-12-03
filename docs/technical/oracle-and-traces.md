# Oracle and trace formats

The oracle is the unmodified original game, HD 1.0.3, running in a locally patched copy of the touchHLE iOS emulator. It replays
scripted touches on a virtual clock and writes what happened, tick by tick, to a text trace. The port writes the same format, so
the two can be compared line by line. This page documents the files involved. The idea behind it is in
[the oracle](../how-it-works/03-the-oracle.md) and [oracle A/B testing](../knowledge/oracle-ab-testing.md).

The oracle is a local development tool. It, its scripts, inputs and saves, and the reference traces are kept outside this
repository, and the emulator patch is never offered upstream. The file names below identify the pieces; they are not files in
this repository.

## Running it

A run script (`run_oracle.ps1`) runs one session. It copies the original app into the run folder, checks the executable's SHA-256
(`6119fa0b...fc5a3a7b4`) and refuses any other binary, deletes the emulator's guest data folder (named after the bundle id, not the
app folder), optionally installs a save, and starts the fork with the instrumentation on. Each run writes `trace.txt`,
`stderr.txt`, frame dumps when asked for, and `save_final.plist` (the guest's save after the run) to its own run folder. In record
mode the run is played by hand and the touches are written to `input_recorded.txt`.

A second script runs the same emulator with the instrumentation off, for playing the original by hand, with its own persistent
save.

### Configuration

A configuration file holds the addresses the instrumentation reads, each traced to the IDA database (image base 0x1000): the
`Layer_Game` class, the `world` and `gameState` instance-variable offsets, the Box2D body list offset, the address of the entity
type table, the virtual clock's epoch, one-time dumps, the selectors to log as events and the cocos2d node fields the scene-graph
walk reads.

### Switches of the fork

Environment variables of the fork turn the instrumentation on and name the output folder (without them it behaves as an emulator
only), and enable coverage lines, fast mode (register O10), frame dumps in a frame window, the scene-graph trace window and the
rail probe.

## Input scripts

One event per line; `#` starts a comment.

```
<frame> D|M|U|C <x> <y>        absolute frame since boot (menu navigation)
L+<n> D|M|U|C <x> <y>          n frames after Layer_Game appears (gameplay)
```

- `D` down, `M` move, `U` up, `C` cancel (the system ends the touch with `touchesCancelled:withEvent:`; needs the fork's cancel
  support, register O13).
- Coordinates are iPad points, 768 x 1024, origin top left.
- Gameplay lines are relative to the level's creation because the level's start frame moves between runs (asynchronous loading);
  absolute frames made otherwise identical runs differ.
- The emulator replays the file as a queue in file order. Events must be sorted by time, or later lines fire late; the generators
  sort, and the comparison driver refuses unsorted inputs.
- A move to the point the touch already has is not delivered, as on UIKit.

The generators share one menu path (PLAY at frame 320, a left swipe per door at frames 500, 600 and 700 as needed, the door at 860,
the level button at 1220) and one swipe shape (from the bomb's window point, 200 points in a given direction, down at `L+263`, a few
moves, up at `L+272`). Generators: `make_input.py` (any level), `make_level_batch.py` (one exercise run per level),
`make_rail_drag_batch.py`, `make_ui_batch.py`, `make_next_batch.py`, `make_shape_batch.py` (touch shapes from the stress tool),
`make_play_batch.py` (plays recorded with the aim assist), and the solvers.

## Saves

The oracle's guest saves are `PlayData.dat` files in the original's format (an XML property list, `Version` 901, registry
contract C036), installed as the guest's `Documents/PlayData.dat` before launch. `make_save.py` writes one that unlocks a given
level: every earlier stage complete, the target stage's earlier levels recorded (1 cheese, scores 3 x 1000, times 3 x 10.0).
After a run, the guest's save is copied out as `save_final.plist`, which the save check compares with the port's.

## Batch lists

Batch files (`batch_*.txt`), read by the recording script and by the comparison drivers (judging). One run per line:

```
<run name> <input file> <save file> <max frames>
```

`#` lines are comments. The main lists: `batch_all` (one exercise run per level, 80), `batch_cov` and `batch_sched` (coverage runs),
`batch_rail` (12 rail drags), `batch_ui`, `batch_next`, `batch_save`, `batch_cannon_cat`, `batch_hunt` (inputs found for surviving
mutants), `batch_win*` (solver wins), `batch_play` (recorded plays), `batch_shapes` (touch shapes), `batch_cell` (mechanic-matrix
cells).

## Run names

Run folders are `oracle_<run>`; port outputs of the same run sit under the comparison's output folder. Level names use a stage code
and a two-digit level: `lr` living room, `kc` kitchen, `sw` sewer, `ce` cellar (`all_kc07` is kitchen level 7). Prefixes follow the
batch: `all_`, `cov_`, `rail_`, `ui<k>_`, `nxr_` / `nxs_` (next level from the result screen or the pause menu), `win_`, `play_`,
`shp_`, `cc_` (cannon bomb at the cat), `hunt_`, `sv_` (saves), `scr_` (screen comparisons). Early single runs have short names
(`lr1m`, `ce17a`).

## Trace format

The trace is a text file, one record per line, written by the fork's trace module. The first line is a comment naming the
format version, the frame period (16,667 microseconds) and the field order. Floats are written as raw 32-bit IEEE bit patterns, so
comparisons are exact; `B` lines repeat them as decimals for reading.

| Line | Content | Compared |
|---|---|---|
| `LAYER_GAME <addr> frame <f>` | A `Layer_Game` was created: the anchor for `L+n` inputs and for tick numbers | Context |
| `T <tick> frame <f> t_us <time> game_state <n> bodies <count> hash <fnv64>` | One per scheduler tick while a level exists, taken before the tick (so the bodies below are the state after the previous step) | Tick, state, body count, hash, time step |
| `B <i> <class> <entity addr> <x> <y> <angle> <vx> <vy> <w> \| <decimals>` | Every Box2D body in list order; positions in metres (level pixels / 32) | Exactly |
| `BX <i> flags ... mass ... I ... lc ... \| F ...` | Per body: flags, mass, inertia, local centre, fixtures (shape, radius, vertices) | Exactly |
| `C <A> <B> flags <f> points <n> imp ... m ... p1 ...` | Every contact: the two body indices, touching and enabled flags, point count, accumulated solver impulses, manifold type, local normal and point, the first point's local point and feature id | Exactly, except manifold slots beyond the point count (memory Box2D never writes that frame) |
| `SRAND frame <f> lr <caller> seed <s>` | `srand()` call, with the caller's return address | Seed used to derive the level-start state |
| `RAND tick <t> frame <f> lr <caller> value <v>` | Every `rand()` draw, with its call site | Tick, call site, value |
| `SOUND tick <t> frame <f> <class> <selector> <args>` | Every sound call (effects, sources with loop and fade, stops, music), arguments as bits | Order within each tick |
| `EVENT tick <t> frame <f> <class> <selector>` | Sends of the configured timeline selectors | Context (the port writes none) |
| `INPUT frame <f> [L+n] <kind> <x> <y>` | Each touch event as delivered | Context |
| `WORDS`, `LAYER_IVAR` | One-time dumps (map boundary data, tile map size) | Context |
| `COV frame <f> <class> <selector>` | First send of each class and selector (coverage runs) | Census only |
| `SCHED ...` | A method fetched with `methodForSelector:` for direct calls (scheduler, call-func actions), which `COV` cannot see | Census only |
| `DBG ...` | Rail probe | Never |
| `END frame <f> ticks <n>` | Normal end of the run. A trace without it is incomplete and fails every judge | Required |

In the development build, the port's headless runner (`hom_trace_cli`, with the core's trace writer) writes `T`, `B`, `BX`, `C`,
`RAND`, `SOUND`, `INPUT` and `END` in the same format. Judges: `trace_diff`, `rand_diff`, `sound_diff`
([verification tools](verification-tools.md)). The runner and the trace writer are not included in this repository.

### Scene-graph trace

`sg.txt`, written by the fork's scene walk and by the development build of the app (register O12): one line per drawn element of
the running scene, in `-[CCNode visit]` order, from the node fields (transforms recomputed from them).

| Line | Content |
|---|---|
| `Q <frame> <tick> <order> <class> <texture> <rect x y w h> <rotated> <x0 y0 .. x3 y3> <r,g,b,a>` | A drawn quad: corners in window pixels, y up |
| `L ...` | A colour layer (corners, colour, opacity) |
| `M ...` | A tile layer (world origin) |
| `N ...` | Other drawing nodes (counted) |

Judged by `sg_diff`.

### Frame dumps

With frame dumps on, the fork saves presented frames as `frame_<frame>.ppm`, read back from the guest's renderbuffer before
presentation; `ppm_to_png.py` converts them. A dumped frame shows the game state one to two ticks before the tick its frame number
suggests, so screen comparisons pair each oracle frame with the best of three app ticks.

## Reference traces

The traces behind the comparison results are kept under version control in the development repository: one xz-compressed trace
per oracle run the judges use (208 traces), with a manifest (run, raw size, raw SHA-256) and a script that packs them and restores
one on request without overwriting a different file. They are not included in this repository.

## The fork patch

The whole fork is kept as one diff against touchHLE trunk at a recorded base commit (`ca1de89c...`). touchHLE is MPL-2.0. Its
contribution guidelines forbid AI-generated contributions, so the patch is kept local, never submitted upstream, and not included
in this repository. Rebuilding it means: clone touchHLE, check out the base, apply the patch, add the Boost headers, and build at a
short path outside the project (the nested CMake builds exceed the Windows 260-character path limit inside it).

What the patch adds, by group:

| Group | What it does | Register |
|---|---|---|
| Missing or wrong emulator APIs | `methodForSelector:` and related lookups; `.cxx_construct` / `.cxx_destruct` for Objective-C++ objects; `retainCount` during `dealloc`; `freopen` to `/dev/null` ignored; `glDiscardFramebufferEXT`; `CGRectIsEmpty`; `strnstr`; `__assert_rtn`; `-methodSignatureForSelector:`; `statusBarFrame` (hidden bar); a minimal `NSNumberFormatter`; file and string loaders that store an `NSError` (an offline device, -1009 for network); `CFURLCreateStringByAddingPercentEscapes`; `NSXMLParser parserError`; `scanf` end of file in format whitespace; set copying; XML property-list serialisation. Each is faithful to Apple behaviour or stops loudly where not modelled | O2 |
| Data parsing and ordering | `CGRect/Point/SizeFromString` without spaces (as the game's atlas files write them); directory listings in HFS+ order (case-insensitive sorted), which the level list relies on | O2 |
| Determinism | Virtual clock (`gettimeofday`, `time`, `CFAbsoluteTimeGetCurrent`, `mach_absolute_time`) at a constant 16,667 microseconds per frame; scripted touch replay and recording | O3 |
| Randomness and maths | Apple's `rand()` / `random()`; float library functions via double | O4, O5 |
| Graphics | `CGAffineTransformConcat` without the third-row check; frame dumps | O6 |
| Audio | AIFF decoding and the frame-count property, so the game's sound sources load | O8 |
| Instrumentation | The fork's trace module: body, contact, `rand()`, sound, event, coverage and rail lines; one-time dumps; the entity-table dump used to generate the port's type table | O7, O9, O11 |
| Scene graph | The fork's read-only scene walk | O12 |
| Speed | Fast mode on a virtual host clock | O10 |
| Input | Touch cancel (`C` lines) | O13 |
| Diagnosis | Guest registers and stack before a CPU-error panic | D2 |

Each change that could affect the reference was checked: two runs whose level started on different frames are bit-identical over
1,163 ticks; re-recordings after the graphics, sound and cancel changes match the earlier recordings on every common tick; fast mode
matches normal mode. Evidence strength: **proven** for the recorded runs.

## See also

- [The oracle](../how-it-works/03-the-oracle.md)
- [Verification tools](verification-tools.md)
- [Compatibility register](compatibility-register.md)
- [Oracle A/B testing](../knowledge/oracle-ab-testing.md)
