# 5. Levels and objects

The game has 80 levels in four stages of 20. Each level is a tall room, scrolled vertically, with a mouse start point, cheese, the
cat and a set of obstacles and machines. This chapter describes how a level is stored and built, what every object does, and how
each object's behaviour was checked against the original.

## Stages

| Stage | Level files | Short name in the records |
|---|---|---|
| Living room | `livingroom_0001.lvl` to `_0020.lvl` | lr01 to lr20 |
| Kitchen | `kitchen_0001.lvl` to `_0020.lvl` | kc01 to kc20 |
| Sewer | `sewer_0001.lvl` to `_0020.lvl` | sw01 to sw20 |
| Cellar | `cellar_0001.lvl` to `_0020.lvl` | ce01 to ce20 |

The stages are listed in the order the game creates them (living room, kitchen, sewer, cellar). A stage opens when every level of
the one before it has been cleared, and within a stage the next level opens when the previous one is cleared; see
[saves and progression](10-saves-and-progression.md).

The original never sorts its level list: it lists the bundle directory and takes the `.lvl` names in the order the file system
returns them, which on the device is HFS+ catalogue order (case-insensitive). The port and the oracle both reproduce that order
(**proven**: the emulator's unsorted listing once loaded a different level for the same button on every run).

## Level file and map

A `.lvl` file is plain text, read with the original's `scanf` formats:

- a header: level id, stage, level name, map name and the number of mice (bombs) for the level;
- the number of objects;
- one line per object: its type name (for example `OBJ_OBSTACLE_WALL`), x and y in 1x pixels, a rotation in whole degrees, a
  scale, and two integers and two floats whose meaning depends on the class (a spike's flip, a rail thumb's start, a Tesla coil's
  initial charge).

Positions are multiplied by the iPad's size factor (2.0) when the level is built; physics works in metres of 32 level-file
pixels. A missing or malformed field is an error, never guessed. The map named in the header is a Tiled map, `<map>-hd.tmx`, plus on iPad a frame
map `<map>-ipad_frame-hd.tmx` drawn beneath it, which adds 64 pixels of art at each side; the camera's x is fixed at that offset and
only y scrolls. The map's size in pixels sets the four boundary edges and the camera limits.

Building a level follows the original's order (**proven**): the map, then four boundary objects, then every object in the file in
file order except the mouse, which the level timeline spawns later (a camera scroll to its start point, an appearing animation,
then activation). The first mouse's activation also starts the level clock and activates every machine in the map; later mice do
not (a first reading had them re-activate the machines, and the Tesla traces disproved it). When a mouse is lost and others remain,
the camera scrolls back and the next one appears.

## Object classes

The factory picks a class from the object's type name. The table lists every class the shipped levels use, what it does, and the
number of levels that contain it.

| Class | Type names | Levels | What it does |
|---|---|---|---|
| Bomb (the mouse) | `OBJ_STARRING_BOMB` | 80 | Waits until touched, launched by a swipe with a fixed force of 520 along the swipe direction (its length does not matter), rolls until it hits something that ends it, eats cheese on the way. A still touch held for 0.7 s launches it straight up. A rolling mouse has a 10-second limit. Before launch its body is static, so it is never moved by physics until the swipe |
| Cat | `OBJ_STARRING_CAT` | 80 | The goal. A mouse that reaches it ends the level with the cat's dying animation; the cat watches the mouse and laughs when one is lost. It is flagged as an invincible entity in the path a cannon-fired mouse takes, which was checked in its own oracle run |
| Item (cheese) | `OBJ_STARRING_ITEM` | 80 | A sensor: eaten once by a passing mouse, counted for the result, removed after its sparkle |
| BoundaryObj | `OBJ_MAP_BOUNDARY` | 80 | Four static edges around the map, built from the map size; no sprite |
| SimpleObj (obstacles) | `OBJ_OBSTACLE_100x100`, `_100x100_02`, `_75x150`, `_75x250`, `_I_100x50` | 2 to 73 each | Static boxes (shape from the sprite's frame, slightly shrunk). Depending on the type record they kill the mouse or bounce it, take hits (`_100x100_02` takes two, changing its picture after the first), and break into fragments |
| WallObj | `OBJ_OBSTACLE_WALL` | 47 | A static wall with no friction and high restitution (0.95): the mouse bounces off |
| Brick | `OBJ_SPECIAL_BRICK_01` | 9 | A fragile bouncy brick: the mouse bounces off and the brick breaks itself after a short squash animation |
| Fragment | created at run time | - | Debris from a destroyed obstacle: dynamic pieces that fade out after half a second. A mouse ignores them |
| TeslaCoil | `OBJ_SPECIAL_TESLA` | 2 | Two coils with a lightning beam between them. It charges and discharges at a rate from its type record; the beam kills the mouse (a shock death) only while it is discharging |
| WarpObj | `OBJ_SPECIAL_WARP`, `OBJ_SPECIAL_WARP_TYPE_B` | 39 and 2 | Warps pair up in creation order. A mouse entering one is parked, then sent out of its partner after the warp animation. If one warp of a pair is destroyed, its partner closes |
| Cannon | `OBJ_SPECIAL_CANNON_90` (`_120` also exists) | 11 | Loads a mouse that enters it, then swings between two angles. A tap on the cannon fires it; after six seconds it fires by itself. A fired mouse destroys what it hits, with a ripple effect on the screen |
| SpikeObj | `OBJ_SPECIAL_ROTATING_SPIKE_12`, `_1203`, `_1206` | 5, 3, 3 | A static block with one or two spikes (the suffix gives their clock positions). It turns 90 degrees, eased, each time a mouse bounces off a smooth side; a mouse that touches a spike dies, unless the block is in the middle of a turn |
| RailObj | `OBJ_SPECIAL_RAIL_BOUNCE`, `OBJ_SPECIAL_RAIL_DESTRUCT` | 12 and 13 | A thumb on a rail. The bounce thumb is a paddle the player drags along the rail; the destruct thumb moves back and forth on its own and kills the mouse |
| Fan | `OBJ_SPECIAL_FAN` | 13 | A force field: every update, objects inside its range and cone are pushed along the direction it faces |
| Magnet | `OBJ_SPECIAL_MAGNET_U` | 12 | A force field that pulls objects in its cone towards it |

A further class, `BombForPath`, is in the factory but no shipped level file uses it; it is **inferred** to be dead in the shipped
data. The visual details of each class (frames, animations, the cat's eyes, lightning) are in
[rendering and screen shapes](07-rendering-and-screen-shapes.md); sounds are in [sound](09-sound.md).

Some behaviours look like bugs and are the original's: an obstacle hit while rotated snaps its sprite back to rotation 0 after the
shake; the magnet's effect plays at double speed until the first object leaves it; the camera's distance clamp multiplies the wrong
terms (harmless on iPad, where only y moves). They are kept and listed in
[shipped behaviour kept](../fidelity/shipped-behaviour-kept.md).

## How the objects were verified

Each class was first specified from the binary (contracts and the cannon, warp and spike specifications in the analysis records,
kept outside this repository), then ported, then compared with the oracle on recorded inputs. Two development tools (not included
in this repository) show what the comparisons actually exercised.

**The mechanic matrix** (`mechanic_matrix.py`) derives the interaction cells from the 80 level files and the type table:
for each class and type name, the interactions it can take part in (hit, sensor, destroyed, two-hit damage, warp travel, warp pair
reset, cannon shot, force on the mouse, rail drag, Tesla shock, rolling timeout, mouse deaths per object type). A cell counts only
when an oracle run that the port matched IDENTICAL carries the port's mark for that interaction.

- **Proven:** 54 of 54 cells have at least one identical run (162 identical runs read). Examples: warp travel in 32 runs, cannon
  shots in 12, rail drags in 4, the Tesla shock in 1, the warp pair reset in 2.
- Not a cell: the pair reset of a type-B warp, because no shipped level has a cannon that could destroy one.
- The tool refuses marks for objects that are not in the level and treats a stale events file as an error; both were added after a
  review planted those faults.

**Winning runs.** A win reaches the scoring and late-level states, which an exercise input may not.

- **Proven:** 67 of 80 levels have a winning input, found by the port's solvers (straight swipes, a beam search, cannon taps, rail
  drags, swipe delays), recorded on the original and IDENTICAL.
- 13 levels have no compared win: ce10, ce13, ce15, kc03, kc06, kc18, lr20, sw03, sw08, sw12, sw14, sw16, sw20. The solvers found
  none, and the plan is to record hand-played wins with the development aim assist and replay them on the oracle (both kept
  outside this repository).
- The whole game has been played to the end on an Android phone in the port. Those plays were not recorded, so they do not count as
  compared wins.

**The method ledger** classifies all 626 game methods; its first full run found five gaps that no comparison had reached. Three
were real unported paths (the warp pair reset when a warp is destroyed, the closed warp's fade, the screen ripple after a cannon
shot) and were ported; two were reclassified. A claim like "all levels identical" had been read as "all mechanics verified" until
the project owner asked; the ledger and the matrix exist so that such a claim names the inputs and the mechanics they reached.

The shipped removal order (newest first) differs from the original's in some multi-removal ticks; in the runs where it differs,
debris and sometimes an obstacle it hits move differently, while the mouse, the cat and the cheese are unaffected. See
[the simulation core](04-simulation-core.md).

## See also

- [Testing and validation](../quality/testing-and-validation.md) for the full set of runs.
- [Touch input](06-touch-input.md) for the mouse, cannon and rail touch handlers.
- [Open questions](../technical/open-questions.md) for paths no run has reached (a mouse against a Tesla coil's body, a cannon
  into a warp).
