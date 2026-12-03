# Glossary

| Term | Meaning |
|---|---|
| **Original** | The shipped iPad game, House of Mice HD 1.0.3 (thin ARMv7 executable, 80 levels). The iPhone 1.0.2 and Lite 1.0.4 builds are called siblings and were used for reference only. |
| **Port** | This project: the reimplementation of the original in C++ on Axmol 2.11.5 for Windows and Android. |
| **Core** | `Port/HouseOfMice/core`: the platform-free gameplay code (game rules, the game's Box2D 2.1.2, Apple's random-number generator, float policy). It has no engine dependency and runs headless. |
| **App** | `Port/HouseOfMice/Source`: the Axmol front end that draws the core's state, plays sound and video, runs the menus and turns input into touches. |
| **Adapter** | Port code that bridges a platform difference without changing game logic, for example save storage, frame pacing or the screen shape. Every adapter has a row in the compatibility register. |
| **Input adapter** | The adapter that turns mouse and touch-screen input into the touch stream the original expected: one finger, whole iPad points, no move to the same point, and a cancel when the window or app is interrupted (`core/include/hom/touch_adapter.h`, register P1). |
| **Axmol** | A maintained C++ game engine descended from cocos2d-x. It keeps the node, action and scheduler model of cocos2d-iphone, which the original used. |
| **cocos2d-iphone** | The Objective-C 2D engine the original was built on (the 1.0.0 line). |
| **Box2D** | The physics library. The original uses its own copy of 2.1.2 with two changed constants; the port uses the same source with the same changes. |
| **touchHLE** | An open-source emulator that runs early iOS apps on a PC. The project uses a locally patched copy as the oracle. |
| **Oracle** | The unmodified original running in the patched touchHLE with a virtual clock and scripted touches. It is the reference every gameplay change is judged against. |
| **Trace** | The per-tick record written by the oracle and, in the same format, by the port: every physics body as raw float bits, contact solver lines, random-number draws and sound calls. |
| **Tick** | One step of the original's scheduler: 60 per second. Physics, game logic and animations advance by ticks. |
| **Comparison** | Running the same input in the oracle and in the port and comparing the traces bit for bit. The result is **IDENTICAL** or **DIVERGED** (with the first diverging tick, body and field); a run that did not finish is never a pass. |
| **Harness order and product order** | The order in which the original removes several objects in one tick depends on its memory allocator. Comparisons take that order from the oracle (harness order); the shipped game uses newest-created first (product order), which matched the original in 71 of 80 recorded level runs (register P6). |
| **Scripted run** | A run of the development build driven by test switches: one tick per frame, no smoothing, letterbox. Used for comparisons and captures; not included in this repository. |
| **Play mode** | Normal play: 60 ticks per second of real time at any display rate, drawn between ticks (register P8). |
| **Scene-graph trace** | A tick-by-tick list of what is drawn (nodes, positions, opacity), written by the oracle and the port and compared to find visual differences. |
| **Planted fault** | A deliberate error put into a trace or the port to prove a check can fail. A check counts only after it has failed on one. |
| **Mutant** | An automatic small change to the port (a flipped sign, a swapped operand, a dropped call) that the comparisons must catch. A surviving mutant marks a blind spot. |
| **Method ledger** | The list of all 626 game methods in the original binary, each classified (implemented, cited, trivial, engine, unreachable or out of scope) and checked by script. |
| **Compatibility register** | The development record of every place the port differs from the original or adds something, with reason, evidence, toggle and status. The record is kept outside this repository; its reader form is [the register](../technical/compatibility-register.md). |
| **Blocker ledger** | The development record of every problem that cost real time, with its wrong assumption, root cause and fix. Kept outside this repository; see the [failure ledger](../quality/failure-ledger.md). |
| **Branch table** | The development record of every open question or line of work with its status (open, closed, deferred, falsified) and evidence. Kept outside this repository; see [open questions](../technical/open-questions.md). |
| **Letterbox and blurred fill** | Two ways to fill a screen that is not 3:4. Letterbox shows black bars; blurred fill (the default) shows a blurred, darkened copy of the canvas. The canvas itself is the same in both. |
| **Aim-path hint** | An optional player aid added by the port: it draws where the mouse would go if released now. Off by default (register A5). |
| **Aim assist** | A development aid for recording winning plays to replay on the oracle (register A3). Not a player feature and not included in this repository. |
| **Rebase** | The state an empty physics world keeps between levels (allocator pools, random state), captured at each level load so the aim-path hint can restart its replay there. |
