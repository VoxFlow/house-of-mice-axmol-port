# Open questions

What is not settled. Each item is either a part of the game the oracle comparisons have not reached, a property of the original
hardware the project could not measure, or planned verification that has not been built. None of them is a known difference in
normal play; the known differences are in the [compatibility register](compatibility-register.md).

The source is the project's branch table (a development record kept outside this repository), its open and deferred rows, and
the open items of the register. The tools named in the last column are development tools, also kept outside this repository.

## Gameplay coverage

| Question | Current state | What would close it |
|---|---|---|
| Do the 13 levels without a compared win play exactly like the original to the end? | 67 of 80 levels have a winning input recorded on the oracle and compared identical. No winning input was found for ce10, ce13, ce15, kc03, kc06, kc18, lr20, sw03, sw08, sw12, sw14, sw16 and sw20 by swipe search, beam search, cannon taps, rail drags or swipe delays. The owner has finished all 80 levels in the port on Android, but those plays were not recorded, so they are not a comparison. Every level is compared on one exercise input that does not win | Record a winning play of each level with the development aim assist, replay it on the oracle, compare it (`make_play_batch.py`, the recording script, `compare_all`) |
| Which touch shapes has each touch receiver never been compared on? | 75 of 126 receiver and stream-property cells have no identical oracle run, mostly the HUD, pause menu and result screen (only plain taps compared) and rare states (a receiver removed under a held touch, a level that ends while a touch is held). The stress replay sends most of these shapes and checks invariants, but an invariant is not the original's behaviour | Oracle runs that send those shapes (`make_shape_batch.py`), then `input_coverage.py` |
| Are the methods the coverage census left open reached on paths no run took? | The census row stays open. The method ledger has since given every method a status: `BombForPath` is unreachable (its object type is in no shipped level), `-[Lightning draw]` is ported and runs through a `[super draw]` call the coverage hook cannot see, and the warp pair methods are ported. These are static classifications. 14 ported methods have never been reached by an oracle run, mostly menu callbacks, `-[Entity decreaseHP]`, `-[Bomb ccTouchCancelled:withEvent:]` and the force-field cone callbacks | Oracle runs that reach each one, or a reasoned classification for each |
| Does the shipped removal order matter elsewhere? | Newest-first matches the oracle in 71 of 80 level runs; in 9 the debris differs (register P6). The owner chose to keep it | A model of the original allocator's reuse of freed memory; not pursued |
| Rare paths not exercised | A Tesla coil after the result-screen pause, a bomb against a coil box, cannon into warp, the warp's "broken" sprites (needs the pair reset path no run exercises), the mock-short ending of the cat's state machine | Inputs that reach them, recorded on the oracle |
| Camera position | A mutant that moves the camera survives: the camera is not in the trace | Add the camera to the trace, or an input that makes the difference reach the bodies |

## The original hardware

| Question | Current state | What would close it |
|---|---|---|
| Did iOS 4 run ARMv7 code with flush-to-zero set (Q2)? | Unknown. It affects only denormal numbers, and no trace has diverged on one | Check touchHLE's initial floating-point status register and Apple's documentation; only needed if a trace diverges on a denormal |
| What did Apple's iOS 4 libm return? | Both the oracle and the port compute float library functions in double and round once (register E1): they agree with each other, not provably with the iPad | Values computed by Apple's libm on a device or from its binary |
| What did the original do with network services reachable? | The oracle runs offline, so Game Center, Facebook, Flurry and the publisher's news fail as on an offline device. Paths that need a live service are untested; the services are inventoried by address only | Only needed if a level flow depends on them (deferred) |

## Builds and platforms

| Question | Current state | What would close it |
|---|---|---|
| Does the 64-bit Android build play as the 32-bit one does? | The core tests pass for both ABIs on a 64-bit tablet (Android 15, arm64-v8a: no fused multiply-add, same libm values), and the game installs there as arm64-v8a, starts and loads a save with every level cleared. armeabi-v7a is proven on a 32-bit phone (Android 13): the whole game played to the end | Play the game through on the tablet |
| Android hardware specifics | The single-touch setting (multi-touch off, as in the original) has not been tested with several fingers on a device; the screen-size refit (split screen, foldables) not tried on a device; the high refresh rate not requested | Device runs |
| Frame pacing on real displays | Measured with a software-paced loop at 75, 144 and 500 frames per second, not with real vsync or variable refresh; the 32-bit phone was checked by hand | Measurements on real displays |
| Does a save from a real device load? | The port reads and writes saves value-identical to the original's in the emulator; a save from an iPad was not tried | A real device save |
| The iPhone screen layout | The HD binary and Lite 1.0.4 contain the original's own iPhone layout branches; not ported (estimated about three rounds of work) | Port the layout as a source-faithful mode for 2:3 screens |
| Matching rebuild with the original toolchain | Deferred by the owner. The binary names Xcode 3.2.6's llvm-gcc 4.2 and the iOS 4.3 SDK; both are downloaded, but every compiler binary is 32-bit Intel and needs macOS 10.14 or older | A macOS 10.14 or older host, a Snow Leopard virtual machine, or a 64-bit rebuild of Apple's compiler source. It would verify reconstructed Objective-C per method, not the C++ port directly |

## Versions and records

| Question | Current state | What would close it |
|---|---|---|
| Does Lite 1.0.4 fix game code that HD 1.0.3 has? | Not started | Diff the methods of the roughly 70 game classes between the two builds |
| Is HD 1.0.3 the right baseline? | Supported, awaiting the owner's confirmation | The owner's confirmation |
| Exact cocos2d-iphone tag | Supported: HD 1.0.3 and Lite 1.0.4 are 1.0.0, iPhone 1.0.2 the rc line, from two class-layout discriminators per build | A function-by-function comparison |
| Screens not compared | The kitchen and sewer level-select backgrounds (same code as the compared cellar screen); fonts (the emulator draws a substitute face); movies (the emulator does not play video) | Oracle frames where possible; the rest stays checked in the app only |
| Smaller app-layer items | Whether the pause modal can forward a tap to a hidden result menu (a possible double Next), audio as heard, full-length video sync of the Credits cut, bitmap-font label widths, atlas alpha after the PNG conversion | Oracle frames or measurements of each |

## Planned verification not started

The verification plan (in the project's architecture decision, a development record kept outside this repository) has nine
layers. V2 (method coverage), V5 (whole-game traces), V6 (mutation
testing) and V8 (levels) are working. The rest have not been started:

| Layer | Plan |
|---|---|
| V1 constants | Every constant read from the binary by script into a generated header, re-checked by a second reader |
| V3 leaf functions | The original ARM functions run in a CPU emulator on random and boundary inputs, compared bit for bit with the port's |
| V4 physics | The original `b2World::Step` run on world states taken from levels, against the vendored Box2D |
| V7 two translations | A second, blind translation of functions the other layers cannot isolate, differences settled from the ARM |
| V9 visuals | Screenshots at fixed ticks compared per pixel with a tolerance map (partly covered today by screen pairs and the scene-graph trace) |

## See also

- [Compatibility register](compatibility-register.md)
- [Testing and validation](../quality/testing-and-validation.md)
- [Platforms](../how-it-works/12-platforms.md)
