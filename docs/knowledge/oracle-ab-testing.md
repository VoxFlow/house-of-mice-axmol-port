# Testing a port against the original with an emulator oracle

When a game is rewritten by hand, the most reliable judge of whether it behaves like the original is the original itself. Here the
unmodified game binary runs in a patched iOS emulator that records what happens tick by tick; the port records the same things in
the same format, and a script compares the two exactly. This page describes the method in a form that other ports can reuse.
Formats and tools are in [oracle and traces](../technical/oracle-and-traces.md) and [verification tools](../technical/verification-tools.md).

## Method

1. **Run the original, unmodified.** The reference is the shipped binary, checked by hash before every run, not a reading of its code.
   Patch the emulator, never the game: after the second missing emulator API of the same kind, fork the emulator. Each emulator fix
   is either faithful to the platform's documented behaviour or stops loudly where it is not modelled, and each is registered,
   because it changes the reference.
2. **Make it deterministic.** Replace wall-clock time with a virtual clock at a constant frame period, replay touches from a script,
   and anchor gameplay inputs to the moment the level is created rather than to an absolute frame (level start moves with loading
   time). A 1/60 s clock in whole microseconds is not phase-free: the step alternated with the frame number, so runs that started a
   frame apart diverged. Fix the emulator's other hidden variables too: here directory listings came from a hash map in random order,
   and the guest's saved data survived between runs in a folder named after the bundle id.
3. **Prove determinism and sensitivity before trusting it.** Two runs whose level started on different frames were bit-identical over
   1,163 ticks. A planted one-bit fault in a trace was located at its exact tick, body and field; a one-pixel change of a swipe's end
   point diverged at the tick the bomb launched. A one-pixel translation of the whole swipe did not diverge, which is correct: the
   game uses the swipe's direction, not its position.
4. **Trace at the level the bugs live.** Per tick, before the scheduler step: every physics body's position, angle and velocities as raw
   float bits; mass, inertia and fixtures; every contact's manifold and solver impulses; every random draw with its call site; every
   sound call in order. Raw bits leave no tolerance to argue about.
5. **Write the same format from the port.** A headless runner of the port's engine-free core replays the same input file and writes
   the same lines. The judge reports the first diverging tick, body and field.
6. **Make every judge fail first.** Before a pass counts, plant faults that the judge must catch: a flipped bit, a missing or extra
   body line, a shorter run, a crashed run, sounds in a different order, no data at all. Several judges here passed real differences
   until an independent review planted them; fixing the judges then exposed two real port faults.
7. **Mutate the port.** Change one constant or operator at a time and require the comparisons to fail. A surviving mutant is either
   equivalent (show why) or marks code no recorded input exercises; search for an input that kills it, record that input on the
   oracle, and let the oracle decide.
8. **Search with the port, judge with the oracle.** The port is fast and scriptable, so it is a good simulator for finding winning
   inputs or inputs that reach a given interaction. Its candidates are proposals only; a candidate counts once its oracle recording
   is compared identical.
9. **Measure coverage three ways.** Which of the original's methods were reached (a census from the emulator's message sends, plus the
   methods it fetches for direct calls); which gameplay interactions an identical run went through (a mechanic matrix built from
   the level files); and which touch shapes each touch receiver was fed. A bit-exact run proves only the paths it exercised.
10. **Compare the shipped configuration, not only the harness.** The harness used the original's own heap order for one decision and
    matched in every run; the shipped order matched in 71 of 80. Both numbers are reported.
11. **Stamp the binary.** Each check names the binary it ran and refuses one older than its sources. Two checks once passed on a stale
    build.
12. **Keep the references.** The traces behind every claim are stored compressed in version control, with hashes, so a claim can be
    re-checked without the emulator.

## Beyond physics

The same oracle served the rest of the game: frame dumps paired with app captures of the same tick, a scene-graph trace that walks
the original's drawn scene node by node and is judged quad by quad, the guest's save file compared value by value, and a sound-call
log. The scene-graph trace found differences that screenshot scores had ranked as noise.

## What it cannot prove

- **Paths no input reached.** Every level is compared on one exercise input; 67 of 80 levels also have a compared win. Interactions,
  methods and touch shapes outside the recorded runs are covered by static reading, invariant checks or nothing, and are listed as
  such ([open questions](../technical/open-questions.md)).
- **Properties every recorded input shares.** All recordings came from one platform's touch stream, so its guarantees (moves only on a
  change, one finger, whole points) were constants no run varied. A handler that was bit-exact in every rail-drag run still broke on
  Android. Vary the stream deliberately.
- **The real device's arithmetic.** The emulator's math library and floating-point mode are not the iPad's. The port and the oracle
  were made to agree with each other; agreement with the device is corroborated, not proven.
- **What the emulator does not run.** It plays no video, draws text with a substitute font, filters textures differently and has no
  network, so movies, font metrics and online services are checked in the app alone.
- **Heap layout.** Where the original's behaviour depends on memory addresses, the oracle shows what one allocator did; it is not
  game logic and cannot be derived.
- **Calls the hook cannot see.** Methods reached only through `[super ...]` or through cached function pointers do not appear in the
  message-send census.
- **Perception.** Feel, pacing on real displays and audio as heard need a person and real hardware.

## See also

- [The oracle](../how-it-works/03-the-oracle.md)
- [Testing and validation](../quality/testing-and-validation.md)
- [Fidelity rules](fidelity-rules.md)
