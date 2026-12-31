# Exact link: open causes

What still separates the linked candidate from retail, by cause. Measure with
`gruntz link && gruntz verify link-tier --segments --tsv build/link-segments`
([candidate-image checks](../tooling/image-diff.md)); how the link line is
built is in [candidate linking](../vc5/linker-flags.md). Remove an item when
the report no longer shows it.

## Link line

- `dxguid.lib` stands on the line although retail did not link it. It goes
  when the objects below define their GUIDs.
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
a change before it is made.

Archived units out of retail's order:

- `typekeycoll` arrives in the second round. Only `movinglogic` asks for it
  (`WriteCurve(ostream&, const CMotionState&)`), and retail loads
  `movinglogic` after it. In retail it is the first arrival after libcimt, so
  an object loaded earlier references something it defines. `ptlook` and
  `bitarraystream` are reported with it and follow from it.
- `zbitsetctdt` references `zErrHandler::zErrHandler(const char*)` before
  `zBitSet::fixup`; retail loads `zbitsetfixup` before `ehctdt` and `ehsrch`.

References that differ from retail's objects. With all four changed, the
replay gives retail's arrival order for every CRT and iostream member and
every import thunk, and retail's import for every IAT slot:

| unit | references | retail's object references | evidence |
| --- | --- | --- | --- |
| `customworlddialog` | `__chdir` | `_chdir` (`chdir`) | `chdir.obj` arrives in LIBCMT's second visit, after OLDNAMES queued it |
| `gruntzmgr` | `__strupr` | `_strupr` (`strupr`) | `strupr.obj` arrives behind `chdir.obj` |
| `fadershape` | `__access` | `_access` (`access`) | `access.obj` arrives in LIBCMT's third visit |
| `savegame` | `__itoa` | `_itoa` (`itoa`) | `xtoa.obj` arrives where a CRT member asks for it, not where `savegame` would |

Also open:

- `actionarea` references `CMapStringToOb::Lookup` before
  `CString::operator=(const char*)`. Retail loaded MFC's `strcore.obj` before
  `map_so.obj`: LIBCMT's `memset` and `_mbscmp` arrive after `_mbsrev`.
- Retail defines its DirectX GUIDs in its own objects, each block in header
  order where the archive's `.rdata` begins: `dinput.h` (37 GUIDs at
  `0x1ef3d8`, the head of DinMgr2's `.rdata`, so `dinmgr2`), `ddraw.h` and
  `d3d.h` (36 GUIDs at `0x1ef818`, between `CDDSurface`'s vtable and
  `CFileImageSurface`'s: `ddrawmgrerror` or `ddrawmgr`), `dplay.h` and
  `dplobby.h` (33 GUIDs at `0x1f0538`, before `CNetProviderNode`'s vtable:
  `netmgrerror` or `netmgr`). Ours reference them, so `dxguid.lib` brings in
  every GUID it has.

## Source: what the objects contain

- Incremental thunks: `BattlezMapComboEditProc`, `MultiMapComboEditProc` and
  `NoopSync` have one and retail reaches them without. Retail has thunks to
  `0x0bd4c0`, `0x0bd4e0` and `0x0e57d0`, which the census does not list as
  functions.
- Order inside an object. No `.cpp` defines its labelled functions or its
  initialised data out of retail's order (`gruntz verify tu-order`). What the
  report still counts is emitted by the compiler, not placed by a definition:
  - Inline members, deleting destructors and vtables. cl emits them behind
    the function that first needs them, classes in definition order and the
    members of a class in declaration order. They stand elsewhere where a
    function is inline in ours and out of line in retail or the reverse, or
    where another function needs them first: `gamelevel`, `ddrawsurfacemgr`,
    `wwdobjmgr`, `menupage`, `gruntzwnd`, `gruntzmgr`, `actionarea`. In
    `serialobjectfactory` six constructors that retail emits among the inline
    members of their classes are `.cpp` definitions, and `CTileTrigger` is
    defined in `UserLogic.h`, in front of every other logic class.
  - Retail has the deleting destructor, with the inline virtuals of the
    class, directly in front of a destructor the unit defines. The pinned cl
    emits that group behind the destructor, under every flag set tried.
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
    between `deferr` and `blowfish`; `g_movingLogicMin`, `g_movingLogicMax`
    and `g_defaultMaxStep` (`projectile`) lie beside the constants of
    `movinglogic`.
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
  them by.
