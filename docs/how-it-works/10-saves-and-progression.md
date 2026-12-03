# 10. Saves and progression

The port keeps the player's progress in the same file, with the same contents, as the original: `PlayData.dat`. A save written by
the original loads in the port, and the port writes values the original would read back unchanged. Unlocks, cheese and scores
follow the original's rules.

The rules come from the original's `CDocument` class (specified in the in-game interface analysis record, kept outside this
repository); the port's version is `Source/Document.cpp`.

## What is saved

`PlayData.dat` is an XML property list (Apple's plist format, version 1.0, tab-indented):

- a `Version` key with the integer 901. A file with any other version is ignored as a whole;
- one dictionary per stage that has at least one cleared level, keyed by stage name (`livingroom`, `kitchen`, `sewer`, `cellar`);
- in each stage, one record per cleared level, keyed `"1"`, `"2"` and so on in level order, each with:
  - `Cheeses`: the best number of cheeses eaten (0 to 3),
  - `Score`: the three best scores, highest first,
  - `Elapsed`: the times of those three runs, as 32-bit floats.

Nothing else is stored. Stage totals are recomputed on load. The sound and music options are not saved (the original does not save
them either), and the port's aim-path hint setting is kept in Axmol's own user settings, never in `PlayData.dat`.

## Progression rules

- **Levels.** Records are only appended in order, so level *n* of a stage is playable when the stage has at least *n* records: every
  cleared level, plus the next one.
- **Stages.** A stage opens when every level of the previous stage has been cleared. The living room is always open.
- **Cheese.** Each level has three cheeses. The level select shows the best count per level and the stage's sum out of 60.
- **Score.** A clear scores 10,000, plus 60,000 per cheese, plus 1,000 per second under one minute (truncated), all in 32-bit float
  as the original computes it, so 10,000 to 250,000 per run. The time runs from the activation of the level's first mouse to the
  win, across all three mice.
- **Top three.** A new score enters the level's table only if it is strictly higher than an entry; a tie does not enter. The best
  cheese count is kept separately from which run holds which slot.
- **Totals.** "Area Total" on the level select is the sum of the stage's best scores; "Grand Total" on the main menu is the sum of
  the four.
- **The ending.** The Ending button in Extras is enabled when every stage has all its levels cleared. Clearing the last level of
  the last stage plays the ending movie and returns to the main menu.
- **First run.** When no save file exists, the first Play of that launch shows the intro movie. The flag lives only in memory.

## When it is saved

| Moment | Original | Port |
|---|---|---|
| A level is cleared | always, even without a new record | same |
| Next after a stage's last level | yes | no separate write; nothing has changed since the clear was saved (**inferred** to give the same file) |
| The app goes to the background | `applicationWillResignActive:` | PC: the window is minimised; Android: the app goes to the background |
| The app quits | `applicationWillTerminate:` | same |

The write is atomic, as the original's `writeToFile:atomically:YES`: the port writes a temporary file and renames it over the
save, so a crash during the write cannot leave a truncated file. The background and quit saves were missing at first; an
independent review found them because the intro movie replayed for a player who quit before clearing a level.

The file is kept in the platform's writable folder that Axmol provides for the app. On Android that is the app's private storage.
The Android release is signed with the port's published key, so a later build signed with the same key can update an installed
copy without losing the save (see [platforms](12-platforms.md)).

## Compatibility with the original's save

Axmol has plist helpers, but they cannot carry this file faithfully: they write reals with six significant digits and read them
back with limited precision, so every `Elapsed` value moved by one float step (3.40006 instead of 3.400059700012207). The port
writes and reads the plist itself: each float is written as the shortest text that reads back to the same double the original
writes, and read with a full-precision parser.

A development script (`save_check.py`, not included in this repository) compares two save files value by value, with floats as
bit patterns. Two plays were checked against the
oracle (see [the oracle](03-the-oracle.md)):

1. From an empty save, the app replayed an oracle input that clears living room levels 1 and 2 in place; its `PlayData.dat` was
   value-identical to the one the original wrote.
2. The same play started from the save the original wrote. The port read the original's values exactly and filed an equal score
   second, as the original does.

The check has a negative control: the build before the float fix fails it. **Proven** for these two plays.

Key order is not compared: the original writes an `NSDictionary`, whose order is a hash order, and no reader depends on it.

## Not covered

- Unlocks across stages, other stages' records and the unlock animation are implemented from the binary (**supported**) but have
  no save comparison with the oracle. The owner played the whole game to the end on Android, which exercised every unlock, but
  those plays were not recorded on the oracle.
- No save from a real iPad has been loaded; the original's saves came from the emulator.
- In the development build, a level opened with a test switch beyond the first unplayed level does not write a record, so a save
  cannot be corrupted that way. Neither the switch nor this path exists in the original or in this repository.

## See also

- [Menus, UI and movies](08-menus-ui-and-movies.md)
- [Time and frame pacing](11-time-and-frame-pacing.md)
- [Shipped behaviour kept](../fidelity/shipped-behaviour-kept.md)
- [Testing and validation](../quality/testing-and-validation.md)
