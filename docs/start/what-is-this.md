# What this project is

This project rebuilds the 2011 iPad game House of Mice HD so that it runs on Windows PCs and current Android phones. It is a
preservation port: the levels, rules, physics, graphics and sounds are those of the original, and the port is checked against
the original game running in an emulator.

## The original game

House of Mice is a physics puzzle game for iOS. In each level the player launches a mouse with a swipe and guides it through a
house of obstacles to the cat, eating cheese on the way. Later levels add cannons, sliding rails, fans, magnets, warps and Tesla
coils. There are 80 levels in four stages: living room, kitchen, sewer and cellar.

The baseline is the iPad build, **House of Mice HD 1.0.3**. It is written in Objective-C on cocos2d-iphone 1.0.0 with its own copy
of the Box2D 2.1.2 physics library and CocosDenshion for sound. Two sibling builds were used for reference only: the iPhone build
1.0.2 (same 80 level files, byte for byte) and the Lite build 1.0.4 (18 levels).

The game's online services (score service, Game Center, Facebook posting, analytics, the publisher's news and cross-promotion)
no longer work. The port omits them or takes the original's own "not available" path; see
[where the port differs](../fidelity/divergences.md).

## What this port is

The port is a hand-written reimplementation in C++ on the Axmol engine 2.11.5, a maintained descendant of cocos2d-x that keeps
the cocos2d node, action and scheduler model.

- **Gameplay core.** `Port/HouseOfMice/core` holds the game rules, written class by class from the original ARMv7 binary, and the
  same Box2D 2.1.2 source the game used, including the two constants the game's copy changed. The core has no engine
  dependency and runs headless for testing.
- **App.** `Port/HouseOfMice/Source` is the Axmol front end: it draws the game, plays sound and video, runs the menus and turns
  mouse or touch input into the touches the core expects.
- **Data.** The original level files, maps, texture atlases and fonts are loaded in their original formats. Formats Axmol cannot
  read (compressed PVR atlases, Xcode-crushed PNGs, CAF audio) are converted losslessly at build time by
  `Tools/prepare_assets.py`.
- **Platforms.** Windows x64, Android armeabi-v7a and arm64-v8a.

## How it is checked

The original game runs unmodified in a locally patched copy of the touchHLE emulator, called the **oracle**. The oracle replays
scripted touches on a virtual clock and writes a per-tick record of every physics body, contact, random-number draw and sound
call. The port's core writes the same record for the same input, and the two are compared bit for bit.

On the current build every recorded comparison is **IDENTICAL**: one exercise input for each of the 80 levels (Windows x64
build) and a 28-case suite of targeted runs (rails, cannons, warps, Tesla coils, edge cases). Menus, the in-game
interface and screens are compared with the oracle's frame dumps and scene-graph traces. These comparisons prove the
behaviour they exercise, not every path through every level; [testing and validation](../quality/testing-and-validation.md)
gives the scope. The oracle and the comparison tools were development instruments and are kept outside this repository; the
core's unit tests are included.

The maintainer played the whole game to the end on a 32-bit phone (Android 13, armeabi-v7a) without a visible fault.

## What it is not

- **Not a remake or remaster.** The 768x1024 canvas, artwork, animation and rules are the original's. Additions are few, listed
  in the [compatibility register](../technical/compatibility-register.md), and either switchable or confined to the screen area
  outside the original canvas.
- **Not the original program.** The repository includes the original's assets, which the build converts, but not its
  executable: every rule of the game is the port's own C++.
- **Not affiliated with the rights holders.** See the [disclaimer](disclaimer.md).

## Where to go next

- [Download and run](download-and-run.md)
- [Controls](controls.md)
- [How it works: overview](../how-it-works/01-overview.md)
- [Where the port differs](../fidelity/divergences.md)
