# Shipped behaviour kept

Some things the port does look like defects but are the original game's own behaviour. Each was checked against the original's
code or against the original running in the oracle, and kept. They are listed here so that nobody "fixes" them by mistake.

Evidence strength follows the project's labels: **proven** (an oracle run or comparison shows it), **supported** (a reading of
the original's code, or a partial run), **inferred** (reasoning only).

## Gameplay and physics

| Behaviour | Cause in the original | Evidence |
|---|---|---|
| **The camera jumps back to the bomb while you drag the screen.** Dragging the map during a bomb's flight works only until the bomb next touches something; then the view returns to the bomb | `-[Layer_Game ccTouchesMoved:]` clears the "camera follows bomb" flag, but `-[Layer_Game bombLaunched]` and `-[Layer_Game bombCollided:]` set it again, the latter on every bomb contact | Supported: code reading of both methods in the original; the drawn camera is compared in the scene-graph sweep, not in the core traces |
| **Swipe length does not change the launch.** A short swipe and a long one in the same direction roll the bomb equally hard | The rolling force is a fixed 520 along the swipe direction; only the direction is used | Proven: shifting a whole swipe by one pixel gives a bit-identical oracle trace, while moving only its end point changes the launch (K7); the force constant read in the original |
| **A held bomb rolls by itself** about 0.7 seconds after the touch, even if the finger has not let go | The bomb's own swipe timeout (`kSwipeTimeout`) | Supported: code reading; the port's oracle comparisons with held touches are identical |
| **Bouncy contacts.** Objects bounce off each other at contact speeds where stock Box2D would let them rest | The game ships its own copy of Box2D 2.1.2 with `b2_velocityThreshold` set to 0, so restitution applies to every approaching contact point. The same copy allows 12 polygon vertices instead of 8 | Proven: levels 4, 5 and 15 diverged from the oracle until the port used the game's value; a mutant with the stock value is caught (B14, K15) |
| **Debris lands differently between two plays of the same shot.** Wood and metal fragments can scatter differently even when every input is the same | When several objects are removed in one tick, the original removes them in the order of their memory addresses. That order depends on the allocator and changes between runs of the original itself | Proven: two oracle recordings of the same input disagree on debris (sewer 3). The port keeps the same rules but uses a fixed order (newest first); see [divergences](divergences.md), P6 |
| **A collision that destroys the bomb still leaves a paw-print streak**, and two hits in one tick leave two streaks | `-[Bomb BeginCollision:]` calls `addNewTrack` before it checks whether the bomb dies; each call starts a streak | Proven for the streak count in the scene-graph comparison; the reason for several streaks following the bomb at once is observed, not read (B28, B31) |
| **The bomb's paw prints move with the map**, not with the screen, when the camera scrolls | The game links a cocos2d revision whose `-[CCMotionStreak update:]` uses the node's own position. The published cocos2d 1.0 sources convert to world space instead | Proven: oracle frames show the background and the paw column both shift by 55 pixels (K24) |
| **The magnet's glow runs at double speed in some levels** and at normal speed in others | The magnet's start-up loop and its entry loop share one animation, so both step it while the start-up loop lives. The leave handler stops every effect whenever its cone is empty, also for objects that never entered, which in some levels ends the start-up loop before the first entry | Proven: frame-by-frame comparison with the oracle, 0 differing frames in six magnet levels after the port reproduced it (B32) |
| **The cat stops wagging when the result screen opens** | `callback_ShowUI` pauses the whole game layer; every looping animation in the world stops with it, including the streaks | Proven: the oracle's random-number log shows no wagging draw after the result screen (K14) |

## Input

| Behaviour | Cause in the original | Evidence |
|---|---|---|
| **A rail thumb stays "grabbed" after an interrupted touch** until the thumb itself is touched and released again; an up from any other touch leaves it set | `RailObj` has no `ccTouchCancelled:` handler, so a cancelled drag never clears its drag flag | Proven: an oracle run with a cancel on a rail thumb is identical to the port; the stress replay reports this state 37 times as information, not failure |
| **The rail handler divides by the length of each finger movement** without a zero check | `-[RailObj ccTouchMoved:]` normalises the movement from the previous location. iOS never sends a move of zero length, so the division never fails on the iPad | Proven: the emulator's UIKit layer drops zero-length moves as iOS does, and a raw zero-length move makes the thumb invalid in the port on 11 of the 12 bounce-rail levels (on sewer 14 the bomb covers the rail thumb at the drivers' point, so it was not driven). The handler is kept unchanged; the [input adapter](../how-it-works/06-touch-input.md) restores the iOS guarantee instead (B36, B37) |
| **Only one finger counts** in a level | The original's game view never enables multi-touch; only Outfit7's promotion views do | Supported: code reading; the port's oracle edge cases (a tap in one tick, two moves per tick) are identical |
| **A level or door button does not open if the finger moves at all** on PC | The original's `SlidingMenuGrid` turns any move into a drag that never activates. A second touch is refused and a cancelled touch only deselects | Supported: code reading, and a scripted double tap on a door matches the oracle. On Android a small touch slop was added, because a resting finger drifts; see [divergences](divergences.md) |

## Screens and menus

| Behaviour | Cause in the original | Evidence |
|---|---|---|
| **Loading screens hardly ever appear on a PC** | The loading screens show only while a texture is still being loaded, and last as long as the load | Supported: the rule ported from the original; the inter-scene loading screen appears in oracle recordings and not on a fast PC |
| **The bounce tutorial bubble appears on only one wall** in living room 9 | The guide tests each wall's x coordinate against a threshold; only one wall qualifies in that level | Proven: an oracle frame shows one bubble on that wall, and the disassembly tests x, not y as the first reading of the code assumed (K18, K23) |
| **Credits start part-way into the video** | The original starts the credits movie at 18 seconds | Supported: code reading; the port plays a copy cut at 18.0 seconds |
| **No Twitter or "Buy full version" button**, and the Facebook button appears only after a new best score | HD 1.0.3 has callbacks for these, but no button that reaches them; the Facebook item is shown only on a new best | Supported: code reading; the Facebook rule click-tested in the port |
| **No Game Center rank** on the score windows | The port takes the original's own "Game Center not available" path | Supported: the oracle also runs without Game Center, and the score windows match its frames |

## Kept but invisible

The camera's speed limit in the original computes a distance as `dx*dy + dy*dy` instead of `dx*dx + dy*dy`. On the iPad canvas
the camera never moves sideways (dx is 0), so the slip has no visible effect; the port computes it the same way. Supported: code
reading.

## Why these are kept

The port's rule is to reproduce the shipped game. Changing an original behaviour is a separate decision with its own entry in the
[compatibility register](../technical/compatibility-register.md). None of the behaviours above has been changed in the gameplay
core. Where the port needed a different mechanism (the debris order, the Android grid slop), that difference is listed in
[divergences](divergences.md).

## See also

- [Divergences](divergences.md)
- [Corrected claims](../history/corrected-claims.md): several of these behaviours were first reported as port defects
- [Fidelity rules](../knowledge/fidelity-rules.md)
