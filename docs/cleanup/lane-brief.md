# Brief for one cleanup lane

You own one lane: the files in `.lane/files.txt` of your worktree. Every other
file belongs to another worker who may be editing it right now. The
coordinator gives you the worktree and its branch, which `gruntz lane new` has
made and built.

## Setup

- Work only in your worktree. Run everything inside `nix develop --command
  bash -c '...'`. `gruntz` works on the checkout you stand in. The tree is
  built: start with `gruntz match <unit>`.
- Do all the work yourself (no sub-agents). Commit on your branch as you go,
  one commit per file or small group. No push, no `gruntz verify bank`.
- Read first, in this order: [AGENTS.md](../../AGENTS.md) (takes precedence),
  [the review lists](README.md), and the skills `era-review`, `holista`,
  `helper-placement`, `sibling-evidence` and `match` in `.agents/skills/`.
- Never run the game, never use a decompiler on any Gruntz build.

## What this is

Gruntz is reconstructed so MSVC 5.0 SP3 compiles it to the retail exe. What
remains is making the source right: what Monolith's programmers wrote in
1997-1998, with correct ownership, types, names and constants, not source that
merely produces the bytes.

## What to do, file by file, function by function

Read every function of your files in source order, as the era-review skill
describes, with retail's assembly (`gruntz sema disasm <rva>`, `gruntz walls
diff <rva>`) where a question needs it, and work the pending rows of the three
review lists for your files (`gruntz verify globals --todo --file F`, `gruntz
verify names --todo --file F`, `gruntz verify constants --ledger --todo --file
F`; `gruntz verify bss-order --unit U` for name-order evidence). Settle:

1. **Statics and globals**: one owner, one declaration, proven linkage (file
   static, function static, class static, extern); initialised data defined in
   retail's address order; a datum only this file uses is `static` only if
   retail's object shows no external reference to it; a datum another unit
   uses is declared in exactly one header. For `.bss` globals whose name does
   not fit retail's order, try meaningful alternatives with `gruntz verify
   bss-order --candidates NAME=alt1,alt2`; a name that fits and reads right is
   evidence for it.
2. **Enums and types**: an `int` field, parameter, local or return that only
   ever holds values of one enum becomes that enum when every reader and
   writer agrees and the function's own instructions for it do not change. One
   meaning, one enumerator; no alias enumerators.
3. **Bare numbers**: every literal gets a decision (the constants list has one
   row per destination): the Windows, DirectX or MFC SDK name where it is an
   SDK value; the existing enumerator or constant where its destination has
   one; a new named constant only where the name tells the reader something;
   plain numbers stay for arithmetic, sizes, counts and obvious coordinates.
   `0`, `1`, `2` and `-1` are not exempt: name those that are states, modes or
   sentinels.
4. **`NULL`, booleans, casts**: `NULL` for pointers. A boolean result,
   parameter, member or local is `b32` with `true`/`false`, not
   `BOOL`/`TRUE`/`FALSE`, except in SDK signatures and files taken verbatim
   from Monolith; `bool` only where retail's code proves a byte-sized bool. A
   cast is a symptom of a wrong type: fix the type if it is yours to fix.
5. **Control flow**: a `goto` that stands for a structured form becomes that
   form when the function's bytes stay the same or get closer; keep one the
   bytes need and say why in the report, not in a comment.
6. **Compiler work written as source**: hand-expanded `new`/`delete`,
   constructor or destructor bodies written out, vtable stores, EH state,
   static-init guards, memberwise copies that were `=`; restore the source
   form.
7. **Helpers**: code repeated across functions that was one inline helper,
   accessor or macro (holista), and where a helper lives (helper-placement).
8. **Names**: proven names win word for word (RTTI, strings the binaries
   quote, [the level editors' labels](../oracles/level-editor-labels.md),
   surviving Monolith source via `gruntz lineage`, other builds via `gruntz
   sibling`, see [the oracles](../oracles/README.md)). A name that several
   independent clues point at is adopted and recorded as inferred. For our own
   names: does the name fit every reader and writer of the thing? Fix
   accessor/member mismatches, placeholder and address-derived names and
   misleading file-scope names. Resolve `@identity-TODO` markers where the
   evidence allows.
9. **Comments**: operational only (markers, ABI or codegen constraints, unsafe
   seams); remove history, scores, addresses, banners, and comments that
   justify code by a score.

## Rules

- **In-file changes: make them.** After each file run `gruntz match <unit>`
  (the unit stem is in `config/units.toml`). An edit that changes a function's
  own code and lowers its score is wrong only when it changes what retail
  has: its calls, expanded code, constants, referents or control flow. Revert
  that one and note it. A lower score through the count of names, through
  compiler state or through registers and scheduling alone is no reason to
  revert: keep the change and record it as a state drop. Tell the two apart
  with `gruntz walls keys <rva>` and `gruntz walls diff <rva>`. Do not hunt
  spellings and do not add declarations to steer codegen.
- **Name fully and accept the drop.** A right edit (a name, a named constant,
  `b32`, an enum, a type, a member, a helper in its owner) goes in everywhere,
  also in a function that is exact only by its told count, that sits below its
  best, or whose best the new source hash resets. Do not skip a function, take
  an edit back or leave the old text to protect a recorded score: record the
  drop in your state-drops file and go on. The score is chased later.
- **Your own classes are yours.** A change to a class your lane declares is in
  the lane even when other lanes call it, as long as nothing outside your files
  has to change to compile. An edit inside an inline body of a header that many
  files include moves functions in other lanes: list it as a proposal.
- **File names and unit boundaries are retail objects.** Each `.cpp` is one
  retail object (`config/retail/link_order.tsv`); do not merge, split or rename
  files. Propose it when the evidence says a boundary is wrong.
- **Cross-file changes: propose, do not make.** Renaming or retyping anything
  that files outside your list use, moving a global or function out of your
  files, or adding to a header outside your list collides with other workers.
  The exception is a mechanical one-line fix your change needs to compile:
  `gruntz lane allow FILE --reason '...'`, and name it in the report.
- **Preludes.** Each `.cpp` includes its project's prelude first, and the game
  project is compiled from a precompiled header (`config/units.toml`,
  `[pch.*]`). Leave the first include line and the prelude files alone, and
  add or remove no includes beyond what your edits need: what stands in front
  of a function changes how it compiles.

## What you commit

The pre-commit hook lets through your files and three files of your own, and
names anything else. Stage the files you changed by name; what the hook
refuses, take out with `git restore --staged FILE`. `git rebase --continue`
does not run the hook: run `gruntz lane check` after a rebase.

- `config/reviews/pending/<lane>.tsv`, tab-separated, columns `list key verdict
  note`. `list` is `globals`, `names` or `constants`; `key` and the verdict are
  exactly as [that list](README.md) uses them; the note is the evidence in one
  line. Cross-file proposals go here too: `rename:<new>`, `move` or `retype`
  with the target in the note. A verdict on a key that your own edit removes or
  renames is still written under the old key. Check the file with `gruntz
  verify apply-verdicts --check FILE`.
- `config/reviews/pending/<lane>.state-drops.tsv`, columns `rva unit function
  lost_max cur cause`, for functions whose best score fell and for nothing
  else. A landing stops at a lower score that has no row here.
- `config/reviews/pending/<lane>.proposals.md`: what fits no list (moving a
  function, merging units, renaming a file), one bullet each with the evidence.

`README.md`, `config/reviews/*.tsv`, `docs/todos/*.tsv` and
`config/match_baseline.tsv` are written by the landing. Do not edit them and do
not run `--extend-ledger`.

## Finish

Run `gruntz build verify` once; fix tier gate failures you caused (a MAX-gate
`REGRESS` that is a recorded state drop is expected). Run `gruntz lane check`,
commit, leave the tree clean. The coordinator runs [`gruntz
land`](../tooling/land.md).

## Report

Per file: functions read; edits by category (1 to 9) with counts and the two or
three most telling examples; what you reverted and why; state drops, and any
function whose score rose. Totals of verdicts written per list, and how many
rows of your files remain pending and why. The proposals in full. What in this
brief or the tools slowed you down.

## Forms other lanes found

- **Early return with a repeated tail statement.** When a function's scratch
  registers are off by one and the count of names in front makes no difference,
  write the guard as an early return that repeats the tail store (`if (p ==
  NULL) { m_ready = false; return; } ... m_ready = false;`) instead of one `if`
  around the body. The compiler merges the tails but chooses registers
  differently (`CState::ReleaseResources`).
- **Plain tests instead of carriers.** `eq = (a == b); if (eq)` and other
  single-use temporaries were written to steer codegen; the plain test is
  usually what matches (`CCompConAI::Update`).
- **Plain `for`/`while` loops** for hand-inverted `if (n) do { } while (n)` and
  hand-written count-down loops; the bytes are the same.
- **An inline with a folded arm.** A copy or blit that matches only through an
  inline helper whose other branch is dropped because its argument is a
  constant at the call site.
- **Inline destructors and small virtuals in the class.** When retail emits a
  class's deleting destructor or small virtuals inside another unit's band,
  they were inline in the class header.
- **Locals have a name order too.** VC5 orders the locals of a scope by a hash
  of their names (16 buckets, outer scopes first), so the frame offset of a
  local, visible in an exception-unwind funclet or a `lea`, tests its name and
  the scope it is declared in.
- **Plain arithmetic instead of masks and casts** (`sum += value * i`) in the
  save-game checksum functions.
- **Tools for item 7.** `gruntz walls inline-solve <unit>` and `gruntz walls
  inline-trace <unit> --root <name>` show whether an accessor or helper call is
  missing from a function.

## Function names and signatures are testable

Retail's incremental jump table is ordered by a hash of each function's full
decorated name, so it tests a function's name, signature and access ([the jump
table](../vc5/thunk-order.md); `gruntz verify thunk-order --class C`,
`--candidates`, `--try 'F: declaration'`, `--words FILE --class C`,
`--window`). Original names already
recovered are in `docs/todos/cleanup-proposals/jump-table-names.md`: read it
before renaming a method. Do not apply renames of virtuals or of members
repeated across classes outside your files: write `rename:<retail name>`
verdicts. For a method that only your files use, test your name with `--try`; a
name that fits is strong evidence, and one that does not fit is probably not
the original. Library objects pulled from archives have no jump stub and are
not judged.

## Disk

Do not write the names-in-front table: it is made centrally. `gruntz
names-in-front UNIT` only asks, takes some minutes and leaves nothing large.
Keep scratch files under your own worktree's ignored
`build/scratch/`, never in a directory shared with other workers (they
overwrite each other's scripts there); keep them small and delete them when
done.

## The told counts

A header edit moves the count of names in front of the units that read it, so
functions that are exact by a row of `config/exact/names-in-front.tsv` can
dip. Do not run `gruntz names-in-front --refresh`: one dedicated lane does that
on main after landings. An unedited function that dips with its best held needs
nothing; one you edited goes into your state-drops file with the cause "the
count: for the refresh lane".
