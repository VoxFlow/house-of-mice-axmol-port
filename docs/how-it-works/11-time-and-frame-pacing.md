# 11. Time and frame pacing

The original advances its game exactly once per screen refresh of a 60 Hz iPad, and its physics does not look at the clock. The
port keeps that rule: the game always takes 60 steps per second of real time, whatever the display does. On displays faster than
60 Hz, the port draws smooth in-between pictures without changing a single step of the game.

## How the original keeps time

- **The frame.** The cocos2d director runs from the display link with a 1/60 s interval (**supported**: read from the start-up
  code). Its frame time `dt` comes from the wall clock.
- **The game update.** `Layer_Game` schedules `update:` once per director frame. While a level is in play, each update runs one
  Box2D step of a fixed 0.03 s with 8 velocity and 1 position iterations (**proven**). The step never uses `dt`. So the game's
  speed is tied to the update rate: at 60 updates per second the world advances 1.8 s of physics time per real second.
- **What uses `dt`.** Actions (animations, fades, delays), timers, the camera's follow speed and the level clock use the frame time.
  The level clock (the elapsed time used for the score) runs from the first mouse's activation to the win and stops while the game
  is paused.
- **Pause.** The pause menu calls the layer's `onExit`, which stops its update, its actions and its touches; Continue restarts
  them. The result screen pauses the game the same way after its 0.3 s zoom-in.
- **The app lifecycle.** When the iPad app resigns (home button, alert), it saves, pauses the director and the audio manager; on
  return it resumes where it was. There is no pause menu for this.

A game that ties physics to frames runs at the speed the original intended only at 60 updates per second. The port therefore
never steps the game at the display's rate.

## How the port clocks ticks

One **tick** is one original update: the core's game step, its action pass and the presenter's work for that step (see
[the simulation core](04-simulation-core.md)). The frame time handed to the core is the oracle's constant 16,667 microseconds, the
same `dt` sequence the oracle records, so actions and the level clock advance exactly as in the comparisons.

The development build has two loops (`Source/PlayScene.cpp`); this repository keeps only the play loop:

- **Scripted runs** (oracle comparisons, captures, replays, started by test switches that are not included in this repository)
  take one tick per frame at 60 frames per second, with Axmol's own actions forced to the oracle's `dt` to the last bit
  (register A4). Every app comparison in this documentation ran this loop.
- **Play** accumulates real time and takes a tick whenever half a tick or more has built up, at most four per frame. Over time this
  is exactly 60 ticks per second.

Earlier, play mode ran Axmol's action pass once per displayed frame while the game ticked at 60 Hz. A check that runs every
recorded level in play mode at forced 75, 144 and 500 fps against scripted mode of the same build found 14,737 to 23,318
differences per level. The play loop now runs the action pass once per tick with the oracle's `dt` (`HomActionManager`
tick-driven mode), as scripted runs do. The same check then gave 240 of 240 runs identical to scripted mode, tick for tick
(**proven**). Play mode is the verified semantics.

## Drawing between ticks

A 60 Hz game on a 75 Hz display repeats one picture in five (a 15 Hz judder); at 144 or 500 Hz each position is held for several
refreshes. The port's `DrawSmoother` (`Source/DrawSmoother.h`, register P8) draws positions, rotations, scales and opacity between
the last two ticks:

- It records each node after every tick, and before drawing it writes the in-between value only for what the tick alone moved. A
  node an animation owns at that moment is left alone.
- After the scene is drawn, it restores the tick values. Ticks, the presenter, hit tests and the comparison tools therefore only
  ever see tick values.
- Level loads snap every node; a warp snaps only the bomb's nodes; any step over 160 points snaps that node (the largest
  continuous move found in all 80 levels is 130 points, debris at Box2D's speed cap).
- The map is drawn on whole physical pixels to avoid tile seams. While the player drags the camera, the camera is drawn at the
  core's position plus the moves not yet ticked, so it follows the finger at display rate; the aim trace follows the newest touch
  the same way.
- Frame times are snapped to the measured refresh period, so timer noise does not show as speed wobble.
- The frame interval is 0, so vsync alone paces the frames. On a 60 Hz display (59.94 Hz included) it draws the newest tick with no
  added delay; on other rates the picture is one tick (16.7 ms) behind real time.

Rejected: stepping the physics at the display rate (changes every Box2D result), extrapolating past the last tick (overshoots at
every contact in a game of bounces), and re-simulating partial ticks (Box2D 2.1.2 cannot snapshot a world).

### Measurements

A development script (`pace_check.py`, not included in this repository) replays oracle inputs in the play loop with vsync off and a forced frame rate standing in for a faster
display, logs every drawn frame, and counts frames in which the moving bomb is drawn where it was in the previous frame:

| Frame rate | Newest tick only | With the smoother |
|---|---|---|
| 75 fps | 21-23% | 1-6% |
| 144 fps | 59-60% | 1-8% |
| 500 fps | 88-89% | 0-11% |

The remainder with the smoother is the camera following the bomb on whole pixels. All runs held 60.0 ticks per second. A camera-drag
test moved the map the full 200 points with no backward step at all three rates. A restore check found 0 errors in 7,172,626 node
checks over 18 runs (**proven** for these runs). An earlier version of the tool restated the clock's own arithmetic rather than
measuring the screen; it was replaced.

Not measured: real vsync on high-refresh monitors, variable refresh rate, 59.94 Hz drift and full screen. On Android, a 32-bit phone
(Android 13, armeabi-v7a) ran the menus and level 1-1 with no frame over 1.5 refresh periods; this was measured by hand and not saved. The port does not yet ask Android for a higher refresh rate. Known limit:
the bomb track's newest point is the tick position, up to one tick ahead of the drawn bomb, mostly under its sprite.

## Pause, resume and app lifecycle

- **Pause menu and result screen.** The core reproduces the original's pause, so game time, physics and actions stop inside it; the
  app pauses the level's nodes to match. The three recorded interface runs, a pause among them, are identical to the original's
  traces (**proven** for those runs).
- **Background and quit.** The port saves on background and on quit, as the original does (see
  [saves](10-saves-and-progression.md)). An interruption cancels a touch in progress, as iOS sends a touch cancel: a mouse released
  while the window was unfocused never reached the game, so a drag or a held bomb stayed down. In the background the frame loop
  runs at 1/30 s, because a stopped director at interval 0 spun a CPU core. Audio pauses and resumes.
- **Scripted runs never pause** (development build). Resuming resets the next frame's `dt`, which shifted comparison timelines by a frame when the
  window lost focus.

## The aim-path hint

The aim-path hint (a port addition, off by default; register A5) shows where a release or a cannon shot would go. The core cannot
copy a Box2D world mid-level, so a second copy of the core replays the level from its load, with every touch and tick so far plus
the hypothetical release, on a worker thread. A new prediction is requested each tick the worker is idle. Earlier it was requested
every fourth tick, a 15 Hz line that stuttered on the phone.

The replay grows with time since the level's load. At every retry or next level the live game captures a small record of the
state that outlives a level, so a new session starts from that load instead of from the scene's start; before this, predictions
slowed down the longer the game ran. Costs: on the PC 0.2 to 0.5 ms per prediction, flat over 30 retries (0.31 to 0.39 ms mean);
on the 32-bit phone 3.2 to 7.8 ms per replay on level 1-1, about 47 predictions a second while aiming. The worker never stalls the
game; a level left running a long time only makes the line update less often. In 116 rebased games across all four stages the
replay matched the live game tick for tick (**proven** for those runs). In the development build, scripted runs never start the
hint.

## See also

- [Rendering and screen shapes](07-rendering-and-screen-shapes.md)
- [Touch input](06-touch-input.md)
- [Platforms](12-platforms.md)
- [Compatibility register](../technical/compatibility-register.md)
