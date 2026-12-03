# Testing and validation

The port is checked against the original game itself, not against anyone's understanding of it. The original runs unmodified in
the oracle (a patched iOS emulator that records what the game does), the port runs the same inputs, and tools compare the two.
This page lists every check, what it proves, and what it cannot prove. The tools are described in
[verification tools](../technical/verification-tools.md); the oracle in [oracle and traces](../technical/oracle-and-traces.md).
The oracle, the comparison tools and their reports are kept outside this repository; of the checks below, only the core unit
tests (`hom_core_tests`, with `Tools/android_core_tests.ps1` for Android) are included.

## Current results

From the final run of the current build:

| Check | Result |
|---|---|
| Oracle comparisons of the gameplay core (`compare_all`) | 405 runs IDENTICAL across every batch list; the final build re-checked on the 80 all-level runs |
| Oracle comparison suite (`compare_lr1`) | 28 of 28 cases IDENTICAL |
| Input stress replay | 6,888 runs, 0 failures |
| Restart (rebase) check for the aim-path hint | 116 of 116 restarted games identical to the live game |
| Input coverage map | 75 of 126 receiver and input-shape cells not yet compared with the original |
| Core unit tests on a 32-bit phone (Android 13, armeabi-v7a) | PASSED |
| Core unit tests on a 64-bit tablet (Android 15, arm64-v8a), both ABIs | PASSED |

## 1. Oracle comparisons: is the gameplay the same?

Every comparison replays one recorded input in the port's headless runner and compares four streams with the oracle's recording:

| Stream | What is compared |
|---|---|
| Trace | Every physics body's position, angle and velocity as raw float bits, every tick; the contact solver's state; a hash per tick; a completeness marker at the end |
| Random numbers | Every `rand()` draw: tick, call site and value |
| Sound | Every sound call in order: effects, looping sources with fades, stops, music |
| Events | Optional marks of which mechanic a run reached, used by the mechanics matrix |

`compare_all` runs batches of oracle recordings: one exercise input per level for all 80 levels, rail drags, UI touch paths,
next level in place, a cannon bomb hitting the cat, winning inputs from the solvers, 17 recorded user plays, touch cancels and
input shapes. `compare_lr1` is a fixed suite of 28 cases, including three real-input edge cases (a tap down and up in one tick, two
moves in one tick, a camera pan down and move in one tick). The project's rule is to run regressions twice, because a port that
depends on memory addresses can match once and fail the next time (B13).

**Proven:** for each recorded input, the port's gameplay core produces the original's physics, random draws and sound calls bit
for bit. **Limit:** only the recorded inputs. The comparison runs in the harness removal order (the oracle's own object addresses).
With the port's shipped order, 71 of 80 exercise runs are identical and 9 differ in debris; see
[divergences](../fidelity/divergences.md), P6.

## 2. Testing the judges: mutants and planted faults

A check that has never failed proves nothing. Every judge keeps a planted fault for every field it claims to compare.

- **Mutants.** Deliberately broken builds (a constant's sign flipped, a call dropped, a comparison changed) must be caught. At one
  count 65 mutants had been run and 54 killed; five survivors were later killed by inputs found with a differential search and
  recorded on the oracle. One remains blind (M62: the camera position is not in the trace) and one is nearly equivalent (M64).
- **Planted faults.** Each judge was run on copies of real traces with a missing body, a reordered sound call, an empty input or a
  shortened run. This found judges that passed real differences (B19); after the fix, two real port faults surfaced.
- **Negative controls.** The save check fails on a build from before its fix; the method ledger refuses a planted deletion of
  ported code; the mechanics matrix refuses a stale events file; the crash collector reads back a planted crash.

## 3. Coverage: what has been exercised?

| Check | Result | What it proves |
|---|---|---|
| Method ledger | All 626 game methods of HD 1.0.3 classified: 219 cited, 155 implemented, 160 trivial, 49 engine, 29 unreachable, 14 out of scope, 0 gaps, 0 unclassified. Implemented claims are re-checked against the code on every run | Nothing in the original's game code is silently unported. 15 cited methods, mostly menus, are not exercised by any oracle run |
| Coverage census | The oracle logs the first call of each method and each method address fetched by the scheduler | A method was reached or bound, not that every branch ran |
| Mechanics matrix | 54 of 54 interaction cells (hits, sensors, destruction, warps, cannon shots, forces, rail drags, Tesla shocks, rolling timeout, bomb deaths per object type) each have an identical oracle run | Proven in the harness removal order |
| Winning inputs | 67 of 80 levels have a winning input compared identical | The user finished all 80 levels on Android, but those plays were not recorded on the oracle; 13 levels have no compared win |

## 4. Input: is the port's touch stream the iPad's?

This family was added after a defect hid behind passing checks (B36, B37; see [failure ledger](failure-ledger.md)).

- **Input coverage map.** For 440 identical oracle runs (a count that also includes the targeted suite and the
  touch-shape recordings), it counts touches by receiver (bomb, rail, cannon, camera pan, HUD, pause
  menu, result menu) and by stream property (tap, several moves in one tick, zero-length move, jump, reverse, off screen, hold,
  cancel, pause and others). 75 of 126 cells have never been compared with the original; most are menu receivers and rare states.
- **Input stress replay.** Every oracle input is run through the shipping input adapter with nine variants; repeated points, a
  second finger and sub-point jitter must leave the game state the same every tick, and all do. Driver gestures (tap, drag, hold,
  cancel, jumps, off-screen) are run on every bomb, rail thumb, cannon and empty spot of all 80 levels, each also without the
  adapter. 6,888 runs, 0 failures. Without the adapter, the rail defect reproduces on 11 of the 12 bounce-rail levels (on sewer 14 the bomb covers the rail thumb at the drivers' point, so it was not driven).
- **Touch cancels in the oracle.** The emulator can now send the iPad's touch cancel. Cancels on the bomb, a rail thumb, a cannon
  and the camera pan, and six recordings made from driver gestures, are identical with the port.

**Limit:** the stress replay proves the adapter makes odd streams harmless; it does not compare them with the original. Only the
cells marked in the coverage map were compared.

## 5. Silent faults

- **Invalid-number alarm** (development build; not included in this repository). After every tick, a read-only scan looks for
  NaN or infinity in entity fields, bodies, the camera and the clock. It fails the headless runner and the stress replay, and logs
  in the app. No alarm in 440 oracle runs or 6,888 stress runs; a raw zero-length rail move trips it at once, so it is shown to
  fire.
- **Float tripwires** (included: `hom_core_tests`). The core tests contain a probe that fails if the compiler fuses multiply and
  add, and 118 golden values of the maths functions recorded on the verified Windows build. They passed on the 32-bit phone
  (armeabi-v7a) and, for both ABIs, on the 64-bit tablet (arm64-v8a).
- **Stale-binary guard** (development tool; not included). `binstamp` checks that each binary is newer than its sources before
  any check runs, refuses stale ones, and names the binary in each report.

## 6. The app layer: screens, saves and play

| Check | Result | Limit |
|---|---|---|
| Screen pairs | Oracle frame dumps and app captures of the same tick for 11 levels and the menus, every pair reviewed by eye; mean difference at most 9 of 255 | Screenshots hide small differences |
| Scene-graph sweep | The original's drawn scene, read from its node tree, compared with the port's for all 80 levels and three menu runs. Differences fell from 532,606 to 5,632; what remains is cannon fire frames, a warp overlay frame, debris order (P6) and font metrics | Sampled every third frame; the emulator draws text with a substitute font |
| Save check | The port writes a save value-identical to the original's (floats compared as bits) and reads the original's save exactly, for two plays | Unlocks across stages, other stages' records, the option flags and a save from a real device are not covered |
| Play sweep | All 80 batch runs in play mode at 75, 144 and 500 frames per second against scripted mode: 240 of 240 identical tick for tick | Uses a software frame limiter, not real vsync |
| Frame pacing | 60.0 ticks per second; with smoothing, 1 to 11% of frames show the moving bomb where it was (21 to 88% without); a camera drag covers its full distance | Measured with vsync off; a 75 Hz display by eye is pending |
| Smoother restore check | 0 errors over 7,172,626 node checks | Only that drawing never leaks into the tick values |
| Aim-path hint | Drawn prediction against the actual path: 0.00 pt on the recorded checks; 116 of 116 restarted games identical | The hint never ran in scripted runs, so the oracle checks show only that it stays out of them |

## 7. Device play

The Android build was installed on a 32-bit phone (Android 13, armeabi-v7a) and the user played the whole game to the end on it
with no visible defect. Hand measurements of frame pacing there were not saved and count as
supported, not proven. On a 64-bit tablet (Android 15, arm64-v8a) the game installs as arm64-v8a, starts and loads a save
with every level cleared; it was not played through. Play-testing by the user found several faults that no check had seen: the aim trace's start point, a faded
older preview, the vanishing rail thumb, and taps on Android grids.

## What is not verified

- The 13 levels without a compared winning input, and the 75 uncompared input cells.
- A full play of the arm64-v8a Android build (its core tests pass on a 64-bit tablet), and multi-touch on Android hardware.
- Whether the iPad's own maths library returns the values the port uses (both sides compute them the same way; E1).
- Audio as heard, video content and the Credits video's sync over its full length (the emulator plays no video).
- Behaviour with the original's online services reachable (the oracle runs offline too).
- Real vsync and variable-refresh displays.

See [open questions](../technical/open-questions.md) and [build validation](../release/build-validation.md).
