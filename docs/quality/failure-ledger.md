# Failure ledger

Selected blockers from the project's blocker ledger (a development record kept outside this repository): what went wrong, what was wrongly assumed, and what actually
caused it. The selection favours failures whose cause is likely to recur in other ports of cocos2d-iphone games, emulator-based
oracles, or ports judged by recorded inputs. The ledger IDs are kept for cross-reference with the
[compatibility register](../technical/compatibility-register.md).

## Oracle and tooling

| ID | Symptom | Wrong assumption | Actual cause | Resolution |
|---|---|---|---|---|
| B1 | The emulator stopped at a missing system function, then at another | A released emulator runs a cocos2d 1.0 game unmodified | The emulator lacks several APIs the game and cocos2d use | A local emulator fork; after the third gap, a census of every import and selector instead of one fix per run |
| B2 | Every atlas sprite invisible in the oracle's main menu | Compressed textures fail to upload | The atlas files write rectangles without spaces; the emulator's parser required them and returned empty rectangles | Parser accepts both forms. The clue: every broken item came through the atlas cache |
| B3 | The first level button opened a different level in each run | Touch coordinates were wrong | The emulator listed directories from a hash map; the game relies on the iPad's sorted listing | Sorted directory order in the fork |
| B4 | Null read two ticks into a level | (none formed: the crash address was read first) | The emulator never ran C++ constructors of Objective-C++ objects | Constructors and destructors run on allocation and release |
| B5 | Two oracle runs diverged at tick 1 or 2 | The game logic is nondeterministic | Level start moved by a frame between runs, and an integer 1/60 s clock gave phase-dependent steps | Constant virtual frame time; input timed from the start of gameplay |
| B1.2 | "C compiler is broken" during the emulator build | The compiler or the path was wrong | The Windows 260-character path limit, hidden under a generic CMake message | Build at a short temporary path |
| T1, T4 | Scripts died with a Unicode error printing strings from the binary | Setting an environment variable fixes the console encoding | The Windows console rejects some bytes; Python's isolated mode ignores the environment variable | Every script that prints untrusted text reconfigures its output encoding in code |

## Gameplay core

| ID | Symptom | Wrong assumption | Actual cause | Resolution |
|---|---|---|---|---|
| B9 | First port run diverged at tick 104: bomb angle +0 against -0 | The bomb is dynamic from spawn because its weight is above zero | The bomb's initialiser makes the body static | Port the call; then identical over the whole run |
| B13 | Level 3 identical in one run, diverged in the next | The port is deterministic by construction | A set ordered by object pointers; destruction order changes how Box2D reuses its proxies | Ordered cleanup (oracle addresses in the harness, newest first in the product) |
| B14 | One new contact got different impulses although bodies, contacts and warm-start state were bit-identical (levels 4, 5, 15) | The game links stock Box2D (constants checked against literal pools) | The game's Box2D copy compares the bounce threshold with 0 in an instruction; stock uses 1.0 | Vendored copy changed; a one-step replay of the isolated body found it after about twelve failed experiments |
| B10 | A mutant that aborted at tick 286 was reported IDENTICAL | Allowing a length difference only shortens the comparison | The diff could not tell a finished run from a crashed one | Traces end with a completeness marker; the runner's exit code is checked |
| B16 | Four rail-drag runs "diverged" at the first move | The port's drag maths differed | The oracle replays an input file in file order; the generator appended drag lines after a later swipe | Inputs sorted by time and validated before every comparison |
| B17 | The save matched in every record, but every elapsed time differed by one float step | Axmol's plist helpers round-trip floats | The writer keeps 6 significant digits; the reader keeps 7 decimals | The port writes and reads the plist itself; floats compared as bits |

## Verification

| ID | Symptom | Wrong assumption | Actual cause | Resolution |
|---|---|---|---|---|
| B18 | A mutant search reported over a thousand killing inputs; on the oracle the mutants survived | Any trace difference is behaviour | The search compared differently from the judge and ran without the oracle's random state | The search shares the judge's code and run conditions |
| B19 | Reviewers with planted faults showed judges passing real differences | A judge that passes the clean pair and catches one fault is sound | Judges grew feature by feature without a planted fault per feature | A planted fault for every compared field; two real port faults then surfaced |
| B20 | The user doubted that later levels' mechanics were verified | A bit-exact run proves the mechanics; one input per level exercises them | 21 of 80 inputs won; the planned method census and per-level wins had never been built | Method ledger, mechanics matrix, solvers; three unported paths found and ported |
| B21 | Reviewers found faults the oracle cannot see: relative move actions, loop timing, no save on quit, sounds loaded late, and faults in the new tools | The app layer and the new tools were judged by what they were built to show | The oracle traces cover the core only | Engine semantics set to cocos2d 1.0; planted faults for every new tool |
| B33 | Play mode differed from scripted mode by 14,737 to 23,318 differences per level | Checks that pass in scripted mode cover play mode | Play stepped animations per frame on real time; every verified order assumed one pass per tick | Animations stepped per tick in play; a play sweep in the check set (240 of 240 identical) |

## App layer and platform

| ID | Symptom | Wrong assumption | Actual cause | Resolution |
|---|---|---|---|---|
| B15 | The app crashed at start once the HUD was added | The copied iOS font and PNG were usable as shipped | Xcode had crushed the PNGs into Apple's CgBI format, and cocos2d adds the "-hd" suffix to font pages itself | The asset step decodes CgBI and rewrites the font pages |
| B27 | Animations stepped in the wrong order; scripted runs went silent during transitions | Axmol's action manager and transitions behave like cocos2d 1.0's | Axmol visits animated nodes in hash order and disables the whole event dispatcher during a transition | An ordered action manager; transitions block touches only |
| B28 | The cheese bob started one tick late, and an earlier fix had only imitated the delay | (A deferral that matched the measurement was taken for the cause) | The cheese's start callback stops all actions first, so its new animation steps one tick later | Port the stop; the deferral removed |
| B32 | Rolling frames one ahead after warps; the magnet glow at double speed in some levels | A remainder at the warp exit; a fixed effect speed | The original resets the rolling animation at three call sites; the magnet's two loops share one animation | Replaying the original's formula on the original's own body records found the missing reset |
| B34 | With the blurred screen fill, every menu tap missed | Restoring the camera after a render pass holds until the next frame | Render-texture commands run later and reset every scene's camera to the window centre | Re-centre the camera after the draw as well |
| B35 | The aim-path hint got slower the longer the game ran | A replay from the scene's start is bounded by a level's length | Retries and next-level-in-place kept the replayed session growing | Capture an empty world's leftover state at each level load and restart the replay there; 116 of 116 identical |

## The rail NaN family (B36, B37)

This is the project's most instructive failure, because every check passed while it shipped.

**Symptom.** On Android, in sewer levels 9 and 10, the red rail thumb vanished when slid, and the levels could not be finished.

**Cause.** The original's `-[RailObj ccTouchMoved:]` normalises each finger movement by its length, with no zero check. On the
iPad that is safe: iOS sends a move only when the finger's location changed. Axmol on Android does send unchanged moves, and
rounding touches to whole points (added for another fidelity reason) made more of them. Dividing by zero made the thumb's
position NaN. A sprite at NaN is not drawn, and nothing reported an error.

**Why the checks missed it (B37).** The rail handler had been compared bit-exact in 12 oracle runs. But every recorded input came
from one platform's event stream, so that stream's guarantees (moves only on a change, one finger, whole points, no cancels) were
constants that no run varied. When the coverage map was built, 98 of 126 receiver and stream-property cells had never been
compared: no cancel on any receiver, and no hold, reverse, jump or off-screen point on a rail. Nothing looked for NaN while a game
ran.

**Sub-failures.**

- B37.1: the agent told the user, and wrote in the register, that no oracle run drags a rail. It had searched one folder of input
  files; the 12 rail runs were in a batch list. Corrected; "was X compared" is now answered by the coverage map.
- B37.2: the stale-binary guard refused every check after a new tool source was added, because it counted every source in the
  tools folder as an input of every binary. Each binary now counts only its own sources.
- B37.3: a raw zero-length move did not break the original's thumb in the oracle, because the emulator's UIKit layer drops such
  moves, as iOS does. This confirmed the cause.

**Resolution.** Moves to the point already delivered are dropped before the game, in one adapter (`hom::TouchAdapter`) shared by
the app and the development stress tool, so the tests ran the adapter that ships. The checks in
[testing and validation](testing-and-validation.md), section 4 and 5, were built in answer. The original handler is unchanged.

## Patterns

- **Silence is not success.** The NaN thumb, a crashed run reported as identical, a judge that ignored a missing body: none
  produced an error. Every check needs a planted fault that must fail, and every value that can become NaN needs a check that looks
  for NaN.
- **A comparison proves a handler only on the inputs it was fed.** Coverage of code paths is not coverage of input shapes.
- **The game's copy of a library is its own revision.** Box2D's threshold and `CCMotionStreak`'s coordinate space both differed
  from the published sources.
- **The emulator is code too.** Several oracle faults were emulator gaps, and some had to be fixed so that the reference itself
  was right.
- **Engine names are not engine semantics.** Axmol's `MoveTo`, fades, loops, action order and plist writer all differ from
  cocos2d 1.0's in ways that only show in a comparison.

See [lessons learned](lessons-learned.md).
