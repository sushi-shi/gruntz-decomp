# Lane `constants2`: proposals

## What went in

- The fourteen functions that the lane `constants` left with main's text have
  their names, and so have `CGruntMgr::OpenActionOptionsMenu` and
  `CGruntMgr::OnAction`.
- Names that existed and had not reached every caller: the sentinels
  `VOICE_ANY_VARIANT`, `VOICE_DEFAULT_PRIORITY` and `VOICE_DEFAULT_PERCENT`,
  `CURSOR_POINTER`, `FONTSEL_*`, `RASTER_CLIP_NONE`, `CHEAT_ENTRY_NO_FLAGS`,
  `UNIT_ACTION_OUT_OF_RANGE`, `IDS_TRAINING_WORLD_NAME`, `SCREEN_H_PX` and
  `STATUSBAR_WIDTH_PX`, and the values of `errno.h` in `ZTools`.
- `PLAYER_SLOT_NONE` for every player index of -1, also where `DoRandomColors`
  skips nobody, where `GetLocalSlot` finds no player and where
  `CheckAllWarpStones` finds no winner.
- `b32` with `true` and `false` for the parameters of `CPlay::LoadGrunt`, and for
  two locals of `CGrunt::FindAltPath`.
- No edit was refused: none changes an instruction against retail. Seven of the
  nine functions whose best falls are exact at some count of names. The other two
  (`IsDirectPath`, `AddSelectedTabItems`) kept their score through the edit.

## Headers that include one more

- `GruntMgr.h` includes `ToolCursorId.h` and `GruntzStatusBar.h` includes
  `ScreenGeometry.h`. This moves the count in the units that read them. Unedited
  functions that were exact and read lower now, with their best held:
  `CGrunt::SegmentCrossesRect` (94.99), `CGrunt::UpdateDefender` (99.997) and
  `CMiniMap::SetTileSet2Colors` (97.39).
  Three came back to 100: `CRollingBall::Idle`,
  `CGruntzMgr::ScanObjectsInRect` and `CSBI_GruntMachine::Draw`.

## Kept as it is, for evidence

- `Regmgr.cpp` passes `0` for a reserved parameter: Monolith's surviving spelling.
- `gruntz verify constants` proposes `NULL` for an index 0 inside the arguments of
  `SERIAL_READ_*` (`ActionOptions.cpp`, two in `FortressLogic.cpp`): wrong.
- The virtual scans of `CTileImageSet` stay `i32`: two of the eight return a
  distance.

## Numbers that still have no name

Each needs a new name in a header that other files use.

- -1 for "no colour key" in the calls of `DDSurface.h` (about 25).
- -1 for "no unit" (`m_unitIndex`, `m_lastReaderUnitIndex`, `m_lastDropUnitIndex`,
  the results of `AddGrunt` and `HitTestSideTabs`).
- -1 for "no saved colour" (`m_savedColorIndex`): a `TINT_NONE` of `ColorTint`.
- The dialog ids 0x46f and 0x4d5 of `Config_Display.cpp` and the one of
  `CBattlezDlgColors`.
- `s_noComputerPlayer` of `BattlezDlg.cpp` is a difficulty, not a player index.
