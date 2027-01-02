# Lane `constants`: proposals

## New enumerators and constants, with their evidence

- `MapCellFlags.h`: `CELL_FLAG_GUARDPOINT_PLAYER0` to `3` (`0x100000` to
  `0x800000`), `CELL_FLAG_TOOBSPIKEZ` (`0x2000000`), `CELL_FLAG_STATIC_HAZARD`
  (`0x8000000`), `CELL_FLAG_ROLLINGBALL` (`0x10000000`). Each has one writer: the
  objects `GuardPoint` and `ToobSpikez` in `CPlay`, `CStaticHazard` and
  `CRollingBall`. The mask `0x1bf40000` that `ComputeCellFlags` keeps when a tile
  changes is exactly these seven, `CELL_FLAG_OBJECT` and `CELL_FLAG_TIME_BOMB`:
  all bits that objects set and the tile does not. `0x18000000` in the
  blocked-mask presets is the static hazard and the rolling ball.
- `ToggleTileId.h`: `CrumbledTileId` (`0x9d`, `0x75`, `0x72`), what a crumbled
  bridge leaves. `CMiniMap` paints 157 as water in all tile sets, 117 as death in
  sets 1 to 4 and 114 in sets 5 to 8, as the code splits them.
- `LightFxColor.h`: `LMCT_PURPLE`, `LMCT_ORANGE`, `LMCT_GREY` and `LMCT_COUNT`.
  The attributes file names tables 0 to 6; `CLightMgr::Init` makes 7 to 9 from
  (192,0,192), (192,96,0) and (192,192,192).
- `SortKeyLayer.h`: `SORTKEY_CURSOR_SNAP` (80000) and `SORTKEY_TOY_SCREEN_Y_BASE`
  (800000, a grunt that plays with its toy; the same number as `SORTKEY_WARLORD`
  with another meaning). The 100033 of an attack is the base and one tile and one
  pixel: in front of a grunt one tile below.
- `LevelTimer.h`: `LevelTimerFrame` (10 is the digit 0, 11 the colon, 0 is blank)
  and the limits 99 minutes, 59 seconds and 10 seconds for the blinking.
- `PlayHudLayoutPx.h`: `VIEW_BOUNDS_MARGIN_PX` (96, three tiles), the edge added
  to the view in `ScreenPos_Update` and in `CGruntzMgr`.
- `QuestLevel.h`: `QUESTLEVEL_SECRET_OFFSET` (100); `LevelAreaForLevel` stands
  there now, in terms of `QUESTLEVEL_AREA_LAST` and `QUESTLEVEL_PER_AREA`.
- `BrickTileId.h`: `BRICKTILE_NONE`.
- `Grunt.h`: `GRUNT_PICK_HALF_PX` and `GRUNT_BODY_HALF_PX`, from
  `GruntMgrRecords.h`, now used by `CVoiceTrigger` and `CPlay` too.
- Sentinels that several functions share: `PLAYER_SLOT_NONE` (the killer of a
  grunt nobody killed; `SetDeath` tests it), `GRUNT_IDENTITY_NONE` (a cell
  without an occupant), `BLOCKED_MASK_OWN` (`SetFinalDestination` takes
  `m_blockedMask` for it) and `SORTKEY_BEHIND_ALL` (a grunt that falls into a
  hole).
- About a hundred functions that answer yes or no return `b32` with `true` and
  `false`; many of their headers said `b32` already. `Archive` is `b32` in every
  class. `gruntz verify constants --fix` then wrote the booleans at their callers.
- `SF.cpp` uses `SFMAN.H`'s own names throughout: `SFMANCAP_*`, `SFERR_NOERR`,
  `SFERR_PATHNAME_INVALID` (the `0x6b` a missing bank starts with), the macro
  `SFMAN_GET_ROUTING_INDEX` and the two strings. All six functions stay exact.
- `BattlezUnitKind.h` is deleted: no file included it.

## Retail bug found

- `CGrunt::SetIdle` compares the idle pose with 90 in place of the roll, so the
  first idle voice is never heard. Retail: `cmp edi, 0x5a` with the pose in `edi`.

## Left for others

- Some functions are below their best on main because of the names in front of
  them. An edit would reset that best, so they keep main's text until they are
  exact again. Then these names go in:
  `CRollingBall::Idle` (`CELL_FLAG_ROLLINGBALL` for `0x10000000`,
  `PLAYER_SLOT_NONE`), `CGruntzMgr::Init` (`RENDER_BUFFER_SYSTEM_MEMORY |
  RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW` for `0x30000`, `false`),
  `CSpotLight::Idle` (`PLAYER_SLOT_NONE`, `true`), `CLevelTimer::AddTime`
  (`LEVELTIMER_SECONDS_MAX` for `0x3b`, `LEVELTIMER_MINUTES_MAX` for `0x63`),
  `CGrunt::Init` (`PLAYER_SLOT_NONE`, `BLOCKED_MASK_OWN`, `true`),
  `CMiniMap::Update` (`GRUNT_IDENTITY_NONE`), `CGrunt::UpdateBrickz` and
  `CGrunt::UpdateShovelz` (`true`), `CGrunt::SetFinalDestination`
  (`BLOCKED_MASK_OWN` for the `-1` it compares), and `CActionOptions::Refresh`,
  `CGruntzMapMgr::IsDirectPath`,
  `CActionOptions::OnMouseMove`, `CGruntPalette::Build` and
  `CGruntzStatusBar::AddSelectedTabItems` (`false` and `true`).
- `constants --fix` writes `NULL` for an index 0 that is part of a macro's
  argument (`SERIAL_READ_ANIMATION(ar, world, buf, m_idleAnims[0])`): three sites
  were put back by hand.
- The virtual scans of `CTileImageSet` stay `i32`: two of the uniform set's eight
  return a distance where the others say found or not found.
- The calls of `PlayVoice` and `PlayWarlordVoice` still write `-1` for
  `VOICE_ANY_VARIANT`, `VOICE_DEFAULT_PRIORITY` and `VOICE_DEFAULT_PERCENT` of
  `VoiceMgr.h` (41 calls; their rows were reviewed as `keep` and are not this
  lane's).
