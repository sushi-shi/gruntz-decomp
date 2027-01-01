# Candidate linking

`gruntz link` links the candidate the way retail was linked. The command
lives in [scripts/gruntz/graph/link.py](../../scripts/gruntz/graph/link.py),
the library side of it in
[scripts/gruntz/graph/archives.py](../../scripts/gruntz/graph/archives.py),
and the libraries of the link line in
[config/link_archives.tsv](../../config/link_archives.tsv). Run
`gruntz link --help` inside `nix develop` for the options.

Compile matching and final-image matching are different checks. A function's
normalized COFF match does not establish final RVA placement, import binding,
or startup correctness. See [image comparison](../tooling/image-diff.md).

## The link line

```
/SUBSYSTEM:WINDOWS /BASE:0x400000 /INCREMENTAL:YES /FIXED:NO /OPT:NOREF /OPT:NOICF
<the libraries of config/link_archives.tsv, in order>
<the command-line objects of config/retail/link_order.tsv, in order>
gruntz.res
```

- **Objects.** The `cmdline` rows of `link_order.tsv` stand on the command
  line in sequence. Only these get incremental thunks and incremental padding.
  An object with no row is linked last and named in the output.
- **The precompiled header's source.** `StdAfx.cpp` makes the image the
  project's units start from (`/Yc`), and like every file of the project its
  object stands on the line. It holds nothing but default-library directives,
  so it leaves no byte in the image but one in
  [the count of unsigned objects](#the-count-of-objects), and its place on the
  line is inferred.
  `object_after` in the `[pch.*]` row of `config/units.toml`
  names the unit it stands behind; the place is the one its name has among the
  roughly alphabetical objects and decides nothing.
- **Archives.** The `lib` rows are packed into archives with LIB.EXE. An
  archive holds the rows whose band starts inside its spans in
  `link_archives.tsv`; members go in by band start.
- **Libraries.** Every library is named, in the plan's order. The objects'
  own `-defaultlib:` directives add only `uuid`, `libcpmt` and MFC's
  `wininet`, which are searched last and load nothing.
- **No `/ENTRY`.** Named, the entry point heads the linker's queue and
  LIBCMT's startup object arrives first. Left to `/SUBSYSTEM` it is queued
  after the command-line objects, where retail has it.
- **`/OPT:NOREF /OPT:NOICF`** are the incremental defaults, spelled out.
  `/OPT:REF` disables incremental linking (LNK4075).

`--exact` links copies of the objects that a generated table has told retail's
order, into an image of its own ([the exact link](../tooling/exact-link.md)).
`--flat` keeps the library units on the command line after the game's
objects. `--order F` and `--obj` link exactly the objects given, in that
order, without archives. `--plan F` reads another library plan.
`--no-incremental` and `--host-qsort` each remove one property of the
default link, to isolate it. The response file
`build/exe/GRUNTZ.candidate.objs.rsp` is the exact line of a build.

## How link 5.10 searches libraries

The replay in `gruntz.graph.archives` reproduces the `/VERBOSE` log of the
real linker load for load: library, member and the symbol that pulled it.

1. Undefined externals form one queue, in the order they first became
   undefined: command-line objects in order, each object's symbol table in
   order. A `/include:` directive queues its symbol ahead of the object's own
   symbols. The entry point is queued after the command-line objects.
2. Libraries are visited round-robin: the command line's in order, then each
   `/defaultlib:` in the order objects introduced them. The search ends when
   a full round loads nothing.
3. One visit walks the queue from its head and loads the member that defines
   each symbol the library's directory lists. What a loaded member leaves
   undefined joins the tail of the queue and is met later in the same walk.
4. A member of OLDNAMES.LIB defines the old name as an alias and queues the
   underscored name; LIBCMT supplies that on its next visit.

`.text` contributions are laid out in arrival order, so retail's `.text`
shows the whole sequence: the engine objects, every CRT and iostream member,
and the six-byte thunk of every import.

Two consequences carry the evidence:

- Inside one visit, arrivals are in queue order. An arrival that is older in
  the queue than the one before it began another visit, and inside one round
  another visit is another library. Every `order` row of the plan is such a
  boundary.
- A library that is requested from an object loaded after its turn in the
  round delivers in the next round. That fixes positions: `dinput`, `dsound`
  and `ddraw` deliver in the second round after `libcmt`, so they stand
  before the archives that request them.

`python3 -m gruntz.graph.archives` replays the plan against the current
objects and names every archived unit that leaves retail's arrival order.
`--link-order F` replays against another tree's rows, and
`--rename UNIT:OLD:NEW` replays as if an object referenced another symbol.
`gruntz link` runs the same replay and writes it to
`build/exe/GRUNTZ.candidate.pulls.tsv`.

## What the plan rests on

- **Names by path.** Retail's strings carry `C:\Proj\DDrawMgr`,
  `C:\Proj\DinMgr2`, `C:\Proj\Dsndmgr` and `C:\Proj\NetMgr` with the source
  files of each, which names four archives.
- **Boundaries by order.** The other archives are the visits retail's
  arrival order shows. The plan is the coarsest partition that reproduces
  it: two libraries that stood next to each other and delivered in queue
  order cannot be told from one. Their names are ours and say what the members
  hold.
- **Inferred names.** Where one visit holds the classes of two libraries
  Monolith shipped elsewhere (`CRegMgr` and `CRezMgr`, `CButeMgr` and
  `CDibMgr`), the plan splits it and uses those names. The split does not
  change the pull order.
- **Order that decides nothing.** `worldmgr`'s object asks for the three tile
  image sets in the order of their class records modulo 16 KB
  ([type records and thunks](comdat-order.md#type-records-and-thunks-the-address-of-the-class-modulo-16-kb)),
  so the order turns with any header in front of them. Retail has rect, uniform,
  pixel, the Claw of 1998-01-06 pixel, rect, uniform and the one of 1997-07-13
  uniform, pixel, rect: the three rotations of one class order, and three
  objects. The replay names them while our headers put the 16 KB border
  elsewhere.
- **Toolchain libraries by position.** `kernel32` to `shell32` deliver before
  MFC and in the order of the IDE's default library line. `oldnames` stands
  between `ButeMgr` and `dplayx`: its aliases for `chdir` and `strupr` are
  loaded after the last CRT request of `ButeMgr`, and the one for `access`
  only in the second round. There an alias shows its place: its object has an
  empty `.text` section aligned to 16, which an import stub behind it would
  have to start at. Retail's stub of `SetCurrentDirectoryA` (0x1937cc) follows
  `dplayx`'s (0x1937c6) without a gap, so no alias arrived between them.
  `_stat` in `RezMgr`, `_filelength` in `Dsndmgr` and `_getcwd` in
  `BattlezDlgCustom.cpp` have the underscore: with an old name there, no place
  of `oldnames` gives retail's order of the CRT members.
- **No `dxguid.lib`.** Retail defines its DirectX GUIDs in three objects,
  each block in SDK header order at the head of the object's `.rdata`:
  `DinMgr2.cpp` (`dinput.h`), `DDRAWMGR.CPP` (`ddraw.h`, then `d3d.h`) and
  `NetMgr.cpp` (`dplay.h`, then `dplobby.h`, without `IID_IDirectPlay`).
  Each of these files defines `INITGUID` ahead of its first include, so
  `objbase.h` turns `DEFINE_GUID` into a definition; `NetMgr.cpp` also
  defines `IDIRECTPLAY2_OR_GREATER`. The other objects of a library
  reference the GUIDs and so pull that member.

## The linker's sorts

link.exe sorts with `qsort` from the MSVCRT.DLL of its host, and some of its
comparators leave ties. The import contributions (`.idata$4`, `$5`, `$6`) are
sorted by the name of the library member they came from, so the imports of
one DLL compare equal and their order is whatever the sort makes of the
arrival order. Retail's tables are what the CRT of the time makes of it: the
middle element is the pivot, runs of eight or fewer are selection sorted.
Applied to the arrival order read from retail's thunks, that sort gives
retail's import order for every DLL.

Wine's msvcrt sorts ties differently. `gruntz link` therefore runs a copy of
link.exe (`build/tool/link510/`) whose `qsort` import is bound to
`qsort50.dll`, which the stock linker builds from LIBCMT.LIB's own `qsort`
member. Nothing else in the linker is changed. The replay applies the same
sort (`archives.import_tables`) and reports how many IAT slots hold retail's
import.

The incremental thunk table is not sorted at all: it is a walk over the
linker's hash table of external names, so its order follows the decorated
names of the functions ([the jump table](thunk-order.md)).

## The linker's clock

link.exe stamps the PE header with the present time. `gruntz link` runs it
with the wall clock frozen at the second in retail's header (1998-12-05
00:26:55 UTC): `libfaketime`, from `$GRUNTZ_FAKETIME_LIB`, is preloaded into
that one process, never into the wineserver. The candidate is then a function
of its inputs, and two links of the same objects are the same file.
`--host-clock` stamps the present time. Without the library the link still
runs and says that the stamp is not retail's.

## The count of objects

The `Rich` block in front of the PE header lists the tools whose objects the
linker was given, each with the number of its objects. link.exe makes it
(0x43e340) by walking the modules of every input, object files and loaded library
members alike, and counting equal values of the field that the symbol `@comp.id`
fills (0x45f4f1); without that symbol it is 0. In these links nothing else enters
the counts: ours are the command line's objects, the loads of the replay and the
resources, one for one.

| entry | retail | what has it |
| :-- | --: | :-- |
| 19/8034 | 12 | the members of `ddraw`, `dsound` and `dplayx` of the DirectX 6 SDK |
| 6/1668 | 1 | the resources, by `cvtres` |
| 0/0 | 1,057 | everything else |

cl 11.00 writes no `@comp.id`, and no member of LIBCMT, LIBCIMT, NAFXCW,
OLDNAMES, `dinput` or an import library of Windows has one. So the last entry
holds all of the game's objects and nearly all of the toolchain's. A library
member always leaves the bytes or the storage of the symbol that loaded it, but
for the aliases of `OLDNAMES.LIB` and `atlssup` of LIBCMT. So an object that is
counted and not seen in the image is one of those or a source file's.

The other builds linked with link 5.10 have the block, too; link 5.00 and 5.02
write none:

| build | 0/0 | against retail |
| :-- | --: | :-- |
| demo, 1998-12-05 | 1,043 | without `fecmgr`, `smackmgr` and the twelve members of `smackw32.lib` |
| demo, 1999-01-26 | 1,044 | the same, and `_mbslen` of LIBCMT |
| 1.01, 1999-01-26 | 1,058 | with `_mbslen` of LIBCMT |

Both differences are whole: every other object is in all four. It also shows that
the import library of Smacker had one object for each import, as ours has.

## What the sizes of the sections follow from

- A section of a command-line object gets a fifth of its length behind it, free
  for the next incremental link.
- The virtual size of `.reloc` is a fifth above an estimate, not above what the
  section holds: link.exe counts the objects' absolute relocations, and those
  that name an absolute symbol count though they leave nothing in the image. cl
  writes one for each `fs:[0]` of an exception frame (`__except_list`).
- The fields of the PE header that can differ from retail's while functions are
  below 100 all restate a section's size or place: the entry point, the size of
  the relocation directory and the virtual sizes. The checksum is 0 in both.

## Limits

Do not infer original source ownership from proximity alone, fabricate padding
to force addresses, or equate identical COMDAT selection with arbitrary
identical-code folding. Retail instructions, relocations, and independently
identified contributions constrain those decisions.
