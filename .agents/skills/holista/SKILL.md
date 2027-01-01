---
name: holista
description: Recover the inline helpers, accessors, and macros hidden inside Gruntz functions. Read one function at a time, mark where its statements drop below the abstraction level of the code around them (raw member arrays, container internals, repeated expressions, scoped blocks), restore the helper the original developers called, and apply it across every site. Use for helper-recovery passes over random functions, for hard walls that may be an open-coded helper, and whenever a function mixes domain operations with the internals of another class.
---

# holista — recover the helpers behind a function

Era developers wrote accessors, small inline helpers, and macros; MSVC 5 expanded
them. A reconstruction that transcribes the expanded body reads fine but can miss
the helper's own statement boundaries, local scopes, temporaries, and evaluation
order, which is often exactly what a stubborn wall is. Restoring the helper is
correct source whether or not a score moves; when enough helpers are restored,
hard functions start to close.

```diff
-            if (unit->m_inCombat != false && unit->IsAnimationAct("A")) {
-                b32 inCombat = unit->m_inCombat;
+            if (unit->IsInCombat() != false && unit->IsAnimationAct("A")) {
+                b32 inCombat = unit->IsInCombat();
```

The caller works with units; it should not read a grunt's member. The
helper is called twice, not cached: that is the original shape.

`AGENTS.md` governs (source rules, CUR/MAX/HIST, the fast loop). This skill is
the method. Treat the current reconstruction, its helper boundaries and
interfaces included, as a hypothesis. Plausibility guides the reconstruction;
retail bytes decide exactness, and exactness does not prove the original
spelling.

## 1. Pick a function

Sample, do not hand-pick: a random function reveals habits the worklist misses.

```sh
grep -v '^#' config/match_baseline.tsv | shuf -n 1
```

Any MAX is fair game: an exact function with an open-coded helper is still
wrong source, and its sites teach you the helper for the hard ones. Read the
whole function, its class header, and its callers and callees.

## 2. Read the abstraction levels

Read the whole operation from entry to exit before chasing one instruction:
which objects it touches, who owns them, what phases it runs through, how it
exits and cleans up. Then annotate each statement with the level it works at,
and look for statements below the level of their neighbours:

- **Another class's internals:** indexing a member array, walking a list's
  nodes, testing flag bits or enum ranges of an object the function does not
  own. The owner almost certainly had an accessor or predicate
  (`IsInCombat`, `GetDamage`, `GetAt`, `GetEasyMode`).
- **Repeated expressions:** the same field path or computation written twice
  instead of held in a local. An original helper call per use looks exactly
  like this; a transcriber would have cached it.
- **Scoped blocks:** a `{ ... }` block with its own locals in the middle of a
  function is the footprint of an inlined helper body (or a macro). Its
  locals' lifetimes, EH states, and stack homes come from that boundary.
- **Casts and conversions at a call site:** a conversion to an enum or a
  typed handle shows the helper's typed parameter.
- **Idioms:** clamp/min/max, range checks, bit packing, coordinate math,
  lookup-with-default. These were helpers or macros far more often than not.
- **Aggregate copies, construction and cleanup:** repeated member-by-member
  copies, initialization runs and teardown sequences can be an expanded
  constructor, assignment operator or destructor.

`gruntz walls abstractions --unit <unit>` classifies sub-100 rows by level;
its `call` and `textual` rows are leads for this pass, not proof.

## 3. Find the helper's evidence

A helper needs evidence, not taste:

- **Repetition:** `rg` the raw pattern across `src/` and `include/`. The same
  expression at several sites, especially in different classes, is the
  strongest signal. Count the sites.
- **Existing helpers:** check the owning class and its headers first; the
  helper may already exist unused, or exist for a sibling field.
- **Surviving source:** check `config/lithtech_lineage.tsv` and the source
  archive `monolith-sources.tar.zst` beside the evidence archive
  (`docs/oracles/README.md`, "Surviving source"; list it with
  `tar --zstd -tf`, extract single files) for the class or family; use the
  original name and signature when it survives.
- **Other builds:** a debug build calls every helper, and a sibling game or
  another Gruntz build may keep the helper out of line
  ([sibling-evidence](../sibling-evidence/SKILL.md)). An optimized build that
  shows no call does not prove the helper absent.
- **Retail shape:** a repeated load instead of a reused register, a reload
  after a call, or scope-shaped stack homes corroborate a call per use.

For each helper, state its purpose, receiver, parameters, return type,
ownership, and call sites. Name it for what it means in the owner's domain
and give it the typed signature the call sites imply. Keep one canonical body
and real calls. [helper-placement](../helper-placement/SKILL.md) decides
whether the body goes in the owning class's shared header (inline member, or
a macro where the family uses macros) or in a source file, and whether it is
declared `inline`.

## 4. Lifetimes belong to the helper

A short lifetime or a reused stack slot can come from an inlined helper's
parameter, local or returned temporary.

- Do not translate it into an artificial block in the caller, even when that
  block scores 100%. An explicit scope needs a source purpose: a loop body, a
  `case`, an object whose destructor must run there.
- Inspect value-returning wrappers, output-reference interfaces, constructors
  and operators across all their consumers before choosing the helper's
  shape.
- Preserve aliasing and returned-reference behaviour. A plausible wrapper
  does not authorize changing a proven virtual slot, calling convention or
  layout.

The `match` skill's "Recover lifetimes" section lists the controls to compile.

## 5. Apply everywhere and measure

1. Replace every site of the pattern, not just the sampled function.
2. `gruntz build` (the change spans units), then read the MAX report.
3. A function that was MAX = 100 must stay 100 after the rewrite. If it drops,
   the helper's shape is wrong somewhere (by value versus reference, const,
   parameter type, statement split, member versus free function); fix the
   shape rather than abandoning the helper, or leave that site unconverted
   and record it in `docs/todos/rule-exceptions.tsv`.
4. Sub-100 functions may dip on the first shape; compose further levers from
   the helper base before concluding (`AGENTS.md`, matching rules). Interface,
   helper and caller changes that express one explanation go in together;
   say which emitted difference the model predicts, and revisit an earlier
   negative result when the model around it has changed.
5. Judge by MAX. A CUR dip of an unchanged function whose MAX held is not a
   loss and is not reported.
6. Commit each helper as one focused commit: the helper and all its sites.

A helper that keeps every exact function exact is kept even if no score rises:
it is the original source layer. Do not invent helpers without repetition or
native evidence, and never add one only to move a score. Do not write mock
behaviour suites for a helper; native evidence and the compiler comparison
settle semantic questions.

## 6. Report

For each sampled function: what it mixed, which helper(s) were recovered (name,
owner, site count, placement and its evidence), MAX changes (new exacts, drops
you fixed or left), and any helper you suspected but could not justify.

## Pairing with a matching worker

For an established hard wall, two workers can split the job. The primary owns
integration, builds, retail comparisons, the ledger and adoption. A second
worker reads the source as a whole and writes candidate C++ in scratch space
under `build/`. Give it the target, the worktree, the classes and callers
involved, raw retail and debug evidence, and the remaining differences, with
facts kept apart from earlier interpretations. It returns a small set of
coherent candidates, what each explains, and a prediction that tells them
apart; the primary returns measured instruction, call, lifetime and CFG
differences. Delegate edits only with explicit file ownership; never race
source, headers, builds or the ledger. A missing function or a first sub-100
score is not a wall: use the `match` skill for those.

## Seen on VC6, unproven on VC5

Hypotheses to test with a compiled A/B, not facts about cl 5.0:

- An inline member call and its pasted body compiled to the same code in
  simple cases, so bytes could not tell them apart.
- A redundant guard before an inline helper that repeats the test left no
  trace.
- A `bool` local and a direct test compiled the same.
