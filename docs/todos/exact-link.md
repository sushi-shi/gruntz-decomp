# Exact link: open causes

What still separates the linked candidate from retail, by cause. Measure with
`gruntz link && gruntz verify link-tier --segments --tsv build/link-segments`
([candidate-image checks](../tooling/image-diff.md)); how the link line is
built is in [candidate linking](../vc5/linker-flags.md). Remove an item when
the report no longer shows it.

## Link line

- `dxguid.lib` stands on the line although retail did not link it. It goes
  when the three objects below define their GUIDs.
- Three archive boundaries of `config/link_archives.tsv` are marked weak, and
  which archive holds the unit at `0x1915c0` is not decided. None of this
  changes the image; it is open only as a statement about retail's
  libraries.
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
undefined symbols. `python3 -m gruntz.graph.archives --rename UNIT:OLD:NEW`
replays a change before it is made. With the six below, the replay gives
retail's arrival order for every archive member, every CRT and iostream
member and every import thunk, and retail's import for every IAT slot.

| unit | references | retail's object references | evidence |
| --- | --- | --- | --- |
| `customworlddialog` | `__chdir` | `_chdir` (`chdir`) | `chdir.obj` arrives in LIBCMT's second visit, after OLDNAMES queued it |
| `gruntzmgr`, `rezarchive` | `__strupr` | `_strupr` (`strupr`) | `strupr.obj` arrives behind `chdir.obj` |
| `fadershape` | `__access` | `_access` (`access`) | `access.obj` arrives in LIBCMT's third visit |
| `savegame` | `__itoa` | `_itoa` (`itoa`) | `xtoa.obj` arrives where a CRT member asks for it, not where `savegame` would |
| `gruntzmgr` | `_memmove` | nothing | `memmove.obj` arrives where MFC asks for it; the reference comes from the `CArray` members below |
| `directsoundmgr` | `__CIacos` | `__CIlog` | the routine at `0x18bf30` is LIBCMT's `log.obj` byte for byte; `acos.obj` is at `0x18d4b0`, where `fadershape` asks for it. The census labels both `__CIacos` |

Also open:

- `actionarea` references `CMapStringToOb::Lookup` before
  `CString::operator=(const char*)`. Retail loaded MFC's `strcore.obj` before
  `map_so.obj`: LIBCMT's `memset` and `_mbscmp` arrive after `_mbsrev`.
- Retail defines its DirectX GUIDs in three objects, each block at the head
  of the object's `.rdata` in header order: `directinputmgr2` (`dinput.h`,
  37 GUIDs before `CKeyboardDevice`'s vtable), `directdrawmgr` (`ddraw.h`
  and `d3d.h`, 36 GUIDs between `CDDSurface`'s vtable and
  `CFileImageSurface`'s) and `netmgr` (`dplay.h` and `dplobby.h`, 33 GUIDs
  before `CNetProviderNode`'s vtable). Ours reference them, so `dxguid.lib`
  brings in every GUID it has.

## Source: what the objects contain

- `CArray<T>` members (`InsertAt`, `SetAtGrow`, `Append`, `Copy`, `SetSize`,
  `Add`, `ConstructElements`) are emitted in `fadermgr`, `gruntzmgr` and
  `shadetablecache`; retail has none of them. In `gruntzmgr` they add 20
  incremental thunks.
- `gruntbehavior` emits `CGameObject::SetSortKey` out of line, with a thunk;
  retail has no such body.
- `actionarea` has 18 `$E` initializer helpers retail lacks.
- Incremental thunks: `BattlezMapComboEditProc`, `MultiMapComboEditProc` and
  `NoopSync` have one and retail reaches them without. Retail has thunks to
  `0x0bd4c0`, `0x0bd4e0` and `0x0e57d0`, which the census does not list as
  functions.
- Definition order inside an object differs from retail's in `.text`
  (`serialobjectfactory` worst, then `gamelevel`, `attractstate`,
  `ddrawsurfacemgr`, `triggermgrhittest`, `wwdobjmgr`, `mapmgr`) and in
  `.data`.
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

- `CBattlezDlg::ShowCustomDlg`, `CMultiStartDlg::InitializeWorldCombo` and
  `CMultiStartDlg::OnCustomWorld` call `CString::MakeUpper`; retail's target
  is the routine the MFC library layout puts at `MakeLower`. The census labels
  three consecutive routines `MakeUpper`.
- `zBitSet::operator=`, `_zdvec::realloc` and `zErrHandler::set_ef` call
  `memcpy`; retail's target is the body other callers identify as `memmove`.
  The census labels both `_memcpy`.
- Five functions reference a direction static whose name in
  `config/retail/data_compgen.tsv` disagrees with the one our code uses.
- `_s_palPcx$S` (`fileimage`) is claimed at the address the code's references
  pair with `_s_palBmp$S`.
- `ImagePolyClipRect` and `BuildColorChannelTables` address past the end of
  one array into its neighbour, and the neighbours differ from retail's.
- 65 public names are claimed at several retail addresses.

## The report

- Retail's `.CRT$XI`, `.CRT$XP` and `.CRT$XT` runs are counted as unnamed
  data rows instead of startup tables, which makes the candidate's tables
  look longer by their size.
