# Cleanup lanes and their review lists

A cleanup pass looks at every item of one kind and records what it decided.
Each kind has a committed list in [config/reviews](../../config/reviews/) with
one row per item. The owning tool regenerates the rows from source; the
reviewer writes the verdict. A row whose facts change after its verdict goes
back to `pending`, so a list never certifies code that has moved on.

| lane | list | tool | one row per |
| :-- | :-- | :-- | :-- |
| globals | `globals.tsv` | `gruntz verify globals` | file-scope, class-static or function-static datum the source defines or declares |
| names | `names.tsv` | `gruntz verify names` | project-written identifier visible outside one function, and each source file name |
| bare numbers | `constants.tsv` | `gruntz verify constants --ledger` | destination that receives integer literals |
| enum domains | `enum-reuse.tsv` | `gruntz verify enum-reuse` | enum, constant macro or const integral declaration |

The first three share one contract, implemented in
[ledger.py](../../scripts/gruntz/verify/ledger.py). `enum-reuse.tsv` has its
own schema; see [constant review](constant-review.md).

Run everything inside `nix develop`, in the worktree.

Lanes that run beside each other do not edit the lists: each writes
`config/reviews/pending/<lane>.tsv` with the columns `list key verdict note`,
and [`gruntz land`](../tooling/land.md) puts it in. What a worker needs for
that is in [the lane brief](lane-brief.md). Editing a list itself, as described
below, is for one person working alone.

## Taking rows

```sh
gruntz verify globals --todo --unit grunt        # pending rows of one unit
gruntz verify names --todo --file Grunt.h        # pending rows of one file
gruntz verify constants --todo --file Grunt.cpp Grunt.h GruntInline.h
gruntz verify names --stats                      # totals of the list
```

`--todo` and `--stats` read the committed list and parse nothing. A lane is a
unit or a file: `--unit U` selects by the owning unit (for names and numbers,
the unit's source file and the headers of the same stem), `--file F...` by
paths or basenames. Every row has exactly one owner, so two lanes never share a
row. The rows are the only thing on stdout: from outside the dev shell,
`nix develop --command gruntz verify names --todo ... 2>/dev/null` gives the
table without the shell's banner.

## Recording a verdict

Edit only the last two columns of your rows:

- `verdict`: the lane's vocabulary below. `pending` and `auto:<reason>` are
  the tool's own verdicts; write neither by hand.
- `note`: the evidence, in one line. A verdict other than `ok`, `proven` or
  `keep` should say what to do (`rename` to what, `move` to where).

Make the source change the verdict calls for, then run the tool with
`--extend-ledger`. A source change usually changes the row's fingerprint, so
the row reopens with the old verdict kept in its note; confirm the new state
and set the final verdict. Commit the list with the source change.

Do not edit mechanical columns, do not add or delete rows by hand, and do not
resolve a merge conflict in a list by taking one side: `gruntz verify
merge-lists` merges it per row, then run `--extend-ledger` on the merged tree.

## What the tool does to a list

```sh
gruntz verify globals                  # report: what --extend-ledger would do
gruntz verify globals --extend-ledger  # rewrite the list in place
gruntz verify globals --gate           # exit 1 when the list is out of step
```

`--extend-ledger`:

- regenerates every mechanical column;
- adds a row for each new item, with verdict `pending` or `auto:<reason>`;
- drops a row whose item is gone, and prints it when it carried a verdict;
- gives a renamed item's row its new key with the verdict and the note, and
  puts `renamed from <old>.` in front of the note
  ([renames](#renames-keep-the-review));
- reopens a reviewed row whose fingerprint changed: the verdict returns to the
  tool's verdict and the note becomes
  `reopened (was <verdict>; changed: <columns>) <old note>`;
- rewrites a `pending` or `auto:` verdict whenever the tool's own verdict for
  the row changes. A reviewer's verdict is never replaced without reopening.

The report prints the first eight keys of each kind and writes every new,
vanished, renamed, reopened and undecided one to
`build/gen/reviews/<list>-changes.tsv`.

`--gate` fails on a missing row, a vanished row, a reviewed row whose
fingerprint changed, a stale mechanical row, a changed machine verdict, and a
verdict outside the vocabulary. Pending rows do not fail it. The three gates
are standalone: no build tier runs them.

The `fingerprint` column is a digest of the columns listed per lane below. A
file is fingerprinted by its basename, so moving a directory reopens nothing
and moving an item to another file reopens it. Columns outside the fingerprint
(use counts, evidence text, candidate names) are refreshed without reopening.

### Renames keep the review

All three lists key their rows by name; the keys of the bare-number list hold
the names of files, classes, functions, parameter types and locals. A rename
makes one key vanish and another appear, and the tool has to know that they
are one item:

```sh
gruntz verify names --extend-ledger                        # renames from the source diff
gruntz verify names --extend-ledger --renames-since main   # ... against another revision
gruntz verify names --extend-ledger --rename CFoo::m_a=CFoo::m_b --rename A.cpp=B.cpp
gruntz verify constants --extend-ledger --renames FILE     # lines `old<TAB>new`, keys or names
```

- **Without an option** it reads `git diff -B -M` of `src/` and `include/`
  against the last commit that wrote the list, uncommitted changes included:
  renamed files with their units, and identifiers that replace another one in the same place of
  a changed line. Give `git mv` a file you rename, or git does not see the pair.
- **The verdicts help**: a vanished row with `rename:<new>` names its new row.
- **A pair is made only when the new key has just appeared** and no other key
  fits as well, so a word renamed in one class and not in another does no harm,
  and a name that one class gives up and another takes is followed.
  An `undecided` line names the keys it could not choose between; say which
  with `--rename` or `--renames`.
- In the bare-number list a function whose **parameter types** changed keeps
  the rows of its arguments when the match is unique.
- **A local variable or parameter** in a bare-number key is followed by the
  function's own text, not by its name
  ([ledger_locals.py](../../scripts/gruntz/verify/ledger_locals.py)): the
  function as the list knew it and as it is now are laid side by side, and the
  row goes to the name that stands in most places of the old one, at the same
  kind of site. So the verdicts of two locals that exchanged their names change
  places, a function that was renamed, got other parameter types or moved to
  another file keeps the rows of its locals, and a local that was removed
  leaves its verdict to nobody. Locals of a body that was rewritten beyond
  recognition, or that moved into a new helper, are new rows.

What changed only by the same renames (the owner's file, a type in a decorated
name, the definition text) reopens nothing. Any other changed fact reopens the
renamed row as it would the old one. A carried-out `rename:<new>` of the names
list becomes `keep`, or `auto:<provenance>` when the new name is proven; a
`rename` of the globals list whose note names the new name becomes `ok`. A row
that got another name than its verdict asked for reopens.

`gruntz verify apply-verdicts` takes a verdict of the bare-number list under
the key the row had before its local was renamed, and notes `renamed from <old
key>`. It knows the old key from `build/gen/reviews/constants-changes.tsv`,
which the last `--extend-ledger` in the same worktree wrote.

The lists parse every translation unit through
`build/clangd/compile_commands.json`. A database written for another checkout
lends only its flags; the unit list comes from `config/units.toml`, and the
tool prints each file the two disagree on. The parse is cached under
`build/gen/reviews/` until a source file changes, and each unit's part of it in
[the store](../tooling/worktrees.md#the-store) until something that unit
includes does.

## Globals

`key` is the retail address of a `DATA()`-pinned datum, otherwise
`<file>:<qualified name>`. A pinned global keeps its key under a new name.

| column | meaning |
| :-- | :-- |
| `rva`, `name`, `decorated` | identity: the pin, the source name, cl's symbol |
| `linkage` | as written: `file static`, `function static`, `class static`, `extern`, `header static` |
| `storage`, `size` | `.data`, `.rdata`, `.bss` or `pooled literal`, from the retail image; `-` without an address |
| `copies` | retail addresses known for it; a header static has one per including unit |
| `unit`, `file` | where it is defined |
| `headers` | every header that declares it |
| `defined` | definitions in source; `1` is right, `0` is a declaration with no definition |
| `declared` | headers that declare it; `0` or `1` is right |
| `externs` | files that declare it themselves instead of including the owner's header |
| `users` | files that refer to it (not fingerprinted) |
| `order` | `ok`; `inside <unit>` when the address lies in another unit's band (`verify data-tu-order`); `out of order` when a `.data`/`.rdata` definition's position in its unit disagrees with the address order |
| `bss` | for `.bss`: `fits`, `out of place` or `not judged: <reason>` from `verify bss-order`; a header static reports its copies |
| `link` | the linked candidate against retail, from `build/link-segments/symbols.tsv`: `agrees`, `referents differ`, `differs (<what>)` or the pairing status |

`bss` and `link` need the build's objects and the link report. Without them
the committed value is carried forward and a new row shows `?`.

Fingerprint: every column except `key` and `users`, plus the definition's
token text. Verdicts: `ok`, `rename`, `move`, `relink`, `retype`,
`not-a-global`.

A `const` scalar with a constant initializer and no address is a named value,
not a datum; it is a row of the names list only.

## Names

`key` is `<kind>:<qualified name>`, with `@<file>` appended when the name is
local to a source file. Overloads share a row. Names that an SDK macro
produces (`messageMap`) are not rows.

`provenance` is the strongest thing that proves the spelling:

| value | proof |
| :-- | :-- |
| `rtti` | the executable holds the type's RTTI descriptor |
| `string` | a string of the executable quotes `Class::member`, the file name, or the bare word |
| `lineage` | a `take` in `config/lithtech_lineage.tsv` from outside the tree names it, or its file is in `config/cleanliness/verbatim-sources.tsv` |
| `sdk` | an SDK base class declares the method |
| `library` | a label in `config/retail/functions_static_libs.tsv` |
| `editor` | a name in the tables of [level-editor labels](../oracles/level-editor-labels.md) |
| `asset-key` | an identifier-shaped string literal the source and the executable both hold |
| `ours` | none of these |

`evidence` shows the witness. A bare word in a string (`word in: ...`) and an
asset key are leads, so those rows stay `pending`; the other proofs give the
row `auto:<provenance>` unless it carries a flag.

`flags` are consistency leads:

| flag | meaning |
| :-- | :-- |
| `accessor:<field>` | a `Get`/`Set`/`Is`/`Has` method whose body returns or sets a member with which its name shares no word |
| `key-text` | a text constant whose name disagrees with the identifier it holds |
| `address-name` | named for an address or an offset (`m_pad10`, `sub_401000`) |
| `ordinal-name` | a generic word and a number (`Helper2`, `m_byte1`) |
| `placeholder` | `Unknown`, `Unk`, `Field<n>` |
| `no-rtti` | a polymorphic class defined in `/GR` units with no RTTI descriptor under its name |
| `rtti-key:<key>` | declared `struct` where the descriptor says `class`, or the reverse |

`thunk` tests a function's, class's or struct's name against retail's own
order (next section): `fits`, `out`, `out (2 of 3)` for a row whose overloads
differ, or `not judged: <reason>`. A class is tested by its destructor and
default constructor, whose decorated names hold nothing but the class. The
column needs the build's objects; without them the committed value is carried
forward.

Fingerprint: `kind`, the owner's basename, `provenance`, `flags`; a changed
`thunk` does not reopen a row. Verdicts:
`proven`, `keep`, `rename:<new>`, `todo`.

### Retail tests function names and signatures

The game's functions stand in retail's incremental jump table in the order of
a hash of their full decorated names ([the jump table](../vc5/thunk-order.md)),
so retail itself says whether a name can be the original. Use it before you
settle a name, a class or a signature:

```sh
gruntz verify thunk-order --class CPlay                    # what fits already
gruntz verify thunk-order --candidates 0x8c570=OnKey,KeyDown
gruntz verify thunk-order --try 'CState::OnKeyDown: virtual int CState::OnKeyDown(int, long)'
gruntz verify thunk-order --signatures CState::OnKeyDown   # search the types
gruntz verify thunk-order --words words.txt --class CPlay  # a word list on all that do not fit
gruntz verify thunk-order --access                         # protected and private members
gruntz verify thunk-order --rename CMultiMgr=CNetGame    # a class, everywhere
```

- `out` means that something in the decorated name is not the original: the
  method, its class, a class or enum in the parameters, `int` for `long`,
  `public` for `protected`, a missing `const`. It does not say which, and it is
  no reason to rename a method whose spelling is proven; look at the signature.
- `fits` at the usual half a percent supports a name that has a reason of its
  own. It does not support one picked from many: a search finds chance hits.
- A member that several classes override is decided by all of its slots
  together. The verb tries every candidate on all of them.
- Do not adopt a name because it fits when nothing else speaks for it, and do
  not leave a better semantic name because it is `out`: most of ours are.

## Bare numbers

See [constant review](constant-review.md).

## Order of work

1. Globals and names of one unit can be reviewed together: a `rename` verdict
   on a global is also a `rename:<new>` on its name row.
2. Run `--extend-ledger` for every list a source change touches before
   committing; a rename moves rows in all three.
3. `gruntz land` regenerates the three lists, applies the lane's verdicts and
   runs the three `--gate` checks for every lane it lands.
