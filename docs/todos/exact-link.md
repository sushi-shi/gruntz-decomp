# Exact link: open causes

What still separates the linked candidate from retail, by cause. Measure with
`gruntz link && gruntz verify link-tier --segments --tsv build/link-segments`
([candidate-image checks](../tooling/image-diff.md)); how the link line is
built is in [candidate linking](../vc5/linker-flags.md). Remove an item when
the report no longer shows it.

What only a name or chance decides is told to a second link,
`gruntz link --exact`, by a generated table
([the exact link](../tooling/exact-link.md)). This page is about the source:
every item here that is recovered takes rows out of that table.
`gruntz exact marks --source` lists, per object, what no row can say, and
`gruntz link --matched` shows what would still differ if every function
matched.

## Link line

- Three archive boundaries of `config/link_archives.tsv` are marked weak, and
  which archive holds `wwdgrid` is not decided. None of this changes the
  image; it is open only as a statement about retail's libraries.
- The headers differ from retail's only where they restate a segment's size or
  place. With every function matched the image is retail's, every byte.
- Seven boundaries between library objects, and `StdAfx.cpp` on the line, are
  inferred: no byte shows them, and the `Rich` block only counts them
  ([which, and what could stand in for one](cleanup-proposals/link-residue.md#objects-that-leave-no-boundary)).

## Names: the jump table

The incremental jumps are in the order of the functions' decorated names
([the rule](../vc5/thunk-order.md)). The same functions have jumps in both
images, so what is open is the names. `gruntz verify thunk-order` lists the
ones retail's order refutes; `names.tsv` carries the verdict in its `thunk`
column. Each jump that moves also moves every call and every vtable slot that
goes through it.

- Settled by several classes at once, and only the source has to change: some
  300 functions of the game states, the logics, the status bar items, the
  windows and the dialogs, listed with their original names in
  [jump-table-names.md](cleanup-proposals/jump-table-names.md).
- Members that several classes repeat and whose name is not found yet are the
  most useful to work on: `GetTypeTag`, `Archive`, `RestoreDisplay`,
  `SetupImage` and `Setup` of the status bar items. The last table of the
  summary has the present list, and `--signatures F --names words.txt` tries a
  word list on all classes at once.
- A function whose name does not fit has a `thunk` row in
  `config/exact/link-marks.tsv`. The row goes away with the name.

## External symbols

Retail's table held 12,330 to 12,378 external names, and ours is inside that
range (`gruntz verify thunk-order --externals`). The joint check of the names in
[jump-table-names-families.md](cleanup-proposals/jump-table-names-families.md)
narrows it to 12,373 to 12,378, which would be some 20 more than we have.

- So nothing asks for more statics. Over a hundred globals have external linkage
  although only their own file uses them (`linkage` `extern`, `declared` `0` in
  `config/reviews/globals.tsv`); made static together they would leave the range.
- If names are missing, the first place to look is a file whose variables we
  hold as statics although either linkage compiles alike, such as the 24 of
  `SF.cpp`. The image does not say which, and the `.bss` order does not change
  with the linkage.

## Source: what the objects ask the libraries for

The order in which the linker loads library members follows the objects'
undefined symbols. `python3 -m gruntz.graph.archives` names the archived
units that leave retail's arrival order, and `--rename UNIT:OLD:NEW` replays
a change before it is made. 446 of the 456 IAT slots hold retail's import. The
exact link's `mention` rows hold what is left, all 456 with them:

- `battlezdlg` references `EnableWindow` (through `CWnd::BeginModalState`) ten
  slots later than retail: the two inline virtuals stand two functions later
  in the object since the game is compiled from its precompiled header (see
  below). The same object asks for MFC's `CObject` behind `CBrush`, by the order of
  their type records, so `objcore` arrives behind `wingdi`.
- `worldmgr` asks for the three tile image sets in the order of their class
  records.
- Spellings the arrival order does not decide, because either gives retail's
  order: `_chdir` and `_getcwd` in `fecmgr`, and each `stricmp` call.
  `customworlddialog` asks for `getcwd` by its old name, as it does for
  `chdir`: the alias object of `oldnames.lib` leaves no byte, and the count of
  objects in the `Rich` block needs one such object since `CControlMgr` is one
  file (inferred: the count fits, the place is the likeliest of three).

## Source: preludes and precompiled headers

Each project compiled its sources behind its own prelude, and most of them
from a precompiled header. Both are part of the source: the prelude decides
how many names stand in front of every function
([names in front](../vc5/names-in-front.md)), and a precompiled header decides
where the inline bodies of its classes are written
([pattern](../vc5/patterns/precompiled-header-inlines-are-emitted-last.md)).
`config/units.toml` holds what is built ([build system](../tooling/build-system.md)).
Monolith's surviving project files compile a static library with `/YX` and
an MFC application with `/Yu"stdafx.h"`, both with
`/D "WIN32" /D "NDEBUG" /D "_WINDOWS"` and without `_MBCS`.

| project | built | evidence | open |
| --- | --- | --- | --- |
| Gruntz (the command-line objects) | `/Yu` from `Gruntz/StdAfx.h` | retail has `CUserBase`, `CUserLogic` and `BuildLogicTypeTable` (`actionarea`), `CGameApp` (`gruntzapp`), `CGameWnd` (`gruntzwnd`), `CButeMgr` with its iostream and zTools bases (`chatbox`), `CRegMgr` (`winapicdrom`), `CWaitCursor` (`battlezdlgcustom`), `CPlane` (`actionoptions`), `CWorldMgr` (`gruntzmapmgr`), `CDynamicMgr` (`compconai`), `CTimer::Archive` (`grunt`), `CAni::RecordAt` and `PtInRect` (`gruntbehavior`) behind the unit's own functions; no function of the game calls `_mbscmp`, which an inline `CString::Compare` would under `_MBCS`. [Its MFC lines](../vc5/project-settings.md#what-the-preludes-read) | 25 to 34 KB of inline bodies are missing in the headers that the units read behind it, which keeps `CWnd::EndModalState`, `CRgn`, `CImage` and `CPlane::GetValue` out of retail's places |
| lith (`basehash`, `baselist`, `dprintf`, `virtlist`) | `Lith/StdAfx.h`: `windows.h` and `lithtypes.h`, no MFC, no precompiled header | the sources include `"windows.h"`; with these names in front and none of ours all thirteen `basehash` bodies are exact, inside the one run of eight counts in 512 that has all of them | the lith headers read `lithtypes.h` themselves in the source; here only lith's own units get its seven names |
| Dsndmgr, the MIDI manager, DDrawMgr (`dirsurf`, `ddrawmgr`, `ddrawmgrreporterror`, `fileimage`, `imagepolyclip`, `dirpal`), `cimage`, `font`, the menu units | `/YX` | the unit's own header classes stand behind its functions in retail (`CMidi`, `CDirectDrawSurface`, `CRenderState`, `CMenuItem`, `CAnimatedMenuItem`, `CMenuPage`, `SoundTask`), and with every header precompiled the object has that order; no function scores lower | whether it was `/YX` or `/Yu` with a `stdafx.h` that named the library header: both give this object |
| the world framework (the units of `Wap` and `Wwd`) | `/YX` | the inline bodies of the unit's header classes stand in class order behind its functions in retail, and ours have that order since the classes define them inline | |
| NetMgr | `/YX` | `ProviderName` and the destructors of `CNetService`, `CSession` and `CPlayer` stand behind the last plain function, in class order | |
| DinMgr2 | `/YX` | the inline members of the device classes stand behind the last plain function | |
| ButeMgr | its surviving `stdafx.h`, no precompiled header | with its own header precompiled `butemgr` loses order; the surviving source has a `stdafx.cpp`, so `/Yu"stdafx.h"` with MFC alone | the object is the same either way |
| dibmgr | its surviving `stdafx.h` | the file; all 25 functions of `dib` are exact with 266 to 270 names more | the headers of 1998 |
| RezMgr and RegMgr (their surviving `stdafx.h`), CryptMgr, zTools, zlib, the fader library | no precompiled header | no object of theirs shows either order, and no function of theirs is a witness | |

- A project's precompiled header is compiler state beyond the order: six
  unchanged functions of the game turned exact with it and eight others
  left 100, all of them functions that also change with the count of names
  in front. `gruntz names-in-front` takes them.
- The deleting destructor in front of a destructor is written by the class:
  [where cl puts it](../vc5/comdat-order.md#the-scalar-deleting-destructor).

## Source: what the objects contain

- The three functions retail's thunks to `0x0bd4c0`, `0x0bd4e0` and
  `0x0e57d0` name have no caller. The two empty ones (`Multi.cpp`) and
  the save-slot query (`Archive_Save.cpp`) carry placeholder names, and the
  query's flag read is not retail's: retail loads the flag dword and masks
  it to a byte.
- Order inside an object. No `.cpp` defines its labelled functions or its
  initialised data out of retail's order (`gruntz verify tu-order`). What the
  report still counts is emitted by the compiler, not placed by a definition:
  - In `gruntzmgr` 10 functions are left. The precompiled ones (`CGameMgr`'s
    destructors, `CRgn`, `CRect::SetRect`, `CObject::operator delete`) stand
    later than retail's, which says that retail's unit had more inline bodies
    in front of them
    ([the rule](../vc5/patterns/precompiled-header-inlines-are-emitted-last.md)).
    `CGruntzMgr::IsValid` and three
    members and the destructor of `CMulti` are inline in their classes.
  - Inline members, deleting destructors and vtables. cl emits them behind
    the function that first needs them, classes in definition order and the
    members of a class in declaration order. They stand elsewhere where a
    function is inline in ours and out of line in retail or the reverse,
    where another function needs them first, or where the class came from
    a precompiled header that the build does not have: `worldmgr`,
    `gruntzmgr`. In `serialobjectfactory` six constructors that retail emits
    among the inline members of their classes are `.cpp` definitions.
  - RTTI records stand in the order of the compiler's own addresses modulo
    16 KB ([the rule](../vc5/comdat-order.md#what-retails-order-tells)):
    `serialobjectfactory` (254 records), `gruntzmgr`, `gruntzstatusbar`,
    `battlezdlg`, `actionarea`. The address is the sum of the declarations in
    front, so only the original headers give retail's order.
  - Constants retail has inside the FP literal pool are named `const`
    objects, which cl emits in front of every literal: the four slope
    constants of `grunt`, `g_wallHalf` and `g_negativePi` (`imagepolyclip`).
    `g_titleBuf` (`helpstate`) and `g_usingCmdDelay` (`multistartdlg`) stand where a string literal of
    the function that uses them would.
  - `zbitsetctdt`: retail has the constructor's `" ,-"` literal in front of
    `zBitSet::defcap` in `.data`; ours has `defcap` first although it is
    defined behind the constructor.
- Functions kept from another object than the unit whose retail band holds
  them:
  * `ambientsoundmgr` from `bootystate` (`CGruntzMgr::GetRandomNumber()`,
    `0x00cd00`), `gruntcombat` from `gruntzmgr` (`CSoundMgr::GetSound`,
    `0x05b7e0`), `gruntbehavior` from `aniadvancecursor` (`CAni::RecordAt`,
    `0x06b270`), `play` from `gruntmgr` (`CPlane::GetValue`,
    `0x0d53a0`). In each a function of the first unit calls the inline member in
    retail and holds it expanded in ours.
- `.bss`: storage retail keeps that no retail instruction reads or writes, so
  no global can be given to it. `gruntz exact marks --source` lists it. Two
  kinds:
  - Inside an object, where a name would stand: 4 KB behind `g_chatMessage`
    (the size of four more wire packets) and 1,276 bytes behind the byte
    `NetDlgSessionStop` clears (`multi`), some 1,028 and 1,161 in `multimgr`,
    1,088 behind `g_advanceListBuffer` (`multiplayer`). cl 5.0 keeps the storage of a
    `static` that nothing uses and drops only its symbol, so unused statics of
    the original leave exactly this.
  - Behind the whole section of 25 objects and its free fifth, 8-aligned: 128
    bytes in fifteen of them (`attract`, `checkpointdlg`, `gruntcombat` and others),
    24 to 32 in fifteen, both in five. No longer last variable gives these
    distances, for the free fifth would grow with it: it is another
    uninitialised section. Ten of the fourteen units that include `Multi.h` have
    the smaller one.

  The other builds of the game can say what they were. Until then the lengths are
  told as `room` rows; no row may become a fake global in the source.
- Order inside an object: `gruntz verify bss-order`. The nine
  `CDirection` header statics are out of retail's order in every unit,
  so their names are not the original ones.

## Not started

- **The stock linker.** The candidate is linked by a copy of `link.exe` whose
  `qsort` import is bound to LIBCMT's. The untouched file on the MSVCRT.DLL of
  its time, selected for that one program in the Wine prefix, would give the
  same tables.
- **Banked link figures.** The segment report gates nothing. The counts that
  are right already (header fields, `Rich` counts, imports, resources, the
  number of jumps) could be held by the link tier, and so could the two
  numbers of the exact link: rows told, bytes that differ thing by thing.
- **An exact target in the clean source tree.** Its build is a plain
  `/INCREMENTAL:NO` link with every library unit on the command line. It has
  the import libraries of the candidate; the link line, the archives, the
  clock, the bound `qsort` and the exact link's table are missing.

## Wrong referents behind equal bytes

Byte-equal functions whose masked fields name something else than retail's:

- None known. `gruntz verify link-tier --segments` lists any that appear.

## Labels

- Seven rows of `config/retail/functions_static_libs.tsv` are still `AMBIG`
  (two `TrailDown3` labels inside `memcpy` and `memmove`, a label inside
  `__nan2`, four per-member `$E` initializers of nafxcw). No game function
  references them; `gruntz verify library-labels` fails if one ever does.
