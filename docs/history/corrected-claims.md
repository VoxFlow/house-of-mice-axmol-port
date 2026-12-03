# Corrected claims

Claims that were believed during the project and later disproved by evidence. They are recorded so that the same wrong turns are
not taken again, and because the corrections often say more about the original than the claims did. The project keeps them in
its list of disproved hypotheses (rows are never deleted, only superseded) and in the corrections column of the blocker ledger;
both records are kept outside this repository, and this page is their reader form.

## Claims about what was verified

These are the most important corrections: each was a statement that something had been checked, when it had not been checked in
the way the statement implied.

| Claim | What disproved it |
|---|---|
| "80 of 80 levels IDENTICAL" means the levels' mechanics are verified | Each level had one exercise input, and 21 of the 80 inputs won. Coverage logs showed warp travel reached in 10 of 39 warp levels and cannon fire in 7 of 11. A method ledger and a mechanics matrix were then built; they found three unported paths (a warp pair reset when a warp is destroyed, its closing fade, and the boundary ripple of a cannon shot) |
| No oracle run drags a rail | Twelve oracle runs drag rail thumbs, all identical. The search had covered one folder of input files and not the batch lists. Claims of "no coverage" now come from the coverage map, not a folder search |
| A handler that every check has run is covered | The rail handler was compared bit-exact in those 12 runs and still failed on Android. The recorded inputs never sent a zero-length move, so that stream property was never compared. 98 of 126 receiver and stream-property cells had never been compared when this was found |
| The vendored Box2D is byte-identical to upstream | The game's own copy changes two constants: the velocity threshold is 0 (stock 1.0) and polygons may have 12 vertices (stock 8). The branch table and the core's record were corrected; the vendored copy carries both changes in `HOM_DEVIATIONS.md` |
| The game links stock Box2D 2.1.2, because its constants were checked against the binary's literal pools | The changed threshold is an immediate operand in a compare instruction, not a pool constant. A one-step replay reproduced the original only with the threshold at 0 |
| A comparison that reports IDENTICAL means the candidate ran to the end | A deliberately broken build that aborted at tick 286 was reported identical over 286 ticks. The trace format now ends with a completeness marker, and the runner's exit code is checked |
| The comparison suite reported ALL IDENTICAL, so everything it lists was compared | It compared solver lines in 11 of 25 cases and sound in none; other judges ignored missing bodies, sound order, or empty inputs. Independent reviewers with planted faults found these, and two real port faults surfaced once the judges were fixed |
| Any trace difference between a mutant and the port is behaviour | The mutant search compared differently from the judge (it counted undefined contact fields, and ran without the oracle's random state). The search now uses the judge's code and run conditions |
| The first message sent to each method (coverage log) shows every method the original ran | cocos2d 1.0's scheduler fetches a method's address once and calls it directly; such methods never appeared. The emulator now also logs those fetches |
| The port's header comments list what is not ported | They were written at level 1 and never updated; the method ledger showed the listed methods were ported. Comments are not status records |

## Claims about the original game

| Claim | What disproved it |
|---|---|
| The newest build (Lite 1.0.4) is the most complete | It has 18 levels; HD 1.0.3 and iPhone 1.0.2 have 80 |
| Two files with different names are different builds | Identical hashes |
| `.caf` files are Core Audio Format | They are AIFF, 16-bit PCM mono |
| The engine version can be read from a version string | No version string survives in any release binary; the revision was fingerprinted by class and field presence |
| The bomb is a dynamic body from its spawn, because its weight is above zero | Its initialiser makes the body static; the oracle's angle stayed -0 for 170 ticks |
| The order of destroying bodies within a tick does not affect physics | Two identical port runs diverged; destruction order changes how Box2D reuses its proxies |
| A Tesla coil has only its sensor box | Its initialiser also adds two solid fixtures |
| The map entities are activated at every bomb activation | Only when three bombs remain |
| The cat's wagging loop runs until the cat is removed | The result screen pauses the whole game layer |
| The fan and magnet sound starts when an object enters the sensor circle | It starts when an object is inside the cone after the force is applied |
| Tesla's charging sound plays when the spark ramp ends | The callback is passed before the ramp in the action sequence; the argument order was misread |
| The marching shadows show the mice and the cat together | They alternate; the specification missed a return instruction |
| The stage-select title fade uses the sign as first read | The sign was reversed |
| The bounce tutorial bubble picks walls by height | It tests the x coordinate. An earlier correction fitted a new rule to an oracle frame; re-reading the disassembly found the real one |
| The bomb's paw-print track lives in screen space, as in the published cocos2d sources | The game's own `CCMotionStreak` uses the node position, so the track moves with the map. The first confirmation frames were also misread (a fixed light overlay taken for the map) |
| The aim trace starts where the touch began | It starts at the bomb's position in the level data; the end is the touch in map space |

## Claims about the oracle and the tools

| Claim | What disproved it |
|---|---|
| Atlas sprites are invisible because textures fail to upload | The upload succeeded; the atlas files write rectangles without spaces, which the emulator's parser rejected |
| The first level button opened different levels because the touch coordinates were wrong | The emulator listed directories in hash order; the game relies on sorted order |
| A 1/60 second clock in integer microseconds is phase-free | Steps alternate between 16,666 and 16,667 microseconds by absolute frame, so runs that start a frame apart diverge. The clock now uses a constant step |
| Any one-pixel change to a swipe changes the launch | Shifting the whole swipe gives an identical trace; the game uses the swipe's direction |
| Deleting the app folder resets the emulator's saved data | The emulator stores it under the bundle identifier |
| Rail drags diverged because the port's drag maths differed | The oracle replays input files in file order, and the generator had appended drag lines after a later swipe |
| Axmol's plist reader and writer round-trip floats | The writer keeps 6 significant digits; saved times differed by one float step. The port writes and reads the save file itself |
| The lr16 preview mismatch came from state carried between levels | The preview was wrong: its key was the aim angle rounded to 0.25 degrees |
| Restoring the camera at the end of a render pass holds until the next frame | Render-texture commands run later and reset every scene's camera; every menu tap with the blurred fill missed |
| A predictor that replays from the scene's start is bounded by a level's length | Retries and next-level-in-place kept the session growing; the hint slowed down until the game was restarted |

## See also

- [Project phases](project-phases.md)
- [Failure ledger](../quality/failure-ledger.md)
- [Shipped behaviour kept](../fidelity/shipped-behaviour-kept.md)
