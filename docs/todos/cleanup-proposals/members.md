# members: free functions that stand among the members of one class

The table is `docs/todos/member-candidates.tsv`: every free function of the 302 that
has a member of a class next to it in retail's order, 151 of them, 40 between two
members of one class.

## What the sweep measured

- **The heuristic holds, and it is stronger than it looks.** Take the functions
  between two members of one class that have a jump in retail, are no callback and whose
  name is known by now: all eight colour and skill helpers of `CPlayerSlot` are static
  members (lane `names5`, found here a second time without knowing it), and the
  one that looked like a `__stdcall` function, `FindDetourStep`, is a plain member.
  None turned out free. The callbacks (`Debug_*Dlg`, `PsycheDlg`, `Multi_*Dlg`) are
  the exception: seven of them stand between members and fit their slots as
  free functions.
- **`this` at the call says little here.** All call sites of the 302 functions were
  read for an `ecx` that is set up and never used: there is none. The quiet form, a
  method that calls with its own `this` still in `ecx`, is there for `GetPortalPath`, and
  it proves nothing: eight other methods reach a `__cdecl` function the same way,
  simply because they have not used `ecx` yet. It only does not contradict. Nearly every
  function of the list leaves its arguments to the caller, so it is `__cdecl` and can only
  be a *static* member. No caller below 100 was waiting for one of them, so no score rose
  through a member form.
- **`ret N` is the sign for a plain member.** No function of the game pops its own
  arguments unless an API asks for it. The three that did, without being handed out
  anywhere, were `GetPortalPath` and the two stubs of `CCompConAI`.
- **No jump means no member.** An external function of the game's own objects has a
  jump and a static member is external. `BattlezMapComboEditProc`,
  `MultiMapComboEditProc` and `NoopSync` have none, so they are file statics.

## Applied

The first two rows landed with lane `names5`, which came to the same members; the rest is this
lane's. The list says of `GetPortalPath` that `this` in `ecx` makes it a member: the stronger
clue is `ret 4`, and the verdict file corrects the note.

| rva | now | why |
| :-- | :-- | :-- |
| 0x90550 | `CGruntzMgr::GetPortalPath` | inferred: `ret 4` and no callback, position; `this` in `ecx` does not contradict |
| 0x2c670, 0x30b00 | `CCompConAI::AcceptAlwaysArg`, `AcceptAlwaysSixArgs` | inferred: `ret 4` and `ret 24`, position |
| 0x0dca70 | `CPlay::LoadGrunt(CString&, int, int, CMulti*)` | proven: fits its slot (0.05%), and the overload with the number ends in calls of it |
| 0x0d5c10 | `CPlay::DrawScreenTextImage` | inferred: position; was given to `CState` |
| 0x81e10 | `CGruntzMapMgr::FindPathWithEndpointOverrides` | owner proven: it calls the virtual `CMapMgr::FindPath` directly |
| 0x82030 | `CGruntzMapMgr::UpdateDiagonals` | inferred: position, file, callers |
| 0x135110 | `CDirectSoundMgr::ConvertVolumeToPercent` | inferred: between two static members, the inverse of one |
| 0x13f740 | `CDirectDrawSurface::BuildColorChannelTables` | inferred: position, two outside callers |
| 0x1437e0, 0x1437f0 | `CDirectDrawMgr::SetSurfaceRestoreHandler`, `RestoreLostSurfaces` | inferred: position, outside callers |
| 0x148720 | `CDDPalette::ClearSystemPalette` | inferred: static member of the surviving `CDibPal` |
| 0x14dcf0 | `CDDrawShadeBlit::SetDefaultShadeTable` | inferred: position, `Select` reads what it sets |

`CCompConAI::m_mapMgr` is a `CGruntzMapMgr*` now, because its methods call the path
search on it. `CGruntzMgr::GetMapMgr`, which fills it, returns that type and fits its slot.

## For the lane of the names

These have a `thunk` row and no `ecx` evidence, so they stay as they are. Position and
the count above say *static member* for the first five:

- 0xbf530 `AllocateNetFrame`, 0xbf580 `RecycleNetFrame`: between members of `CMultiMgr`,
  external, called from `CMultiPlayer` only. The type of the frame is the unknown: 617
  million names (25 prefixes, two words of the trade, 19 endings, plain or nested in
  `CMultiMgr`, `CMultiPlayer`, `CGruntzMgr`, `CMulti`) were put on `AddNetFrame`,
  `FindNetFrame` and `SendDropMessage` at once, and none fits all three. One of those three names is
  probably wrong as well.
- 0xe5700 `SlotFileExists`: between members of `CSaveMgr`; its callers in the dialogs
  hold a slot and no manager.
- 0x118310 `ValidateGameTime`, 0x118330 `BuildGameDate`: between members of `CUser`.
  `AddScore(int, int, int)` fits 0x1181d0 (`UpdateBestScore`, 0.10%) and would make
  0x118260 (`CopyIfLarger`) its overload; no type name follows from it.
- 0x8b8c0 `RestoreGameGraphics`: handed to `CWap` as a callback, free or static.
- 0x75a90 `IsCellPassable`, 0xf0db0 `IsPuddleAt`: natural names as a free function and as a
  static member of four and three classes, no hit that reads well.

## Members of ours that may have another owner, not moved

- 0x164650 `CVirtPage::BlitDirtyRect`, an empty function: it stands in `FrontPage.cpp`
  between `CFrontPage::Init` and `CFrontPage::RestoreIfLost`, and `CVirtPage` has its
  own file. As `CFrontPage`'s it makes the first argument of the `BltDirtyRegions`
  family a `CFrontPage*`. Nobody calls the head of that family, so nothing else speaks.
- 0x13cff0 `CGameApp::GameWindowProc`: stands in `GameWnd.cpp` between two members of
  `CGameWnd` and only works on the active `CGameWnd`. `CGameApp` merely registers it. Free,
  or a static member of `CGameWnd`; a callback, so position alone does not decide.
- 0x8dd80 `CDirectDrawMgr::GetCapsChecked` stands among the members of `CGruntzMgr` because
  it is the inline of `ddrawmgr.h` line 309: known, in `rule-exceptions.tsv`.
- **The four error reporters disagree.** `ReportError` is a static member of `CDirectDrawMgr`,
  `CDirectInputMgr` and `CNetMgr` in our source, and `ReportSoundError` (0x138150), the same
  function of the sound library, is free; the setters in front of them (0x1413d0, 0x133560,
  0x138120) are free in all. Nothing in the bytes tells a static member from a free
  function in a library, so one reading should hold for all four.

## Left open for a lack of anything to read

0xbd4c0 and 0xbd4e0 (`FileLogNoOp`, `FileLogNoOpNext`) take nothing, return nothing and
have no caller in any of the seven Gruntz builds.

## A tool that would help

The slot test for a static member is a change of two letters (`YA` to `SA` and a class),
but `--candidates` takes one function at a time. A switch that puts every free function of
a unit into each class of the unit, over a word list, would have given the eight
`CPlayerSlot` names in one run.
