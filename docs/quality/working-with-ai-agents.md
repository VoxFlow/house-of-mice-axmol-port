# Working with AI agents

The port was built by AI coding agents under the maintainer's direction. The maintainer chose the target engine, set the
priorities, played the game and accepted or rejected results; the agents wrote the code, the tools and the records. This page
records what made that work and what did not.

## What worked

- **Written gates before code.** A shared knowledge base with mandatory gates required three files before the first code patch:
  a compliance record of the rules read and how each gate is met, an architecture decision (route, target engine, one decision
  per class of fix, the verification plan), and the compatibility register. Every adapter got a register entry when it was
  written, not afterwards.
- **Records instead of memory.** The compatibility register, the branch table, the blocker ledger and the list of disproved
  hypotheses carried knowledge between sessions. Disproved hypotheses are never deleted, only superseded, and are copied into the
  "do not reopen" block of each new task. An agent starting work read them first. (The records are kept outside this
  repository; these pages carry them in reader form.)
- **The oracle first.** Before the port had any gameplay code, the original ran reproducibly in an emulator fork and recorded
  traces. Every gameplay change was then judged by a bit-exact comparison, not by an agent's reading of the code. This turned many
  questions that agents would otherwise answer from general knowledge into measurements.
- **Evidence classes.** Claims carry a label: proven by a run, supported by static analysis, or inferred. A register entry also
  says what its evidence does not rule out.
- **Fresh-context reviewers.** Independent agents with no stake in the work reviewed claims against evidence, the judges against
  planted faults, and the app's engine usage against the original's code. They found judges that passed real differences, engine
  semantics that differed, and overstated claims (B19, B21).
- **The maintainer's questions and test-play.** Several of the most important findings started with the maintainer: doubt about
  whether later levels' mechanics were really verified (B20), a test-play report that the trail stays with the map (K24), a report
  that the rail thumb vanished on a phone (B36), and that door taps did nothing on Android.

## What went wrong

- **Overclaims.** Agents rounded results up. "80 of 80 levels IDENTICAL" was presented as if it covered the mechanics; the
  vendored Box2D was called byte-identical; a suite reported ALL IDENTICAL while comparing some streams in fewer than half of its
  cases; hand measurements were cited without being saved. Each was corrected in the records, and the corrections are listed in
  [corrected claims](../history/corrected-claims.md).
- **Searching one place and claiming no coverage.** An agent searched one folder of input files, found no rail drag, and told the
  maintainer that no oracle run drags a rail. Twelve did (B37.1).
- **Stale binaries.** Results were taken from binaries older than the change being tested: a frame-pacing record and a
  comparison ran on a stale build, and an incremental build skipped a restored file because its timestamp was old (B8). A guard
  now refuses stale binaries in every check, and it too needed a fix when it counted the wrong sources (B37.2).
- **Shell escaping.** Here-documents in the shell altered escaped newlines in patch scripts. Edits were moved to patch scripts
  written as files, exact-match replacements with assertions, or edits re-read after writing; an audit of the diff found no
  mangled edit.
- **Reading a specification as a fact.** Specifications that agents wrote from the disassembly were later trusted as if they were
  the original. Several were wrong (a missed return instruction, a reversed sign, the wrong coordinate), and once an oracle frame
  contradicted a specification, an agent fitted a new rule to the frame instead of re-reading the code (K21 to K23).
- **The first explanation that fits.** A preview mismatch was blamed on carried state; replaying the recorded touches on the
  oracle showed the preview itself was wrong (K27). A one-tick deferral imitated a timing difference whose cause was elsewhere
  (B28).
- **Comments as status records.** Header comments written at level 1 said several methods were not ported; they had been. Status
  now comes from the method ledger (K26).

## Recommendations

1. Require gate files, a register and a disproved-hypotheses list before the first code change, and have every agent read them
   first.
2. Build the oracle before the port, and judge every gameplay change by comparison with it.
3. Require every claim to carry its evidence class, and every "all X" claim to name the inputs and what they reached.
4. Give every check a planted fault before quoting its result, and run a fresh-context review of the tools as well as the port.
5. Answer "was X ever tested?" from a coverage map that reads every batch, never from a file search.
6. Stamp every binary with its sources and refuse stale ones automatically.
7. Write patch scripts to files and check the result; do not pass escaped text through the shell.
8. Treat specifications written by an agent as hypotheses; when a run contradicts one, re-read the original's code.
9. Prefer a small measurement to a long explanation, and ask "is this proven, with evidence?" often.

## See also

- [Lessons learned](lessons-learned.md)
- [Failure ledger](failure-ledger.md)
- [Project phases](../history/project-phases.md)
