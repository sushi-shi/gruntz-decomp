# Cleanup proposals: TriggerMgr files

Changes the TriggerMgr cleanup lane found but could not make, because they
reach files of other lanes. Remove an item when it is done.

## Names in `CTriggerMgr`

- `WireTileSwitchLogic` and `ApplySwitch` are `StepOnTile` and `StepOffTile`:
  the first sends `SwitchDown` on arrival, the second `SwitchUp` on leaving.
- `DestroyAllAnims`, and `CGrunt::DestroyAnims`, only stop loop sounds:
  `StopLoopSounds`.
- `CenterOnGroup` uses the selection, not a group: `CenterOnSelection`.
- `LoadCameraSprite` loads nothing: `CreateCameraSprite`.
- `m_countdownActive` is true until the end-of-level overlay opens:
  `m_finishCheckActive`.
- `CTriggerMgr` itself manages units, selection and puddles, not triggers. No
  evidence gives the original class or file name.
- `m_reserved274` is touched only by `Save` and `Load`.

## Other owners

- `Play.cpp`: `ToolCursorId` belongs in a header of its own;
  `kPickupCursorIdBase` is then `CURSOR_TOOL_FIRST` and 0 `CURSOR_POINTER`.
- `Grunt.h`: `m_colorIndex`, its accessors and parameter 4 of `CGrunt::Place`
  hold a `ColorTint`, not a `PickupType`.
- `ActionOptionsMenuBar.h`: an inline `~CActionOptionsMenuBar() { Clear(); }`
  turns three `Clear`/`delete`/`NULL` sequences in the TriggerMgr files into
  `SAFE_DELETE` with no score change.
- `CTileTriggerSwitchLogic::m_requiredPickupType` is a `PickupType`.
- `SORTKEY_ROLLING_BALL_BASE` is the screen-Y sort base
  (`SORTKEY_SCREEN_Y_BASE`); the bare 100000 stands at 26 places.
- `CELL_FLAG_SPECIAL` marks a death tile: `CELL_FLAG_DEATH`.
- Delete `BattlezUnitKind.h` (no user left), `TileGrid.h` (three other files
  include it and use nothing) and the three `STATUSBAR_NONRIGHT_*` names.
  `TriggerMgrRecords.h` holds no records; 17 files include it without using
  anything in it.

## Bare numbers still unnamed

- Tile ids 0x5a and 0x5b (broken rock) and 0x9d, 0x75, 0x72 (crumbled
  bridge).
- The puddle default 25, in `GruntPuddle.h`.
- The grunt body half-width 7 (`GRUNT_BODY_HALF_PX` in the TriggerMgr files)
  is repeated bare in four other files and belongs in `Grunt.h`.

## Open forms

- `FindDetourStep` keeps four hand-written diagonal blocks that mix
  `m_tileGrid` and `GetTileGrid()`; the file's macros give a slightly lower
  score and no byte evidence decides.
- `SpawnGrunt`, `UseEquippedToolAt` and `UseToyAt` keep their `goto`s:
  structured exits score lower and add a return retail lacks.
