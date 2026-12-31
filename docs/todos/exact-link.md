# Exact link: open causes

What still separates the linked candidate from retail, by cause. Measure with
`gruntz link && gruntz verify link-tier --segments --tsv build/link-segments`
([candidate-image checks](../tooling/image-diff.md)); how the link line is
built is in [candidate linking](../vc5/linker-flags.md). Remove an item when
the report no longer shows it.

## Link line

- Three archive boundaries of `config/link_archives.tsv` are marked weak, and
  which archive holds `wwdgrid` is not decided. None of this changes the
  image; it is open only as a statement about retail's libraries.
- The headers differ from retail's only where they restate a segment's size or
  place. The `Rich` block has retail's counts with `StdAfx.cpp` on the line,
  which is inferred: the count says that one more unsigned object was linked,
  and that it left no byte.
- When `gruntzmapmgr`, `gruntzmgrcmd` and `gruntzmgrtick` are merged into
  `gruntzmgr` (below), the line has three objects fewer than retail's count
  again. Objects that leave nothing in the image are the only candidates.
  `OLDNAMES.LIB` gives one for each old CRT name an object uses: `getcwd`
  (`customleveldlg`, `customworlddialog`, `feccrypt`), `filelength`
  (`dsndmgr`) and `stat` (`rezmgr`) are spelled with the underscore in ours,
  and the arrival order allows either spelling.

## Names: the jump table

The incremental jumps are in the order of the functions' decorated names
([the rule](../vc5/thunk-order.md)). The same functions have jumps in both
images, so what is open is the names. `gruntz verify thunk-order` lists the
ones retail's order refutes; `names.tsv` carries the verdict in its `thunk`
column. Each jump that moves also moves every call and every vtable slot that
goes through it.

- Settled by several classes at once, and only the source has to change:
  * `DoDataExchange`, `OnInitDialog`, `OnOK` and the `OnDrawItem`,
    `OnMeasureItem` and `OnTimer` handlers of the dialogs are `protected`, as
    ClassWizard writes them;
  * `OnKeyDown` and `OnChar` of the `CState` classes take `(int, long)`;
    `OnLButtonDown`, `OnRButtonDown` and `OnMouseMove` take
    `(unsigned short, int, int)`;
  * `CPlay::LoadLevelSounds`, `LoadGameSounds`, `LoadLevelImages`,
    `LoadGameImages` and `DrawCustomLevelBanner` are `protected`.
- Members whose name or parameter types are wrong in every class that has
  them, the most useful to find: `GetTypeTag`, `SerializeDispatch`,
  `FireActivation`, `RegisterActs`, `Render` of the status bar items,
  `ReleaseResources`, `GetStateId`, `EnterState`, `LeaveState`,
  `RestoreDisplay`, `RestoreGraphics`, `Refresh`. The summary's last table
  has the present list.
- Names that cannot be found would have to be told to the linker, as
  `names-in-front.tsv` tells the compiler: a generated table (function,
  bucket) applied to copies of the objects, whose symbol tables get a spelling
  that hashes right. Nothing of a function's name is stored in the image, so
  the link would still do all layout. Not tried. Only symbols defined in
  command-line objects may be renamed, and the order of each symbol table has
  to stay, because the library search follows it.

## External symbols

Retail's table held 12,330 to 12,378 external names; ours holds 87 to 135
more (`gruntz verify thunk-order --externals`). The library members are the
same and every function of the command-line objects has its jump, so the
surplus is data, or functions of the archived objects.

- 105 globals have external linkage although no header declares them and only
  their own file uses them (`linkage` `extern`, `declared` `0` in
  `config/reviews/globals.tsv`; `cheatmgr`, `videoconfig`,
  `customworlddialog`, `dircellmethods` and the error-text buffers of the
  libraries have the most). `static` on them alone would close the gap. The
  image does not say which of them were static; the `.bss` order does not
  change with it.

## Source: what the objects ask the libraries for

The order in which the linker loads library members follows the objects'
undefined symbols. `python3 -m gruntz.graph.archives` names the archived
units that leave retail's arrival order, and `--rename UNIT:OLD:NEW` replays
a change before it is made. 446 of the 456 IAT slots hold retail's import.

- `imageset1`, `imageset2` and `imageset3` arrive in another order than
  retail's (`imageset2`, `imageset1`, `imageset3`): `gamelevel` mentions
  `CUniformTileImageSet::Parse` before the members of `CRectTileImageSet`.
- `dialogs` references `EnableWindow` (through `CWnd::BeginModalState`) ten
  slots later than retail: the two inline virtuals stand two functions later
  in the object since the game is compiled from its precompiled header (see
  below).
- Spellings the arrival order does not decide, because either gives retail's
  order: `_getcwd` in `customworlddialog`, `_chdir` and `_getcwd` in
  `feccrypt`, and each `stricmp` call.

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
| Gruntz (the command-line objects) | `/Yu` from `Gruntz/StdAfx.h` | retail has `CUserBase`, `CUserLogic` and `BuildLogicTypeTable` (`actionarea`), `CGameApp` (`gruntzapp`), `CGameWnd` (`gruntzwnd`), `CButeMgr` with its iostream and zTools bases (`chatboxowner`), `CRegMgr` (`winapicdrom`) and `CWaitCursor` (`customleveldlg`) behind the unit's own functions; no function of the game calls `_mbscmp`, which an inline `CString::Compare` would under `_MBCS` | what else the header held: `dialogs` has `CWnd::BeginModalState` and `EndModalState` two functions later than retail (and with them the import slot of `EnableWindow`), `fontconfig` has `CPen::~CPen` at the end and `triggermgrhittest` one inline accessor later, where retail has them in place |
| lith (`basehash`, `baselist`, `dprintf`, `virtlist`) | `Lith/StdAfx.h`: `windows.h` and `lithtypes.h`, no MFC, no precompiled header | the sources include `"windows.h"`; with these names in front and none of ours all thirteen `basehash` bodies are exact, inside the one run of eight counts in 512 that has all of them | the lith headers read `lithtypes.h` themselves in the source; here only lith's own units get its seven names |
| Dsndmgr, the MIDI manager, DDrawMgr (`dirsurf`, `ddrawmgr`, `ddrawmgrerror`, `fileimage`, `imagepolyclip`, `dirpal`), `cimage` and `cremusnode`, `font`, the menu units | `/YX` | the unit's own header classes stand behind its functions in retail (`MidiSequence`, `CDDSurface`, `CRenderState`, `CMenuItem`, `CAnimatedMenuItem`, `CMenuPage`, `SoundTask`), and with every header precompiled the object has that order; no function scores lower | whether it was `/YX` or `/Yu` with a `stdafx.h` that named the library header: both give this object |
| the world framework (`gamelevel`, `wwdobjmgr`, `wwdfactoryobject`, `imageset3g`, `levelplane`, `ddrawsubmgr`, ...) | no precompiled header | mixed: with every header precompiled `gamelevel` gains 15 functions in retail's order and `levelplane` 2, `wwdfactoryobject` loses 4 and `ddrawsubmgr` 4 | see the deleting destructor below |
| DinMgr2, ButeMgr | no precompiled header | with every header precompiled `dinmgr2` and `butemgr` lose order | |
| dibmgr | the MFC prelude | the surviving `stdafx.h` is `afxwin.h` and `afxext.h`; behind it without `_MBCS` no `CDib` function gains, with `_MBCS` three gain and two others are lost; all of `dib` is exact only some twenty names below that | the prelude and the headers of 1998 |
| NetMgr, RezMgr, RegMgr, CryptMgr, zTools, zlib, the fader library | unchanged | no object of theirs shows either order, and no function of theirs is a witness | |

- A project's precompiled header is compiler state beyond the order: six
  unchanged functions of the game turned exact with it and eight others
  left 100, all of them functions that also change with the count of names
  in front. `gruntz names-in-front` takes them.
- The deleting destructor in front of a destructor. Where retail has it at
  the end of an object, behind the inline virtuals of the class
  (`CGameLevel` in `gamelevel`, `CAttract` in `gruntzmgr`), the destructor
  is an inline one that only the deleting destructor needs: cl writes that
  pair, and ours defines the destructor in a `.cpp`. In the world
  framework's objects the group is different: the virtuals stand in vtable
  slot order with the deleting destructor in the destructor's slot and the
  destructor behind it (`IsLoaded`, `GetClassId`, deleting destructor,
  destructor, `IsReady` for each class of `ddrawsubmgr`;
  `CUniformTileImageSet` and `CRectTileImageSet` in `gamelevel`). The pinned
  cl writes the deleting destructor behind the last declared member under
  every flag set, precompiled header mode and source form tried, so either
  the functions are `.cpp` definitions in slot order and the deleting
  destructor is placed by something not found, or those libraries were
  compiled by another front end.

## Source: what the objects contain

- The three functions retail's thunks to `0x0bd4c0`, `0x0bd4e0` and
  `0x0e57d0` name have no caller. The two empty ones (`FileStream.cpp`) and
  the save-slot query (`SaveGame.cpp`) carry placeholder names, and the
  query's flag read is not retail's: retail loads the flag dword and masks
  it to a byte.
- Order inside an object. No `.cpp` defines its labelled functions or its
  initialised data out of retail's order (`gruntz verify tu-order`). What the
  report still counts is emitted by the compiler, not placed by a definition:
  - Inline members, deleting destructors and vtables. cl emits them behind
    the function that first needs them, classes in definition order and the
    members of a class in declaration order. They stand elsewhere where a
    function is inline in ours and out of line in retail or the reverse,
    where another function needs them first, or where the class came from
    a precompiled header that the build does not have: `gamelevel`,
    `ddrawsurfacemgr`, `wwdobjmgr`, `gruntzmgr`. In
    `serialobjectfactory` six constructors that retail emits among the inline
    members of their classes are `.cpp` definitions, and `CTileTrigger` is
    defined in `UserLogic.h`, in front of every other logic class.
  - Retail has the deleting destructor, with the inline virtuals of the
    class, directly in front of a destructor the unit defines: two different
    things, both under the precompiled headers above.
  - RTTI records follow a table walk that changes with the declarations in
    front of it: `serialobjectfactory` (254 records), `statusbarmgr`,
    `dialogs`.
  - Constants retail has inside the FP literal pool are named `const`
    objects, which cl emits in front of every literal: the four slope
    constants of `grunt`, `g_wallHalf` and `g_negativePi` (`imagepolyclip`),
    `g_volumePercentUnitScale` (`ddrawsubmgr`). `g_titleBuf` (`helpstate`)
    and `g_usingCmdDelay` (`multistartdlg`) stand where a string literal of
    the function that uses them would.
  - Definitions inside another unit's band: the nine direction statics and
    `g_versionRect` at the end of `mapmgr` head `menustate`; `g_colorNames`
    and `g_difficultyNames` (`play`) head `gruntzplayer`;
    `g_battlezRouteBlockedMask` (`battlezmapconfig`) is used only by
    `battlezunitstep`, the next object; `g_typeCounter` (`hazardlogic`) lies
    between `deferr` and `blowfish`.
  - `zbitsetctdt`: retail has the constructor's `" ,-"` literal in front of
    `zBitSet::defcap` in `.data`; ours has `defcap` first although it is
    defined behind the constructor.
- Functions kept from another object than the unit whose retail band holds
  them:
  * `gruntzmapmgr` from `gruntzmgr`: retail's `gruntzmgr` object begins at
    `0x0826a0` with its nine initializer pairs (startup slots 660 to 668) and
    runs to `0x093ce7`. `link_order.tsv` gives `0x082430..0x085db7` to
    `gruntzmapmgr`, whose object ends with `CGameLevel::LookupTile` at
    `0x082673`, and lists `gruntzmgrcmd` and `gruntzmgrtick` as objects of
    their own although `HandleCommand` and `PerFrameTick` stand inside the
    same object. The band rows are to be corrected and the three units
    merged.
  * `ddrawsubmgr` from `ddrawsurfacemgr`, `wwdfactoryobject` from
    `wwdobjmgr`, `imageset3g` from `gamelevel`: the earlier object stores the
    vtables through inline constructors, so cl 5.0 gives it the vtable and
    the scalar deleting destructor, and the linker keeps the first copy.
    Retail has every one of these `??_G` directly before its destructor, in
    the later band, and none behind the function that stores the vtable
    (`CGameWorld::Init` is followed by `Cleanup`). `CFileMem` and
    `CFileMemBase` stand complete and in class order at
    `0x157850..0x157a7f`, the members our headers define inline between the
    ones `DDrawSubMgr.cpp` defines, so one object defines all of them.
    Compiling both files as one object does not give retail's order either:
    `??_G` still follows the first function that needs the vtable. The same
    difference shows inside single objects (112 of 289 paired `??_G` are out
    of retail's order), so the open question is where cl emits `??_G`, not
    which file holds the functions.
- `.bss`: storage retail keeps that no retail instruction reads or writes,
  so no global can be given to it:
  * `multi`: `0x2477e0..0x2487e0` behind `g_netChatPacket` (the size of four
    more wire buffers), `0x2487e1..0x248ce0` behind the byte
    `NetDlgSessionStop` clears, and about 130 bytes behind
    `g_ackThrottleDeadline`;
  * `netsessionmgr`: `0x24a4a8..0x24a8a8` before `g_netGruntRecMsg` and about
    1,160 bytes behind `s_freeList` of `CPtrListPool<GruntRec>`;
  * `netcmdslot`: `g_sequenceListBuffer` has `0x480` bytes to the next global
    (ours is `0x40`), and about 130 bytes follow the unit's last global;
  * about 100 bytes at the end of the block of `attractstate`,
    `checkpointdlg`, `tilescan`, `gruntcombat`, `brickzload`, `multihelpdlg`,
    `hazardlogic` and `droppedobject`, which `utils`, `tiletriggercontainer`
    and `gruntvoice` do not have.

  An object's block is its size plus a fifth (link 5.10's incremental
  allotment), which gives the sizes above. Several globals stand in another
  object's block than the unit that defines them (`NetLobby::g_curDlg`,
  `g_cfgWord` and `g_logFile` in `gruntzmgr`'s). Order inside an object:
  `gruntz verify bss-order`; the nine `GruntDirectionCell` header statics are
  out of retail's order in every unit, so their names are not the original
  ones.

  That storage is the whole difference in the size of `.data`. cl 5.0 keeps
  the storage of a `static` that nothing uses and drops only its symbol, so
  unused statics of the original leave exactly this. The other builds of the
  game can say what they were. Without such a witness the storage can be told
  to the linker: a generated table with the length of each object's `.bss`
  section and the offsets of its symbols, applied to copies of the objects.
  No row may become a fake global in the source.

## Not started

- **A forced link as a diagnostic.** Copies of the objects with their COMDAT
  sections and `.bss` symbols in retail's order, linked beside the candidate.
  What still differs then is content, not order. The rows are generated from
  the segment report, never written by hand, and nothing of it enters the
  candidate.
- **The stock linker.** The candidate is linked by a copy of `link.exe` whose
  `qsort` import is bound to LIBCMT's. The untouched file on the MSVCRT.DLL of
  its time, selected for that one program in the Wine prefix, would give the
  same tables.
- **Banked link figures.** The segment report gates nothing. The counts that
  are right already (header fields, `Rich` counts, imports, resources, the
  number of jumps) could be held by the link tier.
- **An exact target in the clean source tree.** Its build is a plain
  `/INCREMENTAL:NO` link with every library unit on the command line. It has
  the import libraries of the candidate; the link line, the archives, the
  clock and the bound `qsort` are missing.

## Wrong referents behind equal bytes

Byte-equal functions whose masked fields name something else than retail's:

- `CBattlezDlgCustom::DoDataExchange` and `FillCustomLevelList`: the unwind
  funclet of the `CWaitCursor` local is three bytes shorter than retail's
  (`lea ecx,[ebp-0xc]` against retail's `lea ecx,[ebp-0x520]`), so the frame
  handler behind it sits three bytes earlier.

## Labels

- Seven rows of `config/retail/functions_static_libs.tsv` are still `AMBIG`
  (two `TrailDown3` labels inside `memcpy` and `memmove`, a label inside
  `__nan2`, four per-member `$E` initializers of nafxcw). No game function
  references them; `gruntz verify library-labels` fails if one ever does.
- `config/retail/data_static_libs.tsv` names CRT data with placeholder
  `??_7CrtDataPtr_<rva>@@6B@` labels and a `vtable` census kind
  (`0x216450` is the pointer the candidate links as
  `__pMyUnhandledExceptionFilter`).

## The report

- The two `$E` helpers of each of `zbitsetctdt`, `zvecctdt`, `ptctdt`,
  `ehling` and `ehctdt` are counted on both sides instead of paired: the
  units' `link_order.tsv` rows carry no `xcu:` slot for the report to pair
  them by. Retail's slots 1486 to 1490 are theirs, in that order; the row of
  `typekeycoll` carries `xcu:1486`, although that object has no initializer.
