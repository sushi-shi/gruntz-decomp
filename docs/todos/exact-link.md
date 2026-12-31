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

References that differ from retail's objects. With all five changed, the
replay gives retail's arrival order for every CRT and iostream member and
every import thunk, and retail's import for every IAT slot:

| unit | references | retail's object references | evidence |
| --- | --- | --- | --- |
| `customworlddialog` | `__chdir` | `_chdir` (`chdir`) | `chdir.obj` arrives in LIBCMT's second visit, after OLDNAMES queued it |
| `gruntzmgr` | `__strupr` | `_strupr` (`strupr`) | `strupr.obj` arrives behind `chdir.obj` |
| `fadershape` | `__access` | `_access` (`access`) | `access.obj` arrives in LIBCMT's third visit |
| `savegame` | `__itoa` | `_itoa` (`itoa`) | `xtoa.obj` arrives where a CRT member asks for it, not where `savegame` would |
| `gruntzmgr` | `_memmove` | nothing | `memmove.obj` arrives where MFC asks for it; the reference comes from the `CArray` members below |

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

- `CArray<T>` members (`InsertAt`, `SetAtGrow`, `Append`, `Copy`, `SetSize`,
  `Add`, `ConstructElements`) are emitted in `fadermgr`, `gruntzmgr` and
  `shadetablecache`; retail has none of them. In `gruntzmgr` they add 20
  incremental thunks.
- `gruntbehavior` emits `CGameObject::SetSortKey` out of line, with a thunk;
  retail has no such body.
- Startup: `actionarea` has 18 `$E` initializer helpers retail lacks.
- Incremental thunks: `BattlezMapComboEditProc`, `MultiMapComboEditProc` and
  `NoopSync` have one and retail reaches them without. Retail has thunks to
  `0x0bd4c0`, `0x0bd4e0` and `0x0e57d0`, which the census does not list as
  functions.
- Definition order inside an object differs from retail's in `.text`
  (`serialobjectfactory` worst, then `gamelevel`, `ddrawsurfacemgr`,
  `wwdobjmgr`, `mapmgr`, `actionarea`, `menupage`), in `.rdata`
  (`serialobjectfactory`, `statusbarmgr`, `gruntzmgr`) and in `.data`.
- Functions kept from another object than the unit whose retail band holds
  them: `ddrawsubmgr` from `ddrawsurfacemgr`, `gruntzmapmgr` from
  `gruntzmgr`, `wwdfactoryobject` from `wwdobjmgr`, `imageset3g` from
  `gamelevel`. The unit boundaries there are not retail's objects.
- `.bss`: retail keeps more storage behind `g_netChatPacket`,
  `g_ackThrottleDeadline`, `g_optionsOpenedPacket`, `g_optionsClosedPacket`
  (`multi`), `g_infoMaster` (`gameinfostring`), `s_freeList` of
  `CPtrListPool<GruntRec>` (`netsessionmgr`), `g_sequenceListBuffer`
  (`netcmdslot`) and `NetLobby::g_sessionFlag` (`netlobbydialogs`). Order
  inside an object: `gruntz verify bss-order`.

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
