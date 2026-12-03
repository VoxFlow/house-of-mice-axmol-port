# Verification tools

How the port was checked against the original during development, and which of those checks a builder can run from this
repository. The comparison harness (the oracle, the headless runner, the judges, the coverage maps and the drivers) was the
project's main instrument; it is kept outside this repository, because it depends on the oracle, the original game files and
several gigabytes of reference traces. This page describes it so that the results quoted elsewhere can be read, and so that the
method can be repeated in another port. What is included is the core's unit tests.

The method behind the tools is in [oracle A/B testing](../knowledge/oracle-ab-testing.md); what they found is in
[testing and validation](../quality/testing-and-validation.md).

## Included in this repository

### `hom_core_tests`

`Port/HouseOfMice/core/tests/hom_core_tests.cpp`, built with the core's own float flags. Every expected value comes from an
independent source, not from the port's own output:

| Test | Expected value from |
|---|---|
| Apple random | Park-Miller with seed 1 gives 1043618065 after 10,000 steps (the published reference value) |
| Contraction probe | `float_probe.cpp`, compiled with the core's flags: the unfused result is 0, a fused multiply-add gives 2^-24 |
| Maths library | 118 golden values of `sinf`, `cosf`, `atan2f` and the others, recorded on the verified Windows build |
| Type table | The generated entity type table (from the oracle dump): 33 records, field bits |

The exit code is the number of failures. The test is built by the normal Windows configure (the core is a subdirectory of the
app's CMake project):

```
cmake --build Port/build/win64 --config Release --target hom_core_tests
Port/build/win64/core/Release/hom_core_tests.exe
```

Run it first on any new compiler, platform or device. A toolchain that fuses multiply and add, or a C library that rounds a maths
function differently, fails here before any gameplay could drift (registers P4, P5, E1).

### `Tools/android_core_tests.ps1`

Builds `hom_core_tests` for each Android ABI with the app's NDK (r27d) and flags, through `Tools/core_only_cmake/`, pushes it to
the device connected over `adb` and runs it there:

```
powershell -File Tools/android_core_tests.ps1 [-Abis armeabi-v7a,arm64-v8a] [-Serial <adb serial>]
    [-Sdk <Android SDK folder>] [-NdkVersion 27.3.13750724] [-CmakeVersion 4.1.2]
```

The SDK folder defaults to `ANDROID_SDK_ROOT`, then `ANDROID_HOME`, then Android Studio's default location; the NDK and the
SDK's CMake must be installed in it.

An ABI the device cannot run is built and reported as such. Results so far: PASSED for armeabi-v7a on a 32-bit phone (Android 13,
armeabi-v7a), and for both ABIs on a 64-bit tablet (Android 15, arm64-v8a).

## Used during development (not included)

The tools below were used to build and verify the port. Their names are given so that the results elsewhere in this
documentation can be traced to the tool that produced them.

### The headless core tools

| Program | Purpose |
|---|---|
| `hom_trace_cli` | Headless runner: loads a level, replays an oracle input file and writes a trace in the oracle's format. Options gave it the level-start `rand()` state, the harness removal order from the oracle's addresses (register H4), a save, the input adapter, interaction marks and input shapes. Exit codes separated a load error or unported path (the trace then has no `END` line, so the judges report it incomplete), bad arguments, and a NaN or infinity in the game state |
| `hom_input_stress` | Fed touch streams through the shipping input adapter and checked invariants after every tick (no NaN or infinity, no unported path, touch released after every up or cancel, no bomb left held, no rail left dragging, camera inside the map). Modes: an oracle input and 9 variants, three of which must give the same state tick for tick; synthetic gestures on every touch receiver of a level; gestures exported as oracle input lines |
| `hom_rebase_check` | Proved the aim-path hint's rebase: a live game plays a whole stage in place with retries and next levels; a fresh game given each load's rebase record must match it byte for byte up to the next boundary |

These tools needed the trace output in the core, which is stripped from this repository. Before the export, a development-only
tool built against both the development core and the stripped core replays every oracle input and compares a per-tick state hash
from the public interface; the release checklist requires all hashes to be equal.

### Comparison drivers

| Tool | Purpose |
|---|---|
| `compare_lr1` | A fixed suite of 28 single cases (the first living room levels, the hit-test edge, tap-and-hold, Tesla coils, warps and cannons, cannon taps, several moves or a down and up in one tick) with known oracle references. `XFAIL` cases passed only while they diverged exactly where recorded |
| `compare_all` | Every run of a batch list compared bit-exact: bodies and solver lines, the `rand()` stream, sound calls; frame base and length read from the oracle trace. A product mode used the shipped removal order instead of the oracle's addresses |
| `sg_sweep` | Scene-graph sweep: oracle and app traced over the same runs (levels by tick, menus by frame), findings grouped across runs |
| `play_sweep` | Does play mode draw what scripted mode draws? Each input replayed twice with the same build, scripted and in the play loop at a forced frame rate. No oracle involved |
| `save_check` | Save compatibility: the app replays an oracle input and its `PlayData.dat` is compared with the original's, value by value (integers equal, reals as float32 bits) |
| `screen_pairs`, `menu_pairs`, `scenario_shots` | Oracle frame dumps paired with app captures of the same tick or frame, side-by-side sheets and scores. Scores rank pairs for review by eye; they do not decide |
| `pace_check` | Frame pacing of the play loop at forced frame rates: ticks per second, stalls of the moving bomb, step regularity, largest smoothed step |
| `hint_check` | The aim-path hint against the shot that followed: distances both ways between the last prediction drawn before release and the actual path |
| `fb_check` | The Facebook button: shown after a new best, hidden after an equal score |

The app-side drivers ran the app in scripted mode through test switches (one tick per frame, no smoothing, letterbox). The
switches and the scripted-run driver are development aids and are not in this repository.

### Judges

| Judge | Compares |
|---|---|
| `trace_diff` | Body and contact lines tick by tick, as raw bits: tick number, state, body count and hash, time step, every body field, contacts (manifold slots beyond the point count masked). Reports the first diverging tick, body and field; a trace without `END` is incomplete |
| `rand_diff` | `rand()` draws after the level's creation: tick, call site, value |
| `sound_diff` | Sound calls per tick in order (effects, sources with loop and fade, stops, music); every effect checked for default pitch, pan and gain; an unknown selector is an input problem |
| `sg_diff` | Drawn quads matched by texture and rectangle, then nearest centre (tolerance 0.05 px), colour layers, tile layers, draw order; findings grouped |
| `plant_fault` | Not a judge: flips one bit of one body field in a copy of a trace, to show a judge fails |

Every judge was shown to fail on planted faults before its passes were counted, and each distinguished "identical", "diverged"
and "input problem or incomplete" by its exit code; see [testing and validation](../quality/testing-and-validation.md).

### Coverage maps

| Tool | Question it answers |
|---|---|
| Method ledger | One row per game method of the original (626): the port code that cites it, the oracle runs that reached it, and its classification. Re-checks each "implemented" claim against the code on every run |
| Mechanics matrix | Which gameplay interactions (hit, sensor, destroyed, warp travel, cannon shot, rail drag, Tesla shock, rolling timeout, win and others, per object type) have at least one identical oracle run whose port marks contain the cell |
| Input coverage map | Which touch shapes (tap, same-tick end, several moves per frame, zero-length move, jump, reverse, off screen, hold, cancel and others) each touch receiver has been compared with |
| Coverage census | Which game methods the oracle runs sent at least once, plus the methods the scheduler fetched for direct calls |
| Level sweep | Port only: every level with a fan of swipes, reporting unported paths and crashes. Proves nothing about fidelity |

### Mutation testing and input search

- **Mutation runner.** Applied each listed mutant (one exact text change) to the core, rebuilt, ran the suite (or every batch),
  and restored the source. A surviving mutant was either proven equivalent or marked a blind spot.
- **Mutant hunt and discriminating search.** Found inputs that kill a surviving mutant by replaying generated inputs through the
  mutant and the real port under the oracle run's conditions; candidates were then recorded on the oracle.
- **Solvers.** Searched winning inputs with the port as the simulator (straight swipes, a beam search over bombs, cannon taps,
  rail drags, swipe delays). Candidates only: each had to be recorded on the oracle and compared identical.
- **Input stress driver.** Ran `hom_input_stress` over every recorded oracle input and every shipped level, grouped by failure.

### Generators

The committed files in `Port/HouseOfMice/core/generated/` were produced by two development scripts: the entity type table from a
dump of the running original, and the sprite sizes from the shipped atlases, with floats written as exact bits. They are never
edited by hand.

### Stale-binary guard

Two checks once passed on binaries built before the change they were meant to test: the harnesses ran the RelWithDebInfo build
while only Release had been rebuilt. A guard (`binstamp`) then ran first in every check: it printed the binary it would use and
the newest source file, and refused a binary older than its sources. Each binary counted the core's sources, plus the app's
sources for the app, plus its own tool source.

## Build and packaging scripts

The build and packaging scripts in `Tools/` are described in [building from source](../release/building-from-source.md) and the
[code map](code-map.md).

## See also

- [Oracle and traces](oracle-and-traces.md)
- [Testing and validation](../quality/testing-and-validation.md)
- [Build validation](../release/build-validation.md)
