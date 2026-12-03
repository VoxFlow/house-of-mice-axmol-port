# Data sources and provenance

Where every rule, value and asset in the port comes from. The game's behaviour is read from the shipped game itself, measured on the
shipped game running in the emulator, or taken from the engine source code the game was built on. Test-play reports from the
owner pointed at problems; each was then checked against the oracle or the binary before anything changed. This repository
holds the HD 1.0.3 assets (`Original/HD_1.0.3`, without the executable), the hashes of all three builds
(`ORIGINAL_MANIFEST.sha256`) and the data generated from them for the core; the specifications read from them and the traces recorded from them are kept outside it, in the development records.

| Source | What it provided | Evidence class |
|---|---|---|
| The shipped HD 1.0.3 package | All code (as ARMv7 machine code), levels, maps, atlases, fonts, sounds, videos | Proven (by hash) |
| Static reading of the HD 1.0.3 binary | The source contracts, the specifications, the method ledger, every constant in the core | Proven or supported, per contract |
| The original running in the oracle | Behaviour tick by tick: bodies, contacts, random draws, sounds, scene graph, frames, saves | Proven for the recorded inputs |
| Engine and library sources | cocos2d-iphone 1.0.0, Box2D 2.1.2, Apple Libc random functions, Core Foundation URL escaping | Supported, until checked against the game's own copy |
| Sibling builds (iPhone 1.0.2, Lite 1.0.4) | Cross-checks of level data and engine version; the phone layout and the endless-mode question | Proven for what was compared |

## The original package and its builds

Three builds of House of Mice were available. HD 1.0.3 is the baseline.

| Build | Package SHA-256 | Role |
|---|---|---|
| HD (iPad) 1.0.3, `HouseOfMiceiPad.app` | `B9F0141E...14FF1E0` | Baseline: all 80 levels, the highest-resolution atlases and videos, a newer engine revision than 1.0.2 |
| iPhone 1.0.2 | `BDB79662...E1A6DFD` | Sibling: the phone layout, and the `Layer_GameEndless` and `VRope` classes that exist only there |
| Lite 1.0.4 | `110E24E2...612F366` | The newest code but 18 levels; a reference for later code changes only |

Findings that shaped the choice (**proven**): the 80 `.lvl` files are byte-identical between 1.0.2 and 1.0.3, and Lite's 18 are a
subset with identical bytes; two differently named iPhone packages are the same file; the newest version number is not the most
complete build. The HD executable is a thin ARMv7 Mach-O (not fat like the iPhone builds), not encrypted, with Objective-C method
names intact. Its SHA-256, `6119fa0b...fc5a3a7b4`, is the identity every oracle run checks before it starts.

The extracted bundles live in `Original/`; only the HD 1.0.3 assets are in this repository. `ORIGINAL_MANIFEST.sha256` pins all 710 extracted files (280 in
HD 1.0.3, 236 in iPhone 1.0.2, 194 in Lite 1.0.4); the originals are never modified.

An asset census (a development script, not included in this repository) classified every file by its real format: four `.pvr.ccz` atlases (zlib-compressed
PVR v2, RGBA8888, premultiplied), 83 PNG files of which 19 are Xcode-crushed CgBI, 45 `.caf` files that are really AIFF PCM, two MP3
music tracks, two MP4 videos, `.tmx` maps and `.fnt` bitmap fonts. How these are converted: [porting cocos2d-iphone to
Axmol](../knowledge/porting-cocos2d-iphone-to-axmol.md).

## Disassembly databases (not shipped)

The HD 1.0.3 executable was loaded into IDA 9.4 (idalib), auto-analysis only. The database was never modified: no renames,
comments, types or patches. A hash record kept with the databases holds the input hash and the database hash after its first
save; reuse is refused if the input hash changes. An iPhone 1.0.2 database was used to answer whether the endless mode is
reachable. The databases, their hash record and the thin binaries are not in this repository.

Most reading was done with a small development script (`thumbdis.py`), a compact Thumb-2 disassembler that names selectors, classes, instance variables
and strings. Constants are taken from the printed bits, never from decompiler text.

## Source contracts and specifications

The analysis records (kept outside this repository) hold what static reading established:

- A contract registry: 48 contracts (C001 to C048), each naming the binary location it was read from, what the original
  does, an evidence label with its scope (for example "proven for level 1 timing"), and which contracts and port code depend on it.
  Entries are superseded, never deleted. Five open questions (Q1, Q3 to Q6) are listed with their answers or state.
- Specifications for the cannon, the in-game UI and save rules, the menus, the rotating spike, the tutorial guides, the visual layer
  (node trees, animations, camera), the warp, and the sound and music map. Each was written from the disassembly of the ARMv7
  slice, with float literals given as bits and cocos2d semantics taken from the vendored cocos2d-iphone 1.0.0 source.

The specifications are static readings. Where the oracle contradicted one, the specification was corrected and the false reading
recorded: the main-menu march order, the stage-title fade, the tutorial's wall filter, and the paw track's coordinate space were
all first read wrongly (see [corrected claims](../history/corrected-claims.md)). The rule since then: when an oracle observation
contradicts a specification, re-read the instructions before fitting a new rule.

Generated data in the core comes from the original, never typed by hand: the entity type table (`core/generated/ref_table.inc`) from
a dump of the records the running original builds, and the sprite sizes (`sprite_sizes.inc`) from the shipped HD atlases, each with
the hash of its source.

## The method ledger

The method ledger (a development script and its classification file, not included in this repository) lists every Objective-C
method the HD 1.0.3 binary defines for the game's own classes: **626
methods**. Each row shows the port code that cites the method (by address or name), the oracle runs that reached it, and a status.
Counts are derived from the rows, not typed.

| Status | Methods | Meaning |
|---|---|---|
| CITED | 219 | Port code cites the method's address or name |
| IMPLEMENTED | 155 | Ported, with a file, line and keyword that the ledger re-checks on every run |
| TRIVIAL | 160 | Accessors, empty bodies and similar |
| ENGINE | 49 | Behaviour that belongs to the engine layer |
| UNREACHABLE | 29 | No caller in the binary, or used only by an object type no shipped level contains |
| OUT_OF_SCOPE | 14 | Dead online services and similar |
| GAP | 0 | Classified as not ported |
| UNCLASSIFIED | 0 | Needs a decision |

Decisions that are not citations are kept in the classification file. "Exercised" in the ledger means an
oracle run sent the method or fetched it for a direct call; it shows the method was reached, not that every branch ran.

## Oracle recordings

Every recorded oracle run is described by its input script, its save and a line in a batch list. The traces the judges use as
references are stored compressed in the development repository (208 traces, with a manifest of raw sizes and SHA-256), so each
result can be re-checked without re-recording. None of these is included in this repository. The latest full comparison was 405 batch runs plus 28 suite cases, all
identical. What the runs cover, and what they do not, is set out in [testing and validation](../quality/testing-and-validation.md)
and [open questions](open-questions.md). Formats: [oracle and traces](oracle-and-traces.md).

## Third-party code and tools

The development tree pins every third-party download by tag or commit and download hash in a vendor manifest; items are never
updated in place. Only Axmol is needed to build this repository (see
[building from source](../release/building-from-source.md)); the others were references or oracle dependencies.

| Item | Pin | Role |
|---|---|---|
| Axmol | v2.11.5 (`6c0dce6d...`) | Target engine |
| cocos2d-iphone 1.0.0 | commit `135b525336` | Reference: the engine line of HD 1.0.3 and Lite 1.0.4 (supported) |
| cocos2d-iphone 1.0.0-rc3 | commit `c3c3e4ca13` | Reference: the engine of iPhone 1.0.2 (supported) |
| cocos2d-iphone 1.0.1 | commit `91cce57730` | Negative control for the version test |
| Box2D 2.1.2 | commit `b2f45a8b60` | Upstream baseline; the game used cocos2d 1.0.0's bundled copy, which the port vendors |
| touchHLE v0.3.0 (release binary) | v0.3.0 | First oracle attempt; stops at a missing API |
| touchHLE source | trunk `ca1de89c...` with submodules | Base of the local oracle fork (MPL-2.0; never submitted upstream) |
| Boost headers | 1.81.0 | touchHLE build dependency |
| Xcode 3.2.6 with the iOS 4.3 SDK | download hash in the manifest | The toolchain named in the binary; for a matching-rebuild experiment (deferred) |

Read for reference but not vendored: Apple Libc's `rand.c` and `random.c` (three versions, identical), its build files, and Core
Foundation's `CFURL.c`; algorithms transcribed from them are BSD or Apache licensed. Not downloaded, by decision: an emulator core of
unknown origin with no source or licence, which could not be instrumented as an oracle.

The vendored Box2D in the port (`Port/HouseOfMice/third_party/Box2D_2_1_2`) is cocos2d-iphone 1.0.0's copy with its 72 files hashed,
plus the two constants the game's own copy changed, each proven from the binary and by bit-identical traces.

## See also

- [The original game](../how-it-works/02-the-original-game.md)
- [Oracle and traces](oracle-and-traces.md)
- [Credits](../start/credits.md)
