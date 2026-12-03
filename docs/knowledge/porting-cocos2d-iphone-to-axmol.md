# Porting a cocos2d-iphone game to Axmol

Techniques from this port that apply to other iOS games built on cocos2d-iphone 1.x, especially those with Box2D and
CocosDenshion. They are ordered roughly as the work happens. Each names the evidence from this project; one project
is a small sample, so treat them as strong hints rather than rules.

Axmol is a maintained C++ descendant of cocos2d-x. It keeps cocos2d-iphone's model of nodes, actions, scheduler, tile maps, bitmap
fonts and sprite atlases, so game classes map closely, and C++ lets the original physics library be compiled unchanged. The
semantics differ in many small ways, listed below.

## Identify the engine and the build

1. **Fingerprint the engine; do not look for a version string.** Release builds of this game kept no `cocos2d v` string. Embedded
   source paths (`libs/cocos2d/CC*.m`, `CocosDenshion/*.m`, `libs/Box2D/...`) and class names prove the family. The version comes
   from features that appeared or disappeared between tags: an instance variable added in 1.0.0 and a method removed in 1.0.1 put
   HD 1.0.3 on 1.0.0 and iPhone 1.0.2 on the release-candidate line (**supported**). Keep the next tag as a negative control.
2. **The game's engine is its own revision.** Even with the right tag vendored, the game's linked copy can differ. Here
   `-[CCMotionStreak update:]` takes the node's own position, not its world position as every vendored source does, so the paw track
   lives in map space. Port every engine class the game depends on from the game's binary, and confirm with an oracle frame.
3. **Identify the build by hash, not by label.** File names and version numbers misled twice here: two differently named packages
   were one file, and the highest version (a Lite build) was not the most complete.
4. **Check the slice layout and encryption per build.** The HD executable was thin ARMv7, the iPhone builds fat ARMv6 and ARMv7.

## Separate a platform-free core

5. **Put gameplay in an engine-free library** with a headless runner that writes the oracle's trace format. The app only reads a
   snapshot of the game and turns input into the game's touch events. Every gameplay change can then be judged without a window,
   in parallel, and the app cannot change the simulation by accident.
6. **Keep the original's iteration orders.** Box2D lists are newest first; cocos2d children are ordered by z and then arrival. Never
   replace them with sorted or unordered containers.
7. **Watch pointer-keyed containers.** The original kept entities to remove in a `std::set<Entity*>`, so their removal order was
   heap-address order, and that order changes Box2D's proxy reuse and so the physics. The same port build gave two different results
   until the order was made deterministic. Run every comparison twice.
8. **Model process-wide state explicitly.** Function statics and the C library's random state outlive a level in the original
   process. Hand them from level to level in the app; give each test run a fresh copy, as the oracle starts a fresh process.

## Physics: Box2D copy fidelity

9. **Vendor the copy the game linked.** cocos2d-iphone bundled its own Box2D 2.1.2; the port vendors that copy with every file hashed.
10. **Then find what the game changed.** This game changed two constants: `b2_velocityThreshold` 0 (the contact solver compares with
    an immediate zero, so a literal-pool scan did not find it) and `b2_maxPolygonVertices` 12. Each was proven from the instructions
    and by traces that became identical only with the change. Record the deviations next to the hash list.
11. **Turn off the target engine's own physics.** Axmol's bundled Box2D 2.4 and Chipmunk clash with 2.1.2 symbols
    (`AX_ENABLE_PHYSICS=OFF`).
12. **Read body types from the init code.** The bomb's data says it has weight, but its init method makes it static; the oracle's
    angle staying at negative zero for 170 ticks was the clue.

## Float policy

13. **No contraction, no fast math.** ARMv7 VFP code multiplies and adds separately; compilers fuse by default on clang and ARM64.
    Build the core with `/fp:precise` or `-ffp-contract=off -fno-fast-math`, and keep a probe in the unit tests that fails if a
    toolchain fuses anyway.
14. **x86 Windows needs a different compiler for the core.** MSVC's x86 code keeps extended-precision intermediates on the x87 unit.
    Build the core with clang-cl (SSE, one rounding per operation) and link it into the MSVC app, or ship x64 only.
15. **Decide the math library once, on both sides.** iOS 4's ARM libm results are not available. The oracle and the port both compute
    float library functions in double and round once, which makes them agree bit for bit on every platform. Label it: this matches
    the oracle, not provably the iPad.
16. **Run the core's tests on each new device and toolchain first**, before any gameplay drifts.

## Randomness

17. **Use Apple's generators.** iOS `rand()` is Park-Miller (16807, Schrage's method) and `random()` the additive generator with 50
    shuffles, transcribed from Apple's Libc sources (identical across the versions read). An emulator's own generator is not Apple's.
18. **Make every draw at its original call site,** including draws whose result is only visual, or the stream shifts.
19. **Account for draws before gameplay.** This game seeds from the clock once at launch and the menus draw 40 to 45 values before a
    level starts; a comparison needs the state at the level's creation.

## Touch input

20. **Name the guarantees of the iOS touch stream and restore them in one adapter.** The game's handlers relied on them without
    checking. UIKit sends a move only when the location changed (one handler divides by the move's length; a zero-length move from
    Android made a rail's thumb NaN and vanish); positions are whole points on a non-retina iPad; this game's view is single-touch;
    an interrupted touch ends with a cancel. The port's adapter gives the game that stream on every platform, and the same adapter
    code runs in the stress tool.
21. **Converge into the original touch path.** Mouse and touch become the game's touch events; there is no second gameplay path.
22. **Expect platform-specific noise.** Android reports a resting finger's drift as moves; the original's sliding grids turn any move
    into a drag, so taps did nothing until the grids took moves only after a small touch slop.
23. **Recorded inputs share their platform's guarantees.** A handler compared bit-exact in every recorded run can still break on a
    device, because no recorded run ever varied those properties. Keep a map of receivers against stream properties.

## Assets

24. **Check every file's real format.** Xcode crushed 19 PNGs to CgBI (BGRA, premultiplied, raw deflate); decode them at build time.
    The `.caf` sound files are AIFF PCM; convert them losslessly. Atlas `.pvr.ccz` files are zlib-compressed PVR v2, RGBA8888 and
    premultiplied; convert to PNG with the alpha handled to match how the target engine loads it.
25. **Know cocos2d's implicit renames.** cocos2d 1.0 adds `-hd` to a bitmap font's page name at load; the shipped `-hd` font files
    name the page without it.
26. **Atlas rectangles are written without spaces** (`{{767,1921},{104,84}}`); a strict parser returns empty rectangles.

## Scene, layers and actions

27. **Match cocos2d 1.0's action semantics.** `CCFadeIn` and `CCFadeOut` set absolute opacity (255 x t); Axmol's fades start from the
    current opacity. cocos2d 1.0 moves are absolute (Axmol's stackable actions off), and its repeat-forever drops the leftover time.
28. **Match the action manager's order.** cocos2d 1.0 steps targets in insertion order and steps a target added during the pass in that
    pass; Axmol uses hash order. A small ordered manager fixed animation-start differences (the cat, the cheese) that the scene-graph trace had found.
29. **Start actions in the same pass.** An action started inside cocos2d 1.0's action pass takes its first step there; visuals started
    from game events need a zero-time step to match.
30. **Check layers and z-order against the original's scene, not by eye.** A layer of the game scene was missing, which lost the white
    flash at level start; the tile layers' order and several animation timings were found only by tracing the original's scene graph
    node by node. Whole-screenshot scores had ranked such differences as noise.
31. **Menus take touches before other layers.** `CCMenu` registers at priority -128 in cocos2d 1.0, before a grid at 0. A listener added
    once at init and removed when the scene exits is never re-added; add it on enter.

## Saves

32. **Keep the save format.** The original's `PlayData.dat` is an XML property list; the port writes the same keys and layout, so an
    original save loads. Do not trust an engine's property-list helpers with floats: Axmol's wrote six significant digits, and every
    saved time changed by one unit in the last place. Compare saved floats as bits.

## Android lifecycle

33. **Save where iOS would have.** The original saves on entering the background and on termination; Android may kill a paused app, so
    the port saves on background and quit, written atomically like `writeToFile:atomically:YES`.
34. **Cancel the touch in progress on focus loss,** as iOS sends `touchesCancelled`; otherwise a held drag or bomb stays down.
35. **Do not spin while in the background.** A stopped director still spun a core; the port lowers the frame interval instead.
36. **Refit the view on surface changes** (split screen, foldables), not only at start-up.
37. **Turn multi-touch off** where the original's view was single-touch.

## See also

- [Oracle A/B testing](oracle-ab-testing.md)
- [Fidelity rules](fidelity-rules.md)
- [Lessons learned](../quality/lessons-learned.md)
- [Platforms](../how-it-works/12-platforms.md)
