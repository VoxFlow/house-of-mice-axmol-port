# 6. Touch input

The original is played with one finger on an iPad: swipe a mouse to launch it, tap a cannon to fire, drag a rail paddle, drag the
room to look around. The port feeds mouse clicks on a PC and touches on Android into the same touch handlers, ported from the
original. This chapter explains how the original reads touches, what it silently relies on, and how the port makes every platform
deliver the same kind of touch stream. Player-facing controls are in [controls](../start/controls.md).

## How the original reads touches

cocos2d 1.0's touch dispatcher has two kinds of receivers. **Targeted** receivers are asked one at a time when a finger goes down;
the first that claims the touch gets its moves and its end, and a swallowing receiver hides it from everyone else. **Standard**
receivers get whatever no targeted receiver swallowed. The game uses both:

| Receiver | Kind and priority | What it does with a touch |
|---|---|---|
| Menus in the HUD (pause, reset) | Targeted, cocos2d's menu priority (-128), swallowing | Buttons |
| Pause menu and result screen (`Layer_Modal`) | Targeted, lowest possible value (asked before everything), swallowing, only while shown | Forward the touch to their own buttons and claim it. While either is up, the HUD and the game see no touches at all (**proven** on the oracle: a reset tap and a mouse press while paused are swallowed) |
| Bomb (the mouse) | Targeted, priority 0, swallowing | Claims a touch only when it is ready and the touch is inside its sprite's bounding box doubled around its centre. Moves update the aim trace (dots from the mouse's start point towards the finger). The end launches it with a fixed force along the swipe; a release exactly at the press point gives no force and returns it to ready. 0.7 s after the touch, a finger that has barely moved launches it straight up. It also handles a cancelled touch |
| Cannon | Targeted, priority 0, swallowing | Claims any touch inside its sprite's bounding box, even when empty, and fires if loaded. Its move and end handlers are empty |
| Bounce rail (`RailObj`) | Targeted, priority 0, swallowing | A touch on the thumb starts a drag; each move projects the finger's movement on the rail's axis, normalised by the move's length, and clamps the thumb to its range. It has no cancel handler, so a cancelled drag leaves its drag flag set, as on iOS |
| Level layer (`Layer_Game`) | Standard | A touch nobody claimed drags the room: the camera stops following the mouse and jumps to the dragged position, clamped to the map, truncated to whole points on every move |
| Door and level grids (`SlidingMenuGrid`) | Targeted, priority 0, swallowing | A press selects an item; any move turns the press into a page drag, which never activates the item |
| Movie player | - | Any tap skips the movie |

Targeted receivers of equal priority are asked newest first. Cannons and bounce rails register when the level is built and each
mouse when it spawns, so the current mouse is asked before the machines. The tutorial guides have no touch handling at all.

The core models this dispatcher (claim on down, moves and end to the claimer only, standard delivery of the rest) with the
receivers above; the menus in the app use Axmol's menu listeners.

## What the original relies on

The handlers above assume properties of the iPad's touch stream that they never check:

- **One finger.** The game's view is single-touch (only Outfit7's promotion views enable multi-touch).
- **Whole points.** Touch locations on the iPad are whole points, and the room drag truncates every move to a whole point.
- **A move means the finger moved.** UIKit sends a move only when the location changed. `-[RailObj ccTouchMoved:]` divides by the
  length of the move with no zero check.
- **Ordered phases.** Down, moves, then up or cancel, for the same finger.
- **Cancel on interruption.** When the system interrupts the app, iOS ends the touch with a cancel.

Touches are delivered by the run loop before the frame's scheduler tick, which the core reproduces (see
[the simulation core](04-simulation-core.md)).

## The port's input adapter

A PC or an Android phone does not give these guarantees. Axmol reports a move even when the position has not changed, a scaled
window gives fractional points, Android reports a resting finger's drift as moves, and a mouse button released while the window is
not focused never arrives. The port restores the iOS properties in one place, `hom::TouchAdapter`
(`Port/HouseOfMice/core/include/hom/touch_adapter.h`), used by the app's `PlayScene` and, during development, by the stress tool,
so the tests ran the adapter that ships:

- **One finger.** The first touch owns the game; other fingers are ignored until it ends or is cancelled. Android multi-touch is also
  turned off in the activity.
- **Whole points.** Every position is rounded to a whole point before the game sees it. (A scaled window once turned a 200-point
  drag of the room into a 144-point camera move, because each move's fraction was lost.)
- **No move to the point already delivered.** Such a move is dropped.

### Why: the rail NaN

On Android, the red rail paddle of sewer levels 9 and 10 vanished when the player slid it, and the levels could not be finished.
Cause: Axmol delivered moves of zero length (and rounding to whole points made more of them); the original's rail handler divided by
the move's length and set the thumb's position to NaN, and a sprite at NaN is not drawn. Nothing reported an error. UIKit never sends
such a move, and the emulator's UIKit layer does not either, which is why twelve oracle rail-drag comparisons had passed: the handler
had been compared, the stream property had not. Dropping zero-length moves fixed it; replaying a raw stream reproduces the NaN
on 11 of the 12 bounce-rail levels (on sewer 14 the bomb covers the rail thumb at the drivers' point, so it was not driven), and the adapter stops it on all of them. See
[failure ledger](../quality/failure-ledger.md) (B36, B37).

### Touch slop on Android

The door and level grids turn any move into a drag. A real finger on an Android screen drifts by a pixel or two while pressing, so
taps on doors and levels did nothing. On Android the grids now take moves only after the finger has left an 8 dp radius. Checked on
a phone: a press that drifts 2 pixels activates a door or a level, a 450-pixel swipe still turns the page.

### Cancel handling

Losing window focus or minimising the window ends the touch in progress with a cancel, as iOS does on an interruption. Before this,
a room drag or a held mouse stayed down after focus came back. The oracle fork was extended to send cancels, and a cancel on the
mouse, a rail thumb, a cannon and the room drag each gave IDENTICAL traces. The pause menu and the result screen block game touches
exactly as the original's `Layer_Modal` does.

Esc on a PC and the Android back button open the level select; the original has no back key (a registered difference).

## Aim aids

The original shows aim dots while a mouse is dragged. Two additional aids were built, which are not part of the original and are
registered separately. Only the aim-path hint is in this repository; the aim assist was a development aid and is not included.

| Aid | Who it is for | What it does | Status |
|---|---|---|---|
| **Aim-path hint** (`Source/AimHint.*`) | Players: an option, off by default | While aiming, draws the whole path the mouse would take if released now (red, green when it reaches the cat, up to 12 s); with a loaded cannon, the path a tap would fire. The path comes from a shadow copy of the bit-exact core that replays the session plus the hypothetical release on a worker thread. Toggled by five taps on the logo in Options, H on a PC, or three presses with three fingers on Android. Saved in the device settings, never in the game's save, and never active in the development build's scripted runs | A port addition the owner asked for (gameplay assist, accepted enhancement). Predictions checked against the actual flight: 0.00 pt on three test shots (one of them into a cannon). Known: the first finger of a three-finger press reaches the game as a touch |
| **Aim assist** | Development only; not included in this repository | A shot preview used to record winning plays for the levels the solvers could not win; a recorded play counts only after it is replayed IDENTICAL on the oracle | Dev aid, never in normal play. 17 hand-played levels recorded this way replayed IDENTICAL and winning on the original |

Because the core cannot be copied mid-level, the hint replays from a restart point. Each retry or next level in place starts a new
restart point from the state an empty physics world keeps; that rebase was checked bit-exact on all four stages (116 of 116
rebased games identical to the live game, tick for tick). An aim in progress ends on a cancel. See
[divergences](../fidelity/divergences.md).

## Input-shape coverage and stress replay

A comparison proves a handler only on the streams it was fed, and the recorded inputs all came from one platform's stream. Two
development tools (not included in this repository) cover the shapes that stream never contained:

- **Coverage map** (`input_coverage.py`). For every identical oracle run (440), it records which receiver got which shape
  of touch: a tap, a down and up in the same tick, several moves in one tick, a zero-length move, a jump of 100 points, a reversal,
  an off-screen point, a hold, a cancel, a touch during pause, and so on. Of the 126 receiver-by-shape cells, 51 have been compared
  on the original and 75 have not, mostly on the HUD and the pause and result menus and in rare states. Before this map existed,
  no cancel on any receiver and no hold, reversal, jump or off-screen point on a rail had ever been compared.
- **Stress replay** (`hom_input_stress`, driven by `input_stress.py`). Every oracle input is replayed through the
  shipping adapter with variants the original could not tell apart (repeated points, a second finger, sub-point jitter), which must
  give the same game state every tick, and synthetic gestures are run on every receiver of all 80 levels. After every tick it checks
  for invalid numbers, a touch left owned after its end, a mouse left held with no finger, a rail left dragging after an up, and the
  camera leaving the map. Latest run: 6,888 runs, no failure. The informational lines record the original's own behaviour (the rail's
  drag flag kept after a cancel) and the raw-stream NaN the adapter exists to stop.

Selected stress gestures are exported as oracle inputs and recorded on the original, so the shapes that matter are compared, not
only survived.

## See also

- [Controls](../start/controls.md).
- [Time and frame pacing](11-time-and-frame-pacing.md): how a room drag is drawn ahead of the tick on fast displays.
- [Compatibility register](../technical/compatibility-register.md): P1 (input), A5 (aim-path hint), O13 (oracle cancel); A3
  (aim assist) is a removed development aid.
