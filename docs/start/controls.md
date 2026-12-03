# Controls

The original is played with one finger on an iPad. On a phone or tablet the port is played the same way. On a PC the mouse is
the finger, and a few keys cover what the iPad did with its hardware or what the port adds. The input adapter (compatibility
register P1) feeds the mouse and the touch screen into the game's own touch handling; there is no second gameplay path.

## Playing a level

| Action | Touch | Mouse |
|---|---|---|
| Launch the mouse | Swipe from the mouse in the direction to roll | Press on the mouse, drag, release |
| Let the mouse roll by itself | Touch and hold the mouse without swiping: it rolls after a short timeout, as in the original | Press and hold on the mouse |
| Fire a loaded cannon | Tap the cannon | Click the cannon |
| Move a bounce rail | Drag the rail's thumb | Drag the thumb |
| Look around the level | Drag an empty part of the map | Drag an empty part of the map |
| Pause, retry, level select | The on-screen buttons | Click the buttons |

The launch strength is fixed by the game; only the swipe's direction matters.

## Menus

Menus are operated as on the iPad: tap or click buttons, swipe or drag to change pages in stage and level select. Sound and
music are switched in **Options**.

## PC keys

| Key | Where | Action |
|---|---|---|
| `F11` or `Alt+Enter` | Anywhere | Toggle fullscreen. Back in windowed mode, the window returns to its starting size. |
| `Esc` | In a level | Go to level select, as the pause menu's level-select button does. The original has no back key; this is a port addition (register A2). |
| `H` | In a level | Switch the aim-path hint on or off (see below) |

## Phones and tablets

| Input | Where | Action |
|---|---|---|
| Back button or gesture | In a level | Go to level select, like `Esc` on a PC |
| Three presses with three fingers, each within a second of the last | Anywhere | Switch the aim-path hint on or off |

The game takes one finger at a time, as the original did. While a finger is down, further fingers are ignored until it lifts.

## Aim-path hint (optional)

The hint is a port addition, requested by the maintainer as a player aid and off by default (register A5). When it is on, the
game draws the path the mouse would take if released now, while you aim; with a loaded cannon, the path a tap would fire. The
line is red, and green when the path reaches the cat. The prediction comes from a second copy of the verified gameplay core that
replays the level so far, so it uses the game's own physics rather than an approximation. It shows a release at that moment;
the world keeps moving while you aim, so a later release can take a different path.

Switch it on or off in any of these ways; the setting is remembered:

- tap the logo in **Options** five times, each tap within a second of the last (all platforms);
- press `H` in a level (PC);
- three presses with three fingers, anywhere in the game (Android).

Known limit: on Android, the first finger of a three-finger press reaches the game as an ordinary touch, so it can fire a loaded
cannon or press a button under it.

## Notes

- Touches reach the game in whole iPad points, as on the iPad. This matters for the original's own touch code (see
  [touch input](../how-it-works/06-touch-input.md)).
- When the window loses focus, or Android interrupts the app, a press in progress is cancelled, as iOS cancels a touch.
- The only start-up option is the screen fill: on the PC, `--letterbox` (or `HOM_SCREEN_FILL=letterbox`) shows black bars instead
  of the blurred fill; Android always uses the blurred fill. The development build had a developer aim assist and test switches; they are not included in this
  repository (see [where the port differs](../fidelity/divergences.md)).

## See also

- [Download and run](download-and-run.md)
- [Troubleshooting](troubleshooting.md)
