# Project phases

The project ran roughly in the order below; some phases overlapped. Each phase ended with its findings written into the project's
records (the compatibility register, the branch table, the list of disproved hypotheses and the blocker ledger) before the next
phase built on them. Those records are kept outside this repository; these pages carry their content in reader form.

## 1. Identification and baseline choice

Three builds of the game were available: iPhone 1.0.2, HD (iPad) 1.0.3 and Lite 1.0.4. The newest version number turned out not
to be the most complete build: Lite 1.0.4 has 18 levels in two stages, the other two have all 80 in four stages. Two files with
different names were the same build (identical hashes). HD 1.0.3 became the baseline: all 80 levels, the highest-resolution art,
and a newer engine revision than 1.0.2. The 80 level files are byte-identical between 1.0.2 and 1.0.3.

The engine was identified from embedded source paths and class names: cocos2d-iphone, Box2D and CocosDenshion. No version string
survives in the release binaries, so the cocos2d revision was fingerprinted by which classes and fields exist (1.0.0 for HD 1.0.3).
Smaller surprises were recorded on the way: the `.caf` sound files are really AIFF, and the HD executable is a thin ARMv7 binary,
unlike the iPhone builds.

The user chose Axmol (C++) as the target engine. Its node, action and scheduler model is close to cocos2d-iphone's, and C++ lets
the original Box2D 2.1.2 source be used unchanged. See [the original game](../how-it-works/02-the-original-game.md).

## 2. Building the oracle

The port was to be judged against the original itself, so the first engineering phase made the original run reproducibly on a PC.
The touchHLE iOS emulator, unmodified, stopped at the first missing system function. After the third such gap the approach
changed from fixing one gap per run to listing every import and selector the game uses, and a local fork of the emulator was
built. About twenty gaps were filled, each faithful to Apple's behaviour or stopping loudly where not modelled.

Some gaps were hard to see. Every sprite from a texture atlas was invisible, and the cause was a text parser that required spaces
in rectangle strings, not the textures. The first level button opened a different level in each run, because the emulator listed
directories in hash order while the game relied on the iPad's sorted order. Objective-C++ objects crashed two ticks into a level,
because the emulator never ran their C++ constructors.

The fork then gained what an oracle needs: a virtual clock with a constant frame time, scripted touches timed from the start of
gameplay, Apple's own `rand()` algorithm, and a per-tick trace of every physics body as raw float bits. Two runs that started
gameplay on different frames gave bit-identical traces, and a planted one-bit fault was located exactly. See
[the oracle](../how-it-works/03-the-oracle.md).

## 3. Level 1, bit for bit

The gameplay core (`Port/HouseOfMice/core`) was written as platform-free C++ that writes the oracle's trace format. The first run
of living room level 1 diverged at tick 104: the bomb's angle was +0 in the port and -0 in the original. The -0 never changed for
170 ticks, which meant the original never integrated the bomb; its initialiser makes the body static. With that call ported, the
first level matched over its whole run, then its timeline, its bomb hit test and its random-number draws. Mutants (deliberately
broken builds) showed which faults the comparison could catch, and a crashed mutant that had been reported as identical led to a
rule that every comparison must prove the run finished.

## 4. All 80 levels

Each object class was ported from the original's code and compared: walls, bricks and debris, Tesla coils, warps, cannons, spikes,
rails, fans and magnets. Two findings changed the physics. Destroying objects in pointer order made the port disagree with itself
between runs, which led to a deterministic removal order. Levels 4, 5 and 15 diverged on a single new contact although every input
to the solver matched; a one-step replay showed the game's own Box2D copy compares the bounce threshold with 0 instead of 1.0.
After an emulator fix for a matrix check that the real iOS never makes, all 80 levels ran bit-identical, followed by sound calls,
rail drags, the UI touch paths, next-level-in-place and save files value for value.

## 5. Mechanics matrix and method ledger

A question from the user exposed a gap: "80 of 80 levels identical" had been read as "every mechanic verified". Each level had one
exercise input, and only 21 of the 80 inputs won. Two verification layers planned at the start had never been built. They were
built now: a method ledger classifying all 626 game methods of HD 1.0.3, and a mechanics matrix listing every interaction (hits,
sensors, warps, cannon shots, rail drags, Tesla shocks, deaths per object type) with an identical oracle run for each. The ledger
found three real unported paths, which were ported. Solvers and recorded plays then produced identical wins for 67 of 80 levels.

## 6. UI and menus

The HUD, pause menu, result screen, saves, logo, main menu, options, stage and level select, extras and movies were built from
specifications written from the original's code. They were compared with the oracle's frame dumps. The comparisons found misread
specifications (the marching shadows alternate between the mice and the cat; the stage-title fade had its sign reversed) and
showed that the bomb's paw-print track lives in map space, unlike in the published cocos2d sources.

## 7. Screens: the scene-graph trace

Screenshots had scored small differences as noise. A trace of the original's drawn scene, read from the running cocos2d node tree
in the emulator, was compared with the port's tick by tick over all 80 levels and three menu runs. The findings were grouped into
clusters (when an animation takes its first step, the cheese bob, streak counts, camera rounding, walls, the result screen, Tesla,
cannon, magnet) and each cluster was traced to a cause in the original's code before it was fixed. Differences fell from 532,606
to 5,632; most of what remains is debris order and font metrics.

## 8. Audits

Independent reviews with a fresh context, run on the user's request, checked claims against evidence, the verification tools
against planted faults, and the app's engine usage against the original's implementation. They found judges that passed real
differences, Axmol semantics that differed from cocos2d 1.0 (relative moves, loop timing, saves, video over the fade), and
overstated claims in the records, which were corrected. A blind-spot round then asked, for every way the game runs, which check
runs it: play mode against scripted mode, real input, object lifetimes, window and OS events, platform float maths, and stale
binaries. Frame pacing was designed and measured in this phase.

## 9. Android

The Android build was packaged for armeabi-v7a and arm64-v8a and installed on a 32-bit phone. The user played the whole game to
the end on it. The core's tests, including the float tripwires, passed on the device. The phone exposed two input problems no PC
run had shown: taps on door and level buttons did nothing, because a resting finger reports small movements, and the rail thumbs
in sewer 9 and 10 vanished when slid. The blurred screen fill and the optional aim-path hint were added in the same phase.

## 10. The input blind spot and its checks

The vanishing rail thumb had hidden behind passing checks: the rail handler had been compared bit-exact in 12 oracle runs. All
recorded inputs came from one platform's event stream, so its guarantees (moves only when the finger moves, one finger, whole
points, no cancels) were constants that no run varied, and the resulting invalid number produced no error. The checks built in
answer were a map of which input shapes have been compared on which receiver, a stress replay of every recorded input and of
driver gestures through the shipping input adapter, touch cancels in the oracle, and an alarm that looks for invalid numbers
after every tick. See [testing and validation](../quality/testing-and-validation.md).

## See also

- [Corrected claims](corrected-claims.md)
- [Failure ledger](../quality/failure-ledger.md)
- [Working with AI agents](../quality/working-with-ai-agents.md)
