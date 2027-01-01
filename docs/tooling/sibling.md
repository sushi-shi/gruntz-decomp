# Sibling builds: `gruntz sibling`

Other builds contain the same functions as retail `GRUNTZ.EXE`: the demos,
the 1.01 patch, the European and Polish releases, and the games Claw and Get
Medieval, which share the engine. [Other builds as evidence](../oracles/README.md)
describes them and what they prove. `gruntz sibling` answers, per function:

- which builds hold retail's bytes unchanged;
- which Gruntz builds hold a different version, where it is and how it differs;
- which builds contain the bytes that our own compiled object produces.

A second compiled version of one source is a constraint: one source has to
give both. A candidate that reproduces a later build's version but not
retail's shows which of the two it resembles.

## Setup

The programs are not in the repository. `config/siblings.toml` lists each
build by sha256, with a key, family (`gruntz`, `claw`, `medieval`), link date,
file name and size. The files are searched under a root you name once:

```sh
gruntz sibling --set-root /path/to/monolith-binaries   # repeat it for several
gruntz sibling status
```

`--set-root` writes `sibling_roots` into `gruntz/local.toml` of the
repository's git directory. That file is shared by every worktree and never
tracked; no tracked file holds a path of a machine. `$GRUNTZ_SIBLINGS`
(several roots: `a:b`) goes before it, and `--root DIR` before both. `gruntz
sibling root` prints the root in use, for a shell: `ls "$(gruntz sibling
root)/github"`.

`status` lists every configured build as found or missing. A root is walked
once; every file whose size equals a configured size is hashed, and the result
is kept in `build/sibling/index.json`. After adding files to a root, run
`gruntz sibling status --rescan`. The programs are read as data and never
executed.

To add a build, append a `[[build]]` entry; the file is then found by content
wherever it is under the root and whatever it is called. The reference is
always retail (`build/exe/GRUNTZ.EXE`) and is not listed.

## Verbs

| verb | answers |
| :-- | :-- |
| `gruntz sibling root` | the root(s) in use |
| `gruntz sibling status [--rescan]` | which configured builds were found |
| `gruntz sibling find <rva\|mangled-name>` | one retail function across every build |
| `gruntz sibling census [--unmatched] [--tsv PATH]` | every labelled function (or only MAX < 100) across every build, and the counts per build |
| `gruntz sibling diff <rva\|mangled-name> <build> [--at ADDRESS]` | retail's version beside that build's, as normalised disassembly |
| `gruntz sibling check <unit> [--function NAME]` | which builds contain the bytes our object for that unit compiles to |

Exit codes: 0 answered; 1 answered with a difference (a build is missing, the
function differs somewhere); 2 a prerequisite is missing.

The first `find`, `census` or `diff` compares every function with every build
and caches one table per build in `build/sibling/`. A table is recomputed when
the labelled extents change; `--refresh` forces it.

## What "same" means

A function's bytes are compared with the fields the linker fills left out:
the displacement of every call or jump that leaves the function, and every
four-byte value that is an address inside the image. A function with fewer
than 24 bytes outside those fields is `short` and is not compared.

`same` means those bytes occur in the build, at the address shown. It does
not say the masked call reaches the same function or the masked address names
the same global.

For Claw and Get Medieval nothing more is asked: a function is `same` or
`absent`.

## Where an object ends

Claw and Get Medieval were linked from the same library objects, pulled by
other references and so in another order. Two functions side by side in retail
that lie far apart or the other way round in one of these games stand in two
objects; functions that keep their distance in every build give no such
boundary. `CImageSet::Unload` follows the members of `CLogic` in retail and
stands behind `CAniMgr` in Claw, so `Dynamic.cpp` ends in front of it:

```sh
gruntz sibling find 0x151e20     # CLogic::Init      Claw 1997-07-13: 0xc8160
gruntz sibling find 0x151eb0     # CImageSet::Unload                  0xce2d0
```

Read it from functions found once, of more than a few dozen bytes. An inline
member proves nothing: another object may have kept the copy. What stands in
front tells the start of an object as well: `CWwdSpatialMgr::Init` has the small
`OnFound` of its grid in front of it everywhere, and in front of that the level's
moves in retail, the palette registry in the Claw of 1997-07-13 and the page in
the one of 1998-01-06. So `WwdSpatialMgr.cpp` begins with `OnFound`.

`find` compares bytes. A library function whose class has a member elsewhere in
the other game differs in one offset and is `absent`, though it stands there.
Compare the mnemonics and registers with every number left out, and the order
can still be read: the four callbacks of `LogicEventDispatch.cpp` read their
logic at another offset in Get Medieval, and behind them stands
`CMovingLogic::Move` in front of the initialisers of `UserLogic.cpp`, which retail
has the other way round.

The second test is the replay of the library search (`python3 -m
gruntz.graph.archives`): cut at the right places, each object is pulled by a
request of its own, in retail's order. It tells wrong cuts: `cimage`,
`worldmgr`, `dynamicmgr` and `plane`, cut in the middle, all leave the
order, while the cuts between classes in the world framework, `Font` and
NetMgr's nodes keep it.

## A different version in a Gruntz build

Functions keep their link order between builds. For a function with no
unchanged copy, the nearest unchanged neighbours on each side bound a gap in
both images, and the function starts inside the two gaps are paired. The
report says how the counterpart was placed:

- `anchored`: both neighbours predict the same start.
- `order`: the gap holds as many starts on each side, and the pairs that
  resemble each other all sit at equal positions.
- `similar`: paired by resemblance, keeping the order of the starts.

and classifies the difference from the two disassemblies:

- `same-mix`: both versions use the same multiset of mnemonics. The likely
  difference is register choice, operand order or instruction order.
- `changed`: the mnemonic multisets differ.
- `unplaced`: no counterpart was found. In a demo this is usually a function
  the demo does not have.

`differ` counts the instructions of the longer version that have no equal
partner in the other, comparing position-independent text.

A later build can contain a real source change. `same-mix` in a build linked
weeks later suggests a second compile of unchanged source; `changed` needs a
look at `gruntz sibling diff` before it is used as a constraint.

## Reading `diff`

Both listings are normalised: a branch inside the function shows its offset,
an address inside the image shows as `<abs>`, and a call or jump that leaves
the function shows `<fn 0xRVA>`, the retail address of its target, when the
target is a function this tool has placed in both builds, else `<?>`. Jump
tables stored after the code are left out. The mark between the columns:

| mark | meaning |
| :-- | :-- |
| (blank) | equal |
| `~` | equal apart from a branch offset or the callee |
| `\|` | different instructions |
| `<` `>` | present on one side only |

`--at ADDRESS` compares with the code at an address of your choice in that
build, for an `unplaced` function or a build of another game.

## Checking our own object

`gruntz sibling check <unit>` reads `build/objdiff/base/<unit>.obj`, masks
exactly the four bytes at every COFF relocation, and searches each function in
retail and in every build found. `--function NAME` restricts the search to
symbols containing NAME and prints the address of each hit. A function below
MAX 100 whose bytes occur in a sibling build but not in retail is marked:
the candidate reproduces that build's version.

`retail` in the list means the bytes sit at the function's own retail address.
With MAX below 100 that leaves only what the mask hides, a relocation target;
`gruntz walls diagnose` names it. `retail-elsewhere` means retail holds the
bytes at another address: a duplicate body, not this function.

## Limits

- The mask for a linked image is a guess made at every byte offset, not at
  instruction boundaries. A constant that happens to look like an image
  address is masked too.
- Function starts in a sibling build come from references and from fill
  between functions. A function that nothing references and that no fill
  precedes is missed, and its predecessor's extent then runs into it; a
  listing that ends in a second prologue shows this.
- Placement assumes unchanged link order between the bounding neighbours. A
  function moved to another place in the image is `unplaced`.
- Only functions with a sized label (`RVA`, `RVA_COMPGEN`, `RVA_DYNINIT`) are
  listed; the zlib rows of the baseline are not.
- Identical bodies cannot be told apart by content. The copy a neighbour
  predicts is taken; `find` shows the number of copies.
- Nothing here is symbol information. A counterpart is the code in the same
  place in link order, not a proven identity.
