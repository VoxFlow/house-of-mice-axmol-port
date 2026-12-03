# Lessons learned

Reusable lessons from the project's blocker ledger. Each comes from a failure recorded in the
[failure ledger](failure-ledger.md); the ID in brackets points to it. Most apply to any port of an old mobile game that is judged
against the original running in an emulator.

## Evidence

1. **An unchanged value in the original is evidence of code that freezes it.** The bomb's angle stayed -0 for 170 ticks in the
   oracle while the port's changed at once. A signed zero that never changes means the body is never integrated. Compare the sign
   of zero and untouched fields first, and list every caller of the calls that change a body's type or activity (B9).
2. **The game's copy of a library is its own revision.** Games bundle their own Box2D and cocos2d and may change them. A constant
   can be an instruction operand rather than a data constant, so a scan of the binary's constants does not prove a stock copy.
   Compare the logic of every vendored function on the hot path (B14, K15, K24).
3. **When all inputs to a step match and the output does not, replay that one step in isolation.** A one-body island that a short
   program can reproduce settles in minutes what a dozen whole-level experiments did not (B14).
4. **Replay the original's formula on the original's inputs first.** If the replay disagrees with the original, a caller or a
   reset is missing. Read every caller of each field the formula writes (B32).
5. **A timing rule with an exception is a cause not yet found.** Deferring a visual by a tick matched the measurement but hid the
   real cause, a stop call at the start of a callback (B28).
6. **Log the event you reason about.** Inferring event order from state dumps misread which body vanished; an event log settled
   it (B11).

## Verification

7. **A check must be shown to fail.** Keep a planted fault for every field a judge claims to compare, include a crashing mutant,
   and require a completeness marker and the runner's exit code (B10, B19).
8. **A search tool must use the judge's comparison and the judge's run conditions.** Otherwise it reports kills the judge never
   sees (B18).
9. **"All X verified" must name the inputs and what they reached.** Build the method ledger and the per-mechanic matrix before the
   first "all levels" claim. A planned verification layer that was not built is a gap, not background (B20).
10. **A comparison proves a handler on the streams it was fed.** List the source platform's input guarantees at the start of the
    port, give each a check, keep a receiver by stream-property map, and stress the shapes no run covers (B36, B37).
11. **Look for invalid numbers at run time.** NaN propagates silently and a sprite at NaN is simply not drawn. A read-only scan of
    the game state after every tick, failing in the harnesses and logging in the app, should be added when the core first runs
    (B36).
12. **Claims of no coverage come from the coverage map, not a folder search.** Search every batch list before saying something
    was never compared (B37.1).
13. **For every way the product runs, name the check that runs it.** Play mode, real input, window events and platform maths each
    needed their own check; scripted comparisons did not reach them (B33).

## Platform and engine

14. **An input adapter keeps the source platform's event guarantees, not just its coordinates.** No duplicate moves, ordered
    phases, one finger, cancels on interruption (B36).
15. **Engine names are not engine semantics.** Check every engine call the app layer makes against the original engine's
    implementation: Axmol's moves, fades, loops, action order and plist helpers all differed from cocos2d 1.0 (B17, B21, B27).
16. **State a node changes for a render pass must be restored after the renderer runs**, not after the visit, because render
    commands are deferred (B34).
17. **A replay-based predictor needs a restart point at every in-place reset.** An empty world's leftover state is small and can
    be listed; a live world cannot be copied (B35).
18. **Inspect the files you copy from an iOS bundle.** Xcode-crushed PNGs, implicit "-hd" font pages, `.caf` files that are AIFF
    and rectangle strings without spaces all broke loaders (B2, B15, K4).
19. **An emulator or port must not leak host container order into lists the game sees.** Directory listings, object sets and
    action targets all changed order between runs (B3, B13, B27).

## Process

20. **When an emulator crashes in game code, read the crash address and stack before forming a hypothesis** (B4).
21. **When a divergence starts at an input event, first check when each side received the event** (B16).
22. **Check the harness before the game when a fault appears only in scripted runs** (B30).
23. **Open an input file before trusting a pass.** A harness should report how many input lines it used and fail at zero; one
    full pass ran with no shots because a folder held report files with the same names as inputs (B35.2).
24. **A stamp lists what a binary is built from, not a folder,** and every check refuses a binary older than its sources
    (B37.2).
25. **Configure output encoding in code** in every script that prints strings from a binary (T1, T4).

## See also

- [Failure ledger](failure-ledger.md)
- [Working with AI agents](working-with-ai-agents.md)
- [Oracle A/B testing](../knowledge/oracle-ab-testing.md)
