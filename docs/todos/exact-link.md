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
- The incremental thunk table is in another order than retail's, and the
  link line does not move it: the order follows the decorated names. Thunks
  of scalar deleting destructors, whose name follows from the class name
  RTTI gives, stand in retail's relative order almost without exception;
  thunks of member functions with reconstructed names stand in it no more
  often than chance. So the table is a check on names, one function at a
  time, once the order the linker gives its symbols is read from `link.exe`.
  Until then `thunks.tsv` of the segment report lists both orders.

## Source: what the objects ask the libraries for

The order in which the linker loads library members follows the objects'
undefined symbols. `python3 -m gruntz.graph.archives` names the archived
units that leave retail's arrival order, and `--rename UNIT:OLD:NEW` replays
a change before it is made. The archived units arrive in retail's order and
every IAT slot holds retail's import.

- `actionarea` references `CMapStringToOb::Lookup` before
  `CString::operator=(const char*)`. Retail loaded MFC's `strcore.obj` before
  `map_so.obj`: LIBCMT's `memset` and `_mbscmp` arrive after `_mbsrev`. This
  is the precompiled header below, not a statement order.
- Spellings the arrival order does not decide, because either gives retail's
  order: `_getcwd` in `customworlddialog`, `_chdir` and `_getcwd` in
  `feccrypt`, and each `stricmp` call.

## Source: the precompiled header

Retail's `actionarea` object was compiled against a precompiled header, so
the game project used one; the build compiles every unit without.

- Evidence. Retail's `actionarea` object ends, behind its last own function
  and its template instances, with the inline virtuals of `CUserBase` and
  `CUserLogic` and with `CUserLogic::BuildLogicTypeTable`; the inline members
  of `CActionArea`, which the `.cpp` declares itself, follow its constructor.
  cl emits the inline bodies of a class there when the class comes from a
  precompiled header, and behind the first function that needs them when it
  does not ([pattern](../vc5/patterns/precompiled-header-inlines-are-emitted-last.md)).
- Control. `ActionArea.cpp` compiled with `/Yu` against a header that holds
  `UserLogic.h` and `LogicTypeTableInline.h` has retail's function order and
  retail's reference order (`operator=` before `Lookup`), and its 32
  functions are byte-equal to the plain compile.
- What it covers. Inline members a unit emits behind the function that needs
  them where retail has them at the end of the object. It is the first thing
  to test for every unit of the order item below.
- What it does not cover, by the same controls. Under `/Yu` the scalar
  deleting destructor of a class from the header stays behind the first
  function of the unit that stores the vtable, constructor or destructor, and
  goes to the end with the inline virtuals when only an inline constructor
  stores it. Neither puts it in front of a destructor the unit defines, and a
  unit that stores the vtable through an inline constructor still emits its
  own copy.
- Open. Which header each project precompiled and what it held; the build
  has no `/Yc` and `/Yu` edges. A precompiled header changes what the compiler
  has seen before a unit, so scores move with it.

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
    the precompiled header: `gamelevel`, `ddrawsurfacemgr`, `wwdobjmgr`,
    `menupage`, `gruntzwnd`, `gruntzmgr`, `actionarea` (there all of it is
    the precompiled header). In
    `serialobjectfactory` six constructors that retail emits among the inline
    members of their classes are `.cpp` definitions, and `CTileTrigger` is
    defined in `UserLogic.h`, in front of every other logic class.
  - Retail has the deleting destructor, with the inline virtuals of the
    class, directly in front of a destructor the unit defines. The pinned cl
    emits that group behind the destructor, under every flag set tried, and
    with the class in a precompiled header as well.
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
