# The matching build system (manifest -> ninja -> objdiff)

The matching loop is a **native incremental ninja build** generated from a
single manifest. `gruntz build` is the one entry point; every edge in the graph
is also a verb of its own (see [`docs/tooling/tooling-map.md`](tooling-map.md)).

```
config/units.toml  (per-TU manifest: unit, source, flags profile)
        |  gruntz configure          (gruntz.graph.emit)
        v
build/build.ninja
        |  ninja
        +-- cl        src/<unit>.cpp -> build/objdiff/base/<unit>.obj   (wine cl 5.0)
        +-- compdb    units.toml     -> build/clangd/compile_commands.json
        +-- labels    source + base obj -> build/gen/claims/<unit>.tsv
        +-- model     claims x censuses/providers -> build/gen/bindings.tsv
        +-- delink    bindings -> synth PDB -> vostok-delinker
        |                       -> build/objdiff/target-new/<unit>.c.obj
        +-- normalize base + target objs -> the disposable comparison copies
        +-- project   the delinked directory -> compare-new/objdiff.json
        +-- report    objdiff-cli -> build/objdiff/compare-new/report.json
        +-- verify_fp the per-function source-fingerprint cache
        +-- verify_check  the MAX gate + the fast and normal gate tiers
                          (only for the `verify` target)
        v
per-unit + roll-up match % (`gruntz verify status`)
```

Phony aliases stop the graph early: `ninja -f build/build.ninja base` (objects
only), `claims`, `target`, `compare`, `verify`. `all` (everything except the
gates) is the default; `verify` adds the gates.
`candidate` is phase 2 and is never in `all`.

Everything runs inside `nix develop` — the one dev shell (`.#build` is a kept
alias of it), which exports `MSVC_DIR`, `DXSDK_DIR`, `WINEPREFIX`, and `ninja`
on PATH. The Wine prefix is created by `gruntz init`, which the shell runs on
entry (idempotent).

## Quick start

```sh
nix develop                     # the dev shell: analysis tools + MSVC 5.0 under Wine
gruntz init                     # once: the build wine prefix
gruntz match <unit|source>...   # fast loop: only these units, no gates
gruntz match <unit> --try FILE  # score another source of the unit, tree untouched
gruntz build                    # cl -> labels -> model -> delink -> compare
gruntz build --moved            # + every function whose score moved since the bank
gruntz build verify             # + MAX gate and gate tiers (merge preparation)
gruntz match                    # the full build, then the summary for the CHANGED units
```

Pass ninja arguments straight through: `gruntz build -j8 -v`, or name a phony
target: `gruntz build base`.

## The matching loop: `gruntz match UNIT...`

It compiles, labels, delinks (when a label changed) and compares only the named
units, even after an edit of a header that other units include. A unit is
named by its stem, by its source's path or by the source's base name in any
case (`gruntz match VoiceMgr`); so is the unit of every other verb that takes
one. It prints for each one:

```
sf: 4/5 at MAX 100, 1 below 100 now, 1 moved in this run
  below 100 now:
        now     max    peak  rva       function
      50.00  100.00  100.00  0x0f8ea0  ?SF_Exist@@YAHXZ
  moved in this run:
     before     now  rva       function
     100.00   50.00  0x0f8ea0  ?SF_Exist@@YAHXZ
  MAX changes:
        max     now  rva       function  [kind]
     100.00   50.00  0x0f8ea0  ?SF_Exist@@YAHXZ  [drop]
```

- **below 100 now**: where the unit stands: the score of this compile, the
  banked MAX and the all-time peak (HIST). `--scores` lists every function.
  Here as everywhere a score is rounded down, so 99.997 reads 99.99 and only an
  exact function reads 100.00; the files for programs keep their four decimals.
  A line below each function says how many of its instructions differ, and how
  far its *structure* is from retail's, with registers and stack slots masked
  ([the three numbers](tooling-map.md#structure)): a form of the source that
  brings these down is nearer also when its score is lower. Below 50 it begins
  with the instructions that stand beside one of retail's, of the longer side,
  and how many of them are the same (`105/119 aligned, 71 the same`): objdiff
  gives every version of a hard function 0.00. `--try` prints it for each column.
- **moved in this run**: what the edit did, against the report the run
  replaced. Another compile of the same source moves nothing.
- **MAX changes**: what a bank would write. An unedited function keeps its
  MAX, so its dip is no change; it is listed only as `up`. An edited function
  takes its new score as MAX: `up`, `drop`, `edited` (still below 100), or
  `reset` when its score held and only the new source hash lowers MAX.

- **fast gates**: what the gates of the fast tier say about the unit's own
  files: its source, the headers of the same stem, and each header it includes
  that differs from where the branch left `main`. It costs half a second and
  never fails the run; `gruntz build verify` does.

| gate | asked of the unit's files | left to `gruntz build verify` |
| :-- | :-- | :-- |
| `board` | a ratcheted count (`.cpp`-local enums and views, C-style and unexplained casts, magic case labels, placeholder names, prototypes and externs in a `.cpp`, ...) that is higher than in the same file on `main` | the tree's totals against their floors; externs two headers declare |
| `vtable-bans`, `label-style` | everything | |
| `casts` | functions that only call themselves | the total of unexplained casts |
| `compiler-artifacts` | the source rules | functions only our objects define |
| `enum-domains` | everything, with the whole tree's domains | |
| `include-order` | duplicates, the prelude, the order | the layers of the library headers |

No run writes a tracked file. `--record` adds the `reset` functions to
`docs/todos/syntactic-recovery.tsv` ([todo ledgers](../todos/README.md)): give
it once, on the source that is going to be committed.

A renamed function keeps its earlier score and its banked row: both are joined
by retail address when the name is new.

**A/B trials** need no edit of the tree:

```sh
gruntz match play --try /tmp/Play.cpp                       # another source of the unit
gruntz match play --try include/Gruntz/Foo.h=/tmp/Foo.h     # another header
gruntz match --units play,multi --try include/Gruntz/Foo.h=/tmp/Foo.h
gruntz match play --try src/Gruntz/Play.cpp=/tmp/Play.cpp,include/Gruntz/Foo.h=/tmp/Foo.h
gruntz match actionoptions --try '59519:0=?Refresh@CActionOptions@@QAEHXZ'   # other counts of names told for a function
gruntz match play --try ../other-worktree                   # every file of it that is not the tree's
gruntz match play --count 40 --count 250                    # the tree with so many names more in front of everything
```

`--count N` compiles the tree, or each `--try`, as if N names more than the unit
has were declared in front of everything, and without what the table of
[names in front](names-in-front.md) tells the unit; `--count 0` is that alone.
Without it a trial is told the table's rows, as the build is.

`--try` compiles the unit into a scratch object, with its flags, precompiled
header and [told counts](names-in-front.md), and prints the scores beside the
tree's last ones. `PLACE=FILE` puts FILE in the place of a file of the tree
below `include/` or `src/`; a comma joins several files into one trial. cl
searches the replaced headers first, and a header of the precompiled header
gets an image of its own. A unit that does not include the header is named and
left out. Repeat `--try` to compare trials: one that does not compile is
reported, the others are still scored, and the exit code is 1. Quoted includes
are found beside FILE, then in the unit's own directory. A row marked `*`
differs between the columns.

A function of a trial is paired with retail's by its `RVA()` label first and by
its decorated name second, so a trial may change a signature or rename a method.
The output names every function that only its label paired:

```
    paired by its RVA label: ?Update@CMiniMap@@QAEHHH@Z is ?Update@CMiniMap@@QAEHIH@Z in the trial
```

The rows keep the names of the build. A call of such a function counts as the
same call; when another unit defines it, its label is read from that unit's
source with the trial's files, so give a changed header together with the source
that defines the method: `src/Gruntz/MiniMap.cpp=A,include/Gruntz/MiniMap.h=B`.
clang reads the labels. A trial that cl takes and clang does not is paired by
name alone, and says so. A function without a label, or one that the trial no
longer has, scores 0. What follows from a renamed class but has no label of its
own (its vtable, its RTTI) still differs.

The tools that say why a candidate differs take the same `--try` and `--count`
and pair the same way: [`gruntz walls diff`, `keys`, `diagnose`, `semdiff`, `eh`,
`register-trace` and `stack-trace`](tooling-map.md#trials), [`inline-trace` and
`inline-solve`](inline-solver.md).

## What a header edit moves

`gruntz match` compiles the units you name. An edited inline body or
declaration also reaches the other units that include the header, so build the
tree and ask before you commit:

```sh
gruntz build --moved                     # build, then every function that moved
gruntz verify status --moved             # the same without building
gruntz verify status --since main        # against the build of a commit
```

It lists each function whose score differs from the one at the last bank, by
unit, with the score before and now, the banked MAX and the changed files the
unit reads. Units whose own source changed come first, then the units that only
saw a header or a setting change; the last line has the totals. `[edited]`
marks a function whose own text changed (a change the source fingerprint takes
for a rename, such as two swapped assignments, carries no mark).
`--since-bank` lists only the unedited functions.

`--since REV` needs the scores of that commit. Every `gruntz build` of a tree
with nothing uncommitted under `src/`, `include/`, `vendor/`,
`config/retail/`, `config/units.toml` and the names-in-front table keeps its
scores in [the store](worktrees.md#the-store), where every worktree finds them
by the contents of those files. A landing builds such a tree, so `main` has
scores as a rule. Otherwise the command says so and exits 2.

## Incrementality: what re-runs after an edit

Every producer writes **if-changed** and its edge carries `restat`, so an edit
that does not change a downstream input stops the cascade there.

- **Pure code edit** (no label change): `cl` recompiles one object and `labels`
  re-extracts one fragment. The fragment is byte-identical, `restat` stops
  `model`, and the delink and every target object are untouched. Net work: one
  base obj, one normalize pass, a fresh `report.json`.
- **Label change** (add/rename a function, move an `RVA()`): the fragment
  changes → `model` rewrites `bindings.tsv` → `delink` re-runs → that unit's
  `<unit>.c.obj` updates.

The header lists of the `cl` and `labels` edges are written at configure time.
An edit that changes the include graph makes ninja configure again by itself.
After a header is deleted or renamed ninja cannot (the file it would check is
gone), so `gruntz build`, `match` and `link` look for missing inputs first,
say so in one line, and configure before they hand over.

Two edges declare a **stamp** rather than their real outputs, because neither
set can be enumerated at configure time: `delink` writes one object per unit
that has a claim (declaring all ~311 would re-run the whole delink on every
build), and `normalize` writes a variable pair of copies per unit. Both drivers
are keyed on content upstream, so a stamp only moves when something real did.
`gruntz build --force-delink` drops the delink stamp when you want it anyway.
A target object whose bytes did not change keeps its time stamp, so a new delink
normalizes again only the units it changed.

The delink also follows what it takes from the base objects, which
`gruntz.delink.shapes` digests into `build/gen/base_shapes.tsv`: their strings,
constants, vtables and type records, and the references of each function that
reads a floating-point constant, by which the constant is found in retail. An edit
that changes none of these stops there.

`gruntz match` delinks when the target objects do not carry the labels of
`bindings.tsv`, or when these constants of a named unit changed. It asks the last delink that **finished**
(`build/objdiff/.target.labels`), so after a failed one the next run delinks
again instead of scoring against the old labels. A failed delink ends the run
with exit 1 and no scores. The usual cause is a renamed global that
`config/retail/reloc_referents.tsv` still calls by its old name; the last line
then names the row, the missing symbol and what its address is called now.

`gruntz build` records its wall clock in `build/gen/build_times.tsv`
(gitignored, per-worktree).

## The manifest: `config/units.toml` (single source of truth)

Per **translation unit**. Every `[[unit]]` names a `[flags]` profile
explicitly; a profile is the FULL flag set, there are no per-unit bolt-ons.

```toml
[build]
compiler = "msvc5.0"
platform  = "win32"

[flags]
c             = ["/nologo", "/c", "/O2", "/MT"]                        # vendor C (zlib)
cpp           = ["/nologo", "/c", "/O2", "/MT", "/GX"]                 # the engine libs
cpp-ob2       = ["/nologo", "/c", "/O2", "/Ob2", "/MT", "/GX"]         # the world framework
cpp-noeh      = ["/nologo", "/c", "/O2", "/MT"]                        # the logic library
cpp-rtti      = ["/nologo", "/c", "/O2", "/MT", "/GX", "/GR"]          # the Gruntz project

[[unit]]
unit   = "adler32"                  # stem; obj is <unit>.obj, target <unit>.c.obj
source = "vendor/zlib-1.0.4/adler32.c"
flags  = "c"
```

Every profile is **recovered from the retail bytes, not chosen**:

- `/O2` holds `/Gy` (function-level COMDAT packaging), `/Gf` and `/Ob1`. Retail's
  literals use writable `.data` COMDATs, so `/GF` is off; `/Zp8` is the default.
- A profile belongs to one or more of retail's projects, and all units of a
  project share it. What shows each project's options, unit by unit, is in
  [`docs/vc5/project-settings.md`](../vc5/project-settings.md).

### A project's precompiled header

```toml
[pch.gruntz]
header = "Gruntz/StdAfx.h"          # as the sources, /Yc and /Yu spell it
source = "src/Gruntz/StdAfx.cpp"    # the file that only includes it
object_after = "statusbarspriteacts"  # the unit `gruntz link` puts its object behind

[[unit]]
unit   = "actionarea"
source = "src/Gruntz/ActionArea.cpp"
flags  = "cpp-rtti"
pch    = "gruntz"                   # compiled with /Yu from the project's image
```

A unit with `pch` starts from its project's precompiled header, as the
original project did. One `pch` edge makes the image
(`build/pch/<project>.<profile>.pch`: cl refuses an image made with other
options), and every unit of the project depends on it. The
image is compiler state: with it cl writes the inline bodies of the header's
classes behind the unit's own functions
([the mechanism](../vc5/patterns/precompiled-header-inlines-are-emitted-last.md)),
and some unchanged functions compile differently. So every tool that compiles
a unit outside the graph (`gruntz names-in-front`, `gruntz walls diagnose
--source`, `inline-trace`, `patterns flags --try`) takes the same image
through `gruntz.graph.pch.for_unit`, which makes it when it is missing.

`pch = "auto"` needs no table row: the unit is compiled with `/YX`, the
setting of Monolith's static library projects, and cl precompiles every
header the source includes in front of its first declaration into an image
of the unit's own, made again with each compile.

A header belongs in a project's prelude when retail shows its classes were
precompiled; `docs/todos/exact-link.md` lists what is measured for each
project.

Per-unit rationale (why a TU exists, was split, or absorbed another) lives in
[`https://github.com/sushi-shi/gruntz-decomp/blob/b27b05deb249e4cacbb29f55f17b469ecfe56f26/docs/tu-partition-brief.md`](https://github.com/sushi-shi/gruntz-decomp/blob/b27b05deb249e4cacbb29f55f17b469ecfe56f26/docs/tu-partition-brief.md); the compile-flag evidence
is in [`docs/vc5/compiler-flags.md`](../vc5/compiler-flags.md).

## The `cl` rule (the wine compiler bridge)

```ninja
rule cl
  command = $py -m gruntz.tool.cl --out $out --src $in -- $cflags
```

`gruntz.tool.cl` is the Linux→Wine bridge. For each TU it resolves `CL.EXE`
under `$MSVC_DIR/bin` (case-insensitively), keeps a persistent `wineserver -p`
alive so `ninja -j` does not pay a cold wineserver start per object, translates
the paths by the prefix's drive letters (the `winepath` program would start
three Wine processes for each of nine paths), runs `wine cl.exe <flags> /Fo<obj.w> <src.w>`, and
treats **"the `.obj` exists"** as the success signal — Wine spews unrelated
driver noise and can return a non-cl exit code. Objects are written **with the
COFF timestamp stabilised and only if the content changed**, which is what makes
`gruntz match`'s "which units moved?" question answerable by hash.

**An object is a function of the source.** Three things of the compile's
surroundings reach the bytes, and the bridge holds each of them still:

- the paths: cl orders type records and thunks by addresses that the length of
  every file name moves ([the rule](../vc5/comdat-order.md)), and writes the
  source's path into the object. The checkout is drive `G:` of its own prefix
  ([worktrees](worktrees.md#what-a-new-worktree-holds));
- the clock: the name of an unnamed namespace holds the second of the compile.
  Every cl runs with the clock at retail's link second
  (`gruntz.tool.cl.CLOCK`), by the `libfaketime` of `$GRUNTZ_FAKETIME_LIB`.
  `gruntz.tool.wine.boot` lets a program with a running clock start the
  prefix's session first, because Wine's services never start under a clock
  that stands;
- the directory of the temporary files: cl notes the path of one of them, and
  by default it holds the user's name. Every cl is started with `TMP` at
  `C:\windows\temp`. Wine takes that variable from the registry and not from
  its own environment, so cl's line goes through `cmd /c`.

The exported project compiles through the same bridge. Only `gruntz match
--try` compiles a file under another path. It is scored function by function,
which no order changes.

The edge driver, `gruntz.graph.cc`, first digests everything the object is made
from (`gruntz.graph.inputs`) and takes the object from
[the store](worktrees.md#the-store) when any worktree has compiled the same
inputs. `GRUNTZ_STORE=off gruntz build` always compiles.

## Labels → claims → the Model

`gruntz labels` (`gruntz.retail_labels.source`) reads one `src/<unit>.cpp` and
emits `build/gen/claims/<unit>.tsv`. The macros come from **LLVM IR**
(`@llvm.global.annotations` pairs the mangled symbol DIRECTLY with the
annotation — no positional join) plus the clang AST for `extern` declarations
IR drops, and every emitted name is authorized against the unit's own base
object: a name cl did not emit is DROPPED and reported, never claimed.

The extraction front end reads the VC5 source dialect, not modern C++
portability policy. Its shared clang flags demote two constructs VC5 accepts
but clang otherwise rejects: taking the address of a temporary and using a
signed `switch` with an unsigned `0x80000000`-range SDK HRESULT case macro.
The latter keeps `case DDERR_*`/`DIERR_*`/`DSERR_*` source intact instead of
requiring a cast around every label.

`gruntz model` is the one join. Claims (from `src/`) and provider tables (from
`config/retail/`) are resolved against the base censuses by channel precedence:

```
src > src_compgen > src_dyninit > src_data_compgen > functions_zlib/data_zlib
    > data_vtables > data_compgen > data_static_libs > functions_static_libs
```

The winner per rva is the binding; the losers are recorded as aliases. The
result is `build/gen/bindings.tsv` plus `build/gen/violations.tsv`, and
**violations must be 0** — an unadmitted claim, a size crossing, a duplicate
data name, or a keyword-spelled `RVA_DYNINIT` owner all land there. This is why
there is no separate channel/size/uniqueness audit any more: the invariant is
structural.

## The target (delink) half

`gruntz delink` (`gruntz.delink.run`):

1. `gruntz.delink.pdb_synth` builds `build/pdb/gruntz_named.pdb` from the Model
   — function records with the claim-resolved extent and a synthetic
   `c:\proj\<unit>.c` source file so the delinker emits one `<unit>.c.obj` per
   TU, plus data records for every relocation-target address renamed to the
   claimed source names, cl's own `??_C@` string-pool spellings, and the proven
   `__imp_` IAT decorations. An identity is always PROVIDED, never invented: a
   target no name reaches keeps a fence spelling that states the verdict —
   `DAT_<va>` when only library bands reference it, `UNPROVISIONED_<va>` (which
   the delinker refuses to emit) when a game band does.
2. `gruntz.delink.data_manifest` writes the data + section manifests, including
   the `class=common` re-proof: every COFF COMMON row in
   `config/retail/data_compgen.tsv` must be emitted by some base obj, and the
   owner is the earliest-arriving module in link order among those that emit it.
3. `vostok-delinker` runs over `build/exe/GRUNTZ.EXE` (the stable retail copy)
   into `build/delink/named/`;
4. the in-scope `<unit>.c.obj` are collected into `build/objdiff/target-new/`.
   The address-bucketed `seg_NNNN.cpp.obj` for the un-named `.text` remainder
   stay behind and are never collected.

### The EH funclet band

cl 5.0 compiles every `/GX` function that owns a destructible object into two
pieces: the body, and a small EXECUTE COMDAT (`.text$x`) holding that function's
**unwind funclets** (`mov ecx,[ebp-X] ; jmp <dtor>`, one per unwind state)
followed by its **registration stub** (`mov eax,<FuncInfo> ; jmp
__CxxFrameHandler`), which the prologue pushes to build its
`EXCEPTION_REGISTRATION`. The retail linker packed every one of those COMDATs
into one contiguous band at the end of `.text` (RVA `0x1d7d00`..`0x1e3b55`).

No unit's contribution covered that band, so each prologue's `push` decomposed
as an **undefined `FUN_005exxxx` plus a nonzero addend**: the delinked object
set did not close over EH, and objdiff could only name-match the reference —
the funclet bytes were never compared.

`gruntz.delink.eh_band` derives each group from **retail data alone**: it scans
a claimed function's body for a `push imm32` landing on a `b8 …/e9 …` stub,
reads the `FuncInfo` that stub loads (magic `0x19930520`) and walks its unwind
map (and try-block map) for the funclet addresses. `pdb_synth` adds one record
per funclet plus one for the stub, attributed to the OWNING unit, superseding
the census's finer per-funclet `eh` rows so the delinker never sees overlapping
records. Naming mirrors cl's own labels — anything coarser is truncated at the
base's next `$L` label and compares against the wrong extent:

    __ehunwind$<owner>$<n>   the n-th unwind funclet, n in ADDRESS order (== state order)
    __ehreg$<owner>          the registration stub
    __ehfuncinfo$<owner>     the 32-byte `_s_FuncInfo` record the stub loads
    __ehunwindmap$<owner>    the `8 * maxState` unwind map that follows it

Both data extents are PROVEN out of the record rather than assumed: the blob
enrolls only when its own `pUnwindMap` word points at `funcinfo + 32` and its
try-block / ip-to-state maps are empty. `gruntz.compare.canonicalize` renames
the base's compiler-numbered `$L<n>` labels to the same names (the owner is the
function containing the `push`, identical on both sides), so the two sides
co-name without either reading the other.

Result: 750 groups / 2284 unwind funclets / 30,672 B carved, **zero** funclet
pushes left on an undefined `FUN_`, every push decomposing as `__ehreg$<owner>+0`,
and the funclet bytes genuinely compared. These symbols are scored but excluded
from the reconstruction-target denominator (`gruntz.verify.universe` classifies
the whole band `eh`).

Getting the stub's `mov eax,<FuncInfo>` right needed a DELINKER fix rather than
a manifest workaround (`nix/patches/vostok-data-hypothesis-must-contain.patch`).
`data_manifest::hypothesis_owner_and_addend_for_rva` ranked enrolled definitions
by `(!contains, distance, …)` but returned the best one even when NOTHING
contained the rva, with an unbounded addend — and both callers consult it BEFORE
the `--recover-data-relocs-from-pdb` fallback, so the guess beat the
exact-address PDB symbol. Measured: **1,020 of 21,730** enrolled-symbol data
relocations decomposed past their symbol's end, across 185 objects —
`??_R4CGruntVoice@@6B@ + 0x10800` into a 0x14 B RTTI locator (all 750 stubs),
`_inflate_mask + 0x3db4` into 0x44 B (164 sites), and negative addends where the
nearest enrolled datum sits AFTER the target. Requiring containment takes that
to **0**.

Strict containment deliberately excludes one-past pointers: the byte at
`datum_rva + sizeof(datum)` is not part of the datum. When retail proves that an
individual relocation encoded such an expression, record its exact function,
target, relocation-field RVA, owner and addend in
`config/retail/reloc_referents.tsv`. The delinker validates the owner/addend
equation, site membership and occurrence count before using it, and the build
graph makes the manifest an input to re-delinking.

## Normalization and pairing (objdiff)

Between delink and report, the `normalize` edge
(`gruntz.compare.normalize` → `gruntz.compare.canonicalize`) rewrites the
compiler-private data names (`$SG`/`$T`/`name$S<n>`), resolves COFF weak
externals to their default (cl's `??_E<C>` vector-deleting-dtor slot →
`??_G<C>`), materializes COFF COMMONs into `.bss` exactly as the linker would,
and rewrites same-function jump-table `DIR32` labels — into a
**content-addressed, disposable comparison copy** under
`build/objdiff/normalized/{base,target}/`.

The transform is **matching-neutral**: the real `base/` and `delink/` objects
are untouched, and a fail-closed reparse proves that only symbol names and
authorized jump-table relocation fields moved while every resolved offset is
identical. So normalization can only sharpen objdiff, never inflate a false
match. See [`docs/matching/data-attribution.md`](../matching/data-attribution.md).

`gruntz.compare.project` writes `compare-new/objdiff.json`. Symbols are
pre-named on both sides (cdecl `_<name>`), so objdiff pairs them **by symbol
name** with no `symbol_mappings` overlay, under **strict relocation scoring**
(target name/address AND the pointed-to data participate). Every manifest unit
gets a base entry; which units have a TARGET is read off the directory the
delinker wrote, never predicted — a unit with no target pairs against an empty
`dummy.obj` and lists at 0%. That distinction is load-bearing: predicting the
named set once left two data-only units pointing at the dummy while their real
target objs sat unopened, and objdiff scores an empty pairing 100.00% on every
measure with zero totals.

## Gates: `gruntz verify check --tier`

The graph's `verify_check` edge (`gruntz build verify`, run when preparing a
merge) runs the MAX gate plus the **fast** and **normal** tiers; `full` and
`link` opt in. The full roster is in
[`docs/tooling/tooling-map.md`](tooling-map.md#the-verify-slice--scores-the-max-gate-and-every-ported-gate).

| tier | question it answers | when |
| --- | --- | --- |
| **fast** | is the source text within its committed ledgers? (board, cast ledger, vtable bans, enum devices, label style, include order) | merge preparation |
| **normal** | is this change structurally safe? (name uniqueness, library overlap, TU order, data TU order, undefined closure) | merge preparation |
| **full** | what reconstruction debt remains? (vtable tier, alloc-size sizeof oracle, reloc multisets, data relocs, caller/callee, the retail data-access map + the claim-side coverage census) | periodic, or to build a work plan |
| **link** | does it link, land where retail landed, and reach the same referents? | after `gruntz link` |

Two rules hold across all of them. A gate **returns findings and writes
nothing** — lowering a floor is always a separate manual verb (`gruntz verify
board --update`, `gruntz verify bank`). And every gate ships with its **negative
control**: `gruntz verify selftest` feeds each one a known violation and asserts
it FAILS, then asserts clean input passes. A gate nobody has seen fail is a
green light, not a check.

**When to run the controls.** `gruntz build verify` does not run them. Run
`gruntz verify selftest -k <gate>` for a gate that you change, and all of them,
side by side, before a change below `scripts/gruntz/` is landed and after a pass
that renames over the whole tree:

```sh
gruntz verify selftest -j 12              # every control, a class of them a process
gruntz verify selftest -j 12 --packages   # and every test_*.py of the toolchain
```

It prints only what failed, and the slowest parts.

`gruntz build verify` ends with a warning when functions of the table of
[told counts](names-in-front.md) are not exact any more. It is no gate: the check
that compiles each row, `gruntz names-in-front`, takes half a minute on an idle
machine and three minutes beside other lanes. The warning says what to run.

## Semantic navigation — `gruntz sema`

```sh
gruntz sema rva     0x00080850    # address dossier: winning binding, aliases, channel, match%
gruntz sema disasm  0x0008c750    # annotated retail i386 assembly  [--lite --blocks --switch]
gruntz sema dump    0x0008c750    # raw bytes + relocation targets + asm
gruntz sema xref    0x00080850    # callers and referent sites, also those through the linker's jump
gruntz sema strings 0x00080850    # strings a function reaches; --find TEXT reverses it
gruntz sema vtable  0x001e8754    # a vtable's slots / who holds a function
gruntz sema class   CGrunt        # every vtable the class holds, slot by slot
gruntz sema map                   # the retail address-space map
gruntz sema match   cplay         # objdiff scores for a unit / function
```

sema is a **read-only consumer with four inputs and no policy of its own**: the
Model for identity, the retail image for bytes, the compare report for scores,
`config/units.toml` for the unit list. It writes nothing. Every module is also a
direct entry (`python3 -m gruntz.sema.xref 0x136180`), and `gruntz sema -` is
batch mode — newline-delimited view commands on stdin answered against ONE
loaded Model and image, so a 40-query investigation pays one parse instead of
forty. rc convention: **0 answered, 1 answered-NO, 2 error**.

**Doctrine: assembly only.** Nothing here decompiles; views annotate real
instruction bytes with Model labels, and a question the labels cannot answer is
reported as unanswered rather than guessed.

Two things sema deliberately does **not** do:

- **base-vs-target comparison.** That is the compare report's job, and
  classifying a divergence is `gruntz walls diagnose <fn>` — it reads the
  NORMALIZED pair (the exact evidence objdiff scored) and names the first
  divergence class: referent → inline/call-set → cfg → regalloc.
- **source navigation.** `gruntz lsp refs|hover|rename` is clangd-backed and
  USR-exact, so a same-named member of a different class is never touched.
  It needs `build/clangd/compile_commands.json`
  (`python3 -m gruntz.graph.compdb`, or just `gruntz build`).

clangd is a READER of this MSVC5 dialect: navigation is reliable, its
diagnostics are NOT build truth — the wine `cl` build and objdiff are.

## Formatting — the Rust-like house style

The reconstructed C++ is formatted with **clang-format** (from the Nix dev
shell) to read as close to Rust as the language allows: 4-space indent, 100-col
lines, attached braces *including on function definitions* (`int f() {`), `&`/`*`
bound to the type (`int* p`), a hanging-close (BlockIndent) wrap with function
*declaration* params one-per-line (call args and data arrays stay bin-packed, so
GUID/byte tables don't explode). The full
config — and the deliberate decompile-specific deviations — lives in the root
**`.clang-format`**.

Formatting is **whitespace-only**, so it never changes the COFF bytes objdiff
compares (the one parser-visible case, `> >` vs `>>` for MSVC 5.0, is pinned by
`Standard: c++03`). It does not insert braces: cl 5.0 charges an inline body 2
more per pair of braces around one statement, which changes which calls it
expands; whether a one-statement body has braces is therefore evidence, not
style.

**You normally never run it by hand.** A repo-tracked **pre-commit hook**
(`.githooks/pre-commit`) runs `clang-format` over staged `src/`+`include/` files
on each commit; the dev shell enables it on entry via `git config core.hooksPath
.githooks` (idempotent; shared across worktrees). Outside the Nix shell (no
`clang-format` on PATH) the hook skips with a notice rather than blocking the
commit.

Two deliberate deviations from pure rustfmt, because this is a decompile:

- **Comment text is never reflowed** (`ReflowComments: Never`) — the ASCII
  "carcass" diagrams and `// +0xNN` field-offset tables map source to
  disassembly and must not be rewrapped. Trailing comments *are* column-aligned
  (`AlignTrailingComments: Always`) so those offset columns stay tidy after the
  surrounding code is reflowed.
- **Includes are never reordered** (`SortIncludes: Never`). Include order here is
  hand-tuned and interleaved with explanatory comments.

**Vendored code is never formatted.** `vendor/` (e.g. `vendor/zlib-1.0.4/`) must
stay byte-for-byte as shipped — it is part of the matching surface. It sits
outside the `src/`+`include/` roots the hook touches, and is independently
guarded by `vendor/.clang-format` (`DisableFormat: true`), so even an editor's
format-on-save leaves it alone.

## Add a translation unit

1. add an `[[unit]]` block to `config/units.toml` (`unit`, `source`, and a
   `flags` profile);
2. `#include "rva.h"` and annotate **each** matched function with an `RVA()`
   macro directly above the definition, after the description. A real example
   from `src/Gruntz/SBI_RectOnly.cpp`:

   ```cpp
   // ---------------------------------------------------------------------------
   // CSBI_RectOnly::CSBI_RectOnly()
   // Inlines the CStatusBarItem base ctor (the dead m_8=0 store is elided),
   // stores its own vptr, then sets m_8 = 1.
   RVA(0x101fa0, 0x1b)   // retail .text RVA (VA = 0x400000 + rva), byte size
   CSBI_RectOnly::CSBI_RectOnly()
   {
       m_8 = 1;
   }
   ```

   The macros live in `include/rva.h` and compile to nothing under MSVC 5.0 —
   it predates `__attribute__` and C99 variadic macros, so each macro is
   FIXED-arity:

   - `RVA(addr, size)` — a matched function;
   - `DATA(addr)` — on the definition of a matched global;
   - `DATA_MESSAGE_MAP(map, entries)` — on `BEGIN_MESSAGE_MAP`, labels its two SDK-generated data objects (see [the pattern](https://github.com/sushi-shi/gruntz-decomp/blob/b27b05deb249e4cacbb29f55f17b469ecfe56f26/docs/patterns/mfc-message-map-real-static-data.md));
   - `RVA_COMPGEN(rva, size, mangled)` — a deterministically named
     compiler-generated function with no source body (such as a `??_G` deleting
     dtor) that cannot hold an attribute. Volatile ordinal names such as
     `_$E<n>` are FORBIDDEN here;
   - `RVA_DYNINIT(rva, size, owner)` — the `$E` dynamic-init helper, pinned at
     its OWNER (the owning datum's definition line) precisely because the `$E`
     ordinal is emission-order state, not identity;
   - `DATA_COMPGEN(rva, value)` — the last-resort use-site data pin; its rule
     and wiring are in [`docs/matching/data-attribution.md`](../matching/data-attribution.md) §3b-iii.

   The vendored zlib C TUs keep PRISTINE source — no labels in it; their
   rva→symbol map is the static `config/retail/functions_zlib.tsv` (+
   `data_zlib.tsv`). See [`https://github.com/sushi-shi/gruntz-decomp/blob/b27b05deb249e4cacbb29f55f17b469ecfe56f26/docs/zlib-matching.md`](https://github.com/sushi-shi/gruntz-decomp/blob/b27b05deb249e4cacbb29f55f17b469ecfe56f26/docs/zlib-matching.md).
3. `gruntz build`.

### Compiler-generated DATA with no source spelling

`config/retail/data_compgen.tsv` is a **manifest**, not a macro, and it covers
what neither source-side data device can reach:

| device | binds to | why it cannot reach this |
| :-- | :-- | :-- |
| `DATA(rva)` | a VarDecl in the MAIN file | a function-local static inside a **header** inline lives outside the main file, and extraction is main-file-only |
| `DATA_COMPGEN(rva, value)` | a value expression at a **use site** | a `??_B` dynamic-init guard byte has **no source spelling at all** — cl assigns it a counter (`??_B?1??Fn@@YAHXZ@51`) |

The manifest has two classes:

- **`class=common`** — the COFF COMMONs cl emits from a header inline's local
  static, plus the `??_B` guard beside them. cl emits a tentative definition
  into every TU that instantiates the inline and the linker merges the copies
  into one bss slot, so there is **no owning TU**: any source position would
  fabricate one. Only the retail address is stated; the `owner` column
  documents the emitting header inline. Everything else is re-proven every
  build — `gruntz delink` requires an emitting base obj for each row and errors
  on a row no base obj supplies.
- **`class=copy`** — a reviewed per-TU copy of a header static (the
  GruntDirStatics device), where the owner IS the emitting TU, decided by its
  `$E` static initializer's position. Several rows may share one rva, since each
  TU's copy folds onto the same retail byte.

**Why this is not the retired `DATA_SYMBOL`.** `DATA_SYMBOL` was a source
*declaration* that let a datum exist as a name-only pin **instead of** a real
C++ definition. Here the definition is real and the only fact stated is the
retail ADDRESS, which the compiler cannot know.

This class is invisible to every other signal — objdiff masks relocations so an
unnamed COMMON costs 0%, and it links perfectly well (`gruntz link` resolves
them all as `<common>`), so the link tier sees nothing either. That is why the
enrolment is a hard delink-time requirement rather than an advisory audit.

## Phase 2 — the candidate link (opt-in)

`gruntz link` (or `ninja candidate`) links the base objects into
`build/exe/GRUNTZ.candidate.EXE` + `.map` with the genuine VC5 `link.exe`
(version **5.10.7303** — the linker that built retail GRUNTZ.EXE) under wine,
on retail's link line: the game's objects on the command line in retail's
order, the engine pulled from LIB.EXE archives, every library in retail's
search order. [Candidate linking](../vc5/linker-flags.md) describes the line,
the linker's search and what the plan rests on. It is **out of the default
target**, so a normal `gruntz build` is unaffected.

**There is no `/FORCE`, and it must never come back.** The tree links with zero
unresolved externals and zero duplicate symbols, so the link is an ORACLE.
`/FORCE` would re-swallow exactly the defects this phase exists to catch — an
unresolved extern (a fabricated name, a body homed nowhere) and an
LNK2005/LNK4006 duplicate. It also blocks `/INCREMENTAL` (LNK4075), and retail
IS an incremental link. A link failure here is a FINDING: read the LNK codes and
fix the source.

Layout study uses `/OPT:NOREF /OPT:NOICF` to keep every COMDAT in the map, and
`/FIXED:NO` to emit the `.reloc` retail has (purely additive). The obj list goes
through a **response file** — VC5 `link` has a short argv limit under wine.
`link.exe` statically imports **`MSDIS100.DLL`** (the VC5 disassembler, only
used by `/dump /disasm`); `gruntz.tool.wine` provisions it into the prefix so
the linker loads at all.

### Reproducing archive pulls

`config/link_archives.tsv` lists the libraries of the link line in search
order. An archive holds the library rows of `config/retail/link_order.tsv`
whose band starts inside its spans. `gruntz link` packs them with LIB.EXE
into `build/exe/GRUNTZ.candidate.archives/` and names every library
explicitly; LINK decides which members to extract and when.

`python3 -m gruntz.graph.archives` replays the linker's library search
against the objects' symbol tables, without a linker, and names each archived
unit that would not arrive in retail's order. `gruntz link` writes the same
replay next to the image as `.pulls.tsv`: one row per load with the library,
the member, the symbol that pulled it and the object that asked for it. The
replay also predicts the import tables and counts the IAT slots that hold
retail's import. `--rename UNIT:OLD:NEW` replays as if a unit referenced
another symbol, which is how a suspected source difference is tested before
the source is touched.

`gruntz link --flat` keeps the library units on the command line, and
`--plan F --out build/exe/control.EXE` links another plan beside the
candidate.

Use `gruntz walls initializers --linked build/exe/control.EXE` to check the
resulting startup sequence against retail. See
[data attribution](../matching/data-attribution.md) for the limits of this check.

### The library set (and the two libs the toolchain lacks)

Every library is named on the link line, in the order of
`config/link_archives.tsv`. The objects' own directives (`cl /MT` writes
`-defaultlib:LIBCMT` + `-defaultlib:OLDNAMES`, MFC's headers add `nafxcw` and
the Win32 set) then name nothing new except `uuid`, `libcpmt` and MFC's
`wininet`, which load nothing. Two libraries are not in the toolchain: `mss32`
and `smackw32`, the RAD SDKs' import libraries.

`gruntz.graph.implib` writes them into `build/lib/` from the export tables of
the **DLLs themselves**, which `nix/runtime.nix` pins. Each export becomes one
member; its hint is its index in the DLL's name table. `LIB /DEF:` cannot
express a stdcall export: it derives the public symbol by prefixing an
underscore (`__imp___AIL_startup@0`, one too many) or, with the underscore
dropped in the `.def`, writes the wrong hint/name string.

`gruntz.tool.import_library` writes the members as linkers before Visual C++
5.0 SP3 did: one COFF object per import, without a `@comp.id`. The DLLs were
linked by LINK 4.20, and retail's Rich block counts no signed import object; a
library made with `link /IMPLIB` adds 30 of them, which also moves the PE
header. Retail's import table is the check: a name or hint in it that the DLL
does not have stops the link.

Result: the candidate's import table has the same 16 DLLs in retail's
descriptor order, the same imported-name set per DLL, and every named import
carries retail's hint. Descriptor order is the order in which the libraries
first deliver, so it follows from the library order. The order inside a DLL
is what the linker's `qsort` makes of the arrival order of the imports; see
[candidate linking](../vc5/linker-flags.md) § The linker's sorts.

The link carries a real **`.rsrc`**, compiled from source by the era resource
compiler: toolchain r3's RC.EXE 5.00.1472.1, driven by `gruntz tool rc` over
`src/Gruntz/Gruntz.rc` + the `.ico`/`.cur` files in `src/Gruntz/res/`. All 75
resources are source; nothing is extracted. `link.exe` (built-in `cvtres`) turns
the `.res` into the section, and `gruntz rsrc check` recompiles the `.rc` and
byte-compares every payload against the retail image, in both directions, so the
"this source produces those bytes" claim is re-proven on every gated run.

The `.map` is the deliverable that feeds
[`https://github.com/sushi-shi/gruntz-decomp/blob/b27b05deb249e4cacbb29f55f17b469ecfe56f26/docs/link-order-investigation.md`](https://github.com/sushi-shi/gruntz-decomp/blob/b27b05deb249e4cacbb29f55f17b469ecfe56f26/docs/link-order-investigation.md): each
function's link-assigned RVA and source object, which cross-referenced with the
retail RVAs recovers the original build order (intra-TU order = source-definition
order; cross-TU order = object link order).

## Generated vs. tracked

**Tracked:** `config/units.toml`, `config/retail/*` (the censuses, providers and
retail-derived evidence), `config/match_baseline.tsv`, `config/cleanliness/*`,
the `src/` sources with their label macros, `include/rva.h`, and the whole
`scripts/gruntz/` package.

**Generated (git-ignored):** `build/build.ninja`, `.ninja_log`/`.ninja_deps`,
and everything under `build/`.

| subdir | what it is | generated by |
|---|---|---|
| `gen/` | `claims/<unit>.tsv`, `bindings.tsv` (the serialized Model), `violations.tsv`, the delink data manifests, the data-access map + coverage artifacts, the fingerprint cache | the `labels`/`model`/`delink` edges and the verify gates |
| `objdiff/` | `base/<unit>.obj` (wine `cl`), `target-new/<unit>.c.obj` (delinked), `normalized/` (the comparison copies), `compare-new/objdiff.json` + `report.json` | the `cl`/`delink`/`normalize`/`project`/`report` edges |
| `delink/` | `named/` — raw per-symbol COFF objects straight out of vostok-delinker | the `delink` edge |
| `pdb/` | the synthesized PDB (`gruntz_named.pdb` + `.yaml`) | `gruntz.delink.pdb_synth` |
| `exe/` | `GRUNTZ.EXE` (a stable-named copy of `$GRUNTZ_EXE`), plus the candidate EXE/map/logs | `gruntz init` / `gruntz link` |
| `clangd/` | `compile_commands.json` + the lowercase include mirrors | `gruntz.graph.compdb` |
| `lib/` | the `mss32`/`smackw32` import libraries, written from the pinned DLLs | `gruntz.graph.implib` |
| `ghidra/` | the viewer payload (`knowledge.json`) and the project | `gruntz ghidra export` / `build` |
| `wineprefix/` | the Wine prefix with the MSVC 5.0 toolchain registered | `gruntz init` |

## Current status

Run `gruntz verify status` for live scores. `gruntz verify bank` writes the
match ledger and the README's derived score block; `gruntz verify readme` writes
the block alone. No build and no `gruntz match` writes either.
Do not maintain another score snapshot here or hand-edit between the markers.
