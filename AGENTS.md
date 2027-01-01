# Gruntz decompilation

Reconstruct the original C++ of **Gruntz** so MSVC 5.0 SP3 (`/O2 /MT`) emits
COFF matching retail `GRUNTZ.EXE`. Correct structure (classes, types, ownership,
storage, control flow, calling conventions, referents) outranks any score.

## Environment

- Work inside `nix develop`. Builds are per worktree; the directory a command
  is typed in selects it (`docs/tooling/worktrees.md`).
- Never run or launch the game. Never use the Ghidra decompiler on
  `GRUNTZ.EXE`; read assembly, xrefs, RTTI, vtables, data, and relocations.
- `CLAUDE.md` is a symlink to this file; skills live in `.agents/skills/`
  (`.claude/skills` links there): `match`, `wall-identifier`, `holista`,
  `helper-placement`, `sibling-evidence`, `era-review`, `lane-integration`,
  `ripple`. Edit the canonical file only.

## Branches

- `config/branches.toml` names three roles: decomp (this tree) -> source
  (generated, never edited by hand) -> monolith (all port work; paused).
- Start a change on the role that owns it. `gruntz ripple` carries it
  downstream (`ripple` skill, `docs/tooling/ripple.md`); it pushes nothing
  unless the owner asks.

## Objective and scores

- Every function has three scores in `config/match_baseline.tsv`, always
  `CUR <= MAX <= HIST`:
  * CUR (`cur_pct`): the score at the latest bank.
  * MAX (`best_pct`): the best score of the function's current source hash.
    It only rises while that source is unchanged; editing the function resets
    it to the new CUR.
  * HIST (`hist_pct`): the all-time peak across every source revision; it
    never resets.
- The goal is MAX = 100 for every function. `HIST > MAX` means an earlier
  source matched better: a lost match to recover from Git history.
- A CUR dip with MAX held (TU-wide codegen perturbation of an unchanged
  function) is not a regression. Overall fuzzy and exact counts are
  navigation only.
- Raw instructions, constants, and ordered relocations decide correctness.
  Objdiff scores relocation targets strictly.

## Workflow

1. Pick work from `gruntz walls inventory --todo --limit N` (ascending HIST:
   never-matched functions first) or from the `HIST > MAX` rows (lost
   matches). Check `gruntz walls priors <rva>` for an existing verdict.
2. Run `gruntz walls diagnose <rva> --asm` and `gruntz walls semdiff <rva>`.
   Check referents first, then calls and inlining, control flow, and finally
   registers and scheduling. Use `diagnose <rva> --source` to locate the first
   difference in the candidate and `gruntz walls diff <rva>` to see the whole
   function on both sides. A branch displacement can reflect a later edit.
3. Reconstruct with the `match` skill and classify plateaus with
   `wall-identifier`. Use surviving sources, debug information, related
   builds, callers and sibling functions to predict a specific change before
   recompiling.
   Do not run permutation searches or vary declarations to steer codegen.
4. Iterate with `gruntz match <unit|source>`: it compiles, labels, delinks,
   and compares only that TU (a few seconds), even after a header edit other
   TUs include, and prints the functions below 100 now, the ones whose score
   moved in this run, and the MAX changes. A dip of an unedited function keeps
   its MAX and needs no action. An edit that keeps CUR but lowers MAX through
   the new source hash is a `reset`: run once with `--record` on the source
   you commit to file it in `docs/todos/syntactic-recovery.tsv`; do not chase
   it while matching. Renames, comments and layout do not change a function's
   source hash. `--try FILE` scores another source without touching the tree.
   Run
   `gruntz build` (every TU, no gates) when the change spans units.
5. Gates run only when preparing a merge: `gruntz build verify` (MAX gate plus
   the fast and normal tiers).
6. Mark a complete body whose residue is bounded by evidence `@early-stop`.

Matching rules that are easy to get wrong:

- Levers are disposable A/B experiments. Never keep probes, unused
  declarations, fake locals, volatile carriers, or distorted source.
- A score dip is not a rejection: if a change moves codegen toward retail's
  shape, keep it and compose the next lever on top. The MAX gate governs only
  what is committed.
- An inline function or macro is a likelier original spelling than a
  hand-expanded body; prefer it as the base unless evidence overrules it.
- Surviving Monolith source is presumptively authentic. Adoption decisions
  live only in `config/lithtech_lineage.tsv` (`gruntz lineage`). For a library
  with surviving source, compile the original file as its own unit first and
  adapt only what the bytes contradict. A file taken word for word is listed
  in `config/cleanliness/verbatim-sources.tsv`; there the original spelling
  outranks our style rules.
- Other builds are evidence, never targets: six more Gruntz builds, Claw, Get
  Medieval, debug builds and Monolith's compiled libraries
  (`docs/oracles/README.md`, `gruntz sibling`, the `sibling-evidence` skill).
  One source has to give every build's version of a function.
- A drop that comes from compiler state never blocks a correct change. When a
  rename, declaration, header or file split in front of a function lowers it
  while its own statements stay evidence-backed, keep the source, do not hunt
  a spelling, and list it in `docs/todos/state-drops.tsv` if its MAX fell.
- Verify matches in the intended translation unit. If the evidence runs out,
  record what still differs and move to another function.
- A 100% match is a match: keep it even if its source breaks a project rule.
  Admit a gate violation through that gate's allow entry, and record the
  function, the rule, and the deviation in `docs/todos/rule-exceptions.tsv`
  (schema in `docs/todos/README.md`). A rule-breaking spelling that retail's
  bytes require below 100% is recorded there too.

## Tests

- Matching and modeling work runs no test suites; compare is the
  verification, and the MAX gate runs at merge preparation.
- Tooling changes run only the touched package's `test_*.py`
  (`python3 -m unittest gruntz.<pkg>.test_<name>` from `scripts/`) and
  `gruntz verify selftest -k <gate>` for a changed gate.
- Do not add tests that re-check a function's bytes against retail.

## Source rules

- One class, one definition, in a shared header. No `.cpp`-local classes,
  layout views, or placeholder shells.
- Each function and global lives in its evidence-backed owner TU/header. No
  scattered `extern`s; no macro aliases onto hex names.
- Access goes through typed members. No raw offset casts, offset macros,
  casts of `this`, or C-style casts; use named casts only at real boundaries.
- Unclear identity: chase callers, storage, callees, mangling, vptr stores,
  RTTI, and offsets; else leave `@identity-TODO`. Never fabricate.
- Proven names win word for word: RTTI, strings the binaries quote, surviving
  source, Monolith's libraries, the level editors. A name that several
  independent clues point at is adopted and recorded as inferred. Our own
  names are semantic: no address-derived names, compiler ordinals, or
  `local_10`-style names.
- Every `.cpp` includes its project's prelude first, as Monolith's sources
  include their `stdafx.h`: `<StdAfx.h>` (MFC with its release inline
  default), or the project's own `<Project/StdAfx.h>` where retail shows the
  project had another one. A project whose units are compiled from a
  precompiled header names it in `config/units.toml` (`[pch]`), and a header
  stands in that prelude only on retail evidence. Headers never include a
  prelude and rely on the including `.cpp`; no other file includes
  `<afx*.h>` or `<windows.h>` directly, and SDK declarations are never
  hand-rolled.
- Use typed enums for proven numeric domains; retyping a parameter changes
  mangling.
- Prove aggregates (`RECT`/`CRect`, `Coord`/`POINT`) from whole-object use; do
  not split one object into overlapping globals.
- Vtables come mechanically from `gruntz sema class <Class>`: inherited slots
  are not redeclared, overrides use `OVERRIDE`, new slots are `virtual`. Never
  pad with dummy virtuals.
- No fake code, storage, labels, aliases, or padding to improve a score or
  final layout.

## Labels and data

- Address labels are `include/rva.h` macros. Pin `$E` dynamic-init helpers at
  their owner with `RVA_DYNINIT`; never bind compiler ordinals.
- `DATA(...)` records identity, not linker placement. Write pooled strings and
  FP constants bare; `DATA_COMPGEN` only where the oracles cannot reach.
  Header COMMONs and per-TU header-static copies go in
  `config/retail/data_compgen.tsv` (see `docs/matching/data-attribution.md`).
- Never model an interior address as separate storage; refine the owner.
- A library label marked `AMBIG` is not a name. Identify the routine from its
  own bytes before calling it (`gruntz verify library-labels`); equal masked
  bytes do not prove the callee.
- Aggregate objdiff data percentages do not prove `.data`/`.bss` correctness.
- Marker vocabulary: `docs/matching/comment-markers.md`.

## Repository hygiene

- Tool inputs in `config/`, generated output in ignored `build/`, history in
  Git. Docs describe current usage and contracts only: no diaries, score
  snapshots, or campaign logs.
- `docs/vc5/patterns/` is a small mechanism reference; follow its README.
- C++ comments are operational only: markers, ABI/codegen constraints,
  unsafe-seam explanations. No history, addresses, scores, or banners.
- A mistake of the original game that our source reproduces gets a comment
  directly above the statement that starts `Retail bug:` and says what the
  game does and what it evidently should do. A fault of our reconstruction is
  corrected, not marked.
- Keep every gate green. Preserve concurrent changes; stage only your unit
  of work. Commit messages like `match: reconstruct CThing::Method` or
  `tools: verify relocation targets`. Never commit build state.
