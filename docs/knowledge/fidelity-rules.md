# Fidelity rules

The working rules of this port. They come from the project's compliance and architecture records (development records kept
outside this repository) and the shared knowledge-base gates those records cite. They are written to be reusable for other
preservation ports.

## Rules

1. **Fidelity first.** The original's code, data and runtime behaviour decide what the port does. A change is justified by what the
   original does, established from its machine code, its shipped data or a measurement of the original running, not by what seems
   reasonable. Decompiler output is a navigation aid; for signedness, widths, conversions, rounding, branch conditions and call
   order the instructions decide. Every constant is read from the binary, as bits for floats, never typed from decompiler text.
2. **The original running is the judge.** Each change is checked against the oracle, and the check must be shown to fail on a planted
   fault before its pass counts. A hand-written port is checked against the original's own code or runtime, never against the
   translator's understanding.
3. **Label evidence.** Every claim is **proven** (a run or comparison shows it), **supported** (static analysis or partial runs) or
   **inferred** (reasoning only), and a claim names the inputs it covers: "one exercise input per level, 21 of 80 winning", not "80
   levels proven". A cause that was tested and ruled out is recorded as falsified, with its evidence, and is not reopened without new
   contradicting evidence.
4. **Every difference is registered when it is written.** Each adapter, shim, policy or development switch gets an entry in the
   compatibility register with its call sites, scope, class, the evidence for the original behaviour, why data alone cannot reproduce
   it, its cost or "unmeasured", the alternatives tested, the acceptance test and how to reverse it. Changes to the reference emulator
   are registered too, because they change the reference.
5. **No tuning.** A difference is never closed by adjusting a value until the output matches. Its cause is found and the original
   mechanism is reproduced. No guessed delays, multipliers, clamps or null guards. A working route without a full derivation may stay
   only as a protected validated exception: registered, scoped, never generalised, with a retirement test (the float library policy is
   the one such exception).
6. **Build-time reconstruction before run-time shims.** Static data is loaded in its original format or converted once at build time
   (atlases, crushed PNGs, sounds). Run-time adapters are reserved for proven engine-semantic differences, genuinely dynamic original
   behaviour, and services that no longer exist.
7. **Adapters at the edges.** Platform differences are absorbed where the original met the platform: input converges into the
   original touch path (no second gameplay path), dead services fail at their boundary the way the original's own offline path does,
   storage keeps the original's file format. The gameplay core contains no platform code.
8. **Keep the original's orders and arithmetic.** Iteration orders of physics lists and scene children, the action manager's pass
   order, float operation order, no fused multiply-add, no fast math. Objective-C's nil messaging (a message to nil returns zero and does
   nothing) is to be reproduced as one explicit rule, not with scattered null checks.
9. **Original behaviour is kept, defects included.** Strange or benign shipped behaviour is reproduced; intent is not inferred from
   oddness. Paths the port has not ported stop with a stated reason; they are never approximated.
10. **Additions are separate, reversible and off the comparison path.** The blurred screen fill and the aim-path hint exist because the
    owner asked for them. They are labelled, can be switched off, and every comparison run used the source-faithful mode.
11. **Compare what ships.** A check runs the binary that will ship, or says which one it ran. The shipped configuration is compared as
    well as the harness, and its results are reported separately where they differ.
12. **The owner decides on acceptance.** Verification finds divergences; the owner's role is feel and acceptance, and decisions that
    trade fidelity for something else (the removal order, the screen fill, the hint) are theirs and are recorded as such.

## Gates

The project follows the shared knowledge base's universal gates. Each left a record in the development tree; those records are
kept outside this repository, and the reader form of each is linked where one exists:

| Gate | Requirement | Proof (development records) |
|---|---|---|
| U1 | Read the method before the first edit; list the gates and how each is met | The compliance record |
| U2 | Originals are immutable; one mutable working copy | The compliance record's artifact table; oracle runs copy the app and refuse any other binary hash |
| U3 | Decide per fix class: build-time reconstruction or run-time shim | The architecture decision |
| U4 | Register every shim, adapter and fallback when it is written | The compatibility register ([reader form](../technical/compatibility-register.md)) |
| U5 | No performance claim without a measured A/B on the same workload | Register entries with measured costs |
| U6 | Define the oracle for each change and show it can fail | Planted faults and mutants |
| U7 | Evidence labels on every claim | All records |
| U8 | Backups, rollback, idempotent tools | Version control; tools refuse to write to originals |
| U10 | Before any "done" claim, re-check every gate and run an independent review | The compliance record's audit and review sections |
| U12 | Keep a blocker ledger and a list of falsified hypotheses | The blocker ledger and the disproved-hypotheses list ([failure ledger](../quality/failure-ledger.md), [corrected claims](../history/corrected-claims.md)) |

There were no cocos2d-specific gates in the knowledge base when the project started, so the universal gates apply alone.

## See also

- [Compatibility register](../technical/compatibility-register.md)
- [Oracle A/B testing](oracle-ab-testing.md)
- [Shipped behaviour kept](../fidelity/shipped-behaviour-kept.md)
- [Where the port differs](../fidelity/divergences.md)
