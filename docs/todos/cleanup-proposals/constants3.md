# Lane `constants3`: proposals

## What went in

- The names that the lanes `constants` and `constants2` only listed, each in the
  header that owns the domain: `COLORKEY_NONE` (`DDSurface.h`), `TM_UNIT_NONE`
  (`TriggerGridDimensions.h`), `TINT_NONE` (`ColorTint.h`), `COORD_NONE`
  (`UnsetCoord.h`), and `IDC_HIGH_DETAIL` and `IDC_EFFECTS` in
  `Config_Display.cpp`. `CBattlezDlgColors` passes its `IDD`.
- The same for the other values that had no name: `SURFACE_FLAG_BORROWED`,
  `RESOLUTION_NONE`, `PALETTE_RESOURCE_IDENTITY`, `PALETTE_FADE_NOT_TICKED`,
  `SOUND_TIME_NOW`, `SPATIALIZE_DEFAULT` and `SPATIALIZE_NO_LISTENER`,
  `MOVIE_LOOP_ENDLESS`, `IMAGE_RELOAD_FAILED`, `DIRTY_RECT_VALID` and
  `DIRTY_RECT_INVALID`, `SPRITE_FRAME_NONE`, `PLANE_INDEX_NONE`,
  `DESERIALIZE_TRACE_NAMES`, `ARCHIVER_WRITE` and `ARCHIVER_READ`,
  `DOT_MERGE_MAX_PX`, `CURSOR_NONE`, `CAMERA_BOOKMARK_NONE`,
  `SELECTION_GROUP_NONE`, `SET_INDEX_NONE`, `WORMHOLE_ENTRANCE_COLOR`,
  `GAME_TEXT_NO_TINT`, `GRUNTPUDDLE_GAUGE_POINTS`, `ROLLINGBALL_EASY_SLOWER` and
  `ROLLINGBALL_EASY_SAME`, `EXPLOSION_ANIM_ANY`, `WARPSTONE_PIECE_COUNT`,
  `DWELL_BOMBER_REPATH_MS`, `DWELL_NEARBY_ENEMY_MS` and `DWELL_SPY_REPATH_MS`.
- Names that existed and had not reached every place: `SPRITE_STATE_NONE` at the
  44 calls of `RenderFrame` and `RenderFrameClipped`, `LMCT_RED`, `LMCT_GREEN` and
  `LMCT_BLUE` for the powerup signs, `PLAYER_SLOT_0`, `VOLUME_PCT_MAX`,
  `GRUNT_DIRECTION_GRID_WIDTH`, `s_tileInvisible`, `GRUNT_OVEN_ANY_READY`,
  `GRUNT_WELL_EMPTY`, `CB_ERR`.
- `b32` with `true` and `false` for parameters and results that are yes or no:
  `usingToy` of `GetShadeTable`, `keyed` of `CImageSet` and `CImageSetMgr`, `raw`
  of `GetMemoryUsage`, `white` of `CDirectDrawSurface::Clear`,
  `showSelectionGroup`, and the results of `ReloadFrame`, `FindFrame`,
  `UpdateBestScore`, `CopyIfLarger` and `ValidateGameTime`.
- No edit was refused, and no edited function lost its best score.

## Names with a source

- `IsKeyDown` and `WisKeyDown` are the macros of Monolith's `NetStart.cpp`.
- `PID_MIRROR` and `PID_INVERT` are the names that the community's `libwap` gives
  these bits. No decoder of the game reads them.
- `WWD_FLAG_NO_GRAVITY` is inferred: the bit picks `ApplyMove`, which moves an
  object without falling.
- Every other new name is ours.

## For the refresh lane

- Unedited functions that were exact and read lower now, with their best held.
  For all but the last, `gruntz walls keys` finds operand orders that only the
  count decides:
  `CCompConAI::FindClosestGrunt` (97.72), `CGruntMgr::StepOffTile` (94.74, exact
  with 14 to 24 more names), `CSpotLight::Idle` (86.05),
  `CDDrawShadeBlit::ConvertRowMirrored` (99.09), `CFaderShape::RenderPartialRoll`
  (99.73), `CDirectDrawSurface::InitPcx` (99.89), `CMotionMgr::Step` (99.17),
  `CMiniMap::SetTileSet4Colors` (96.06) and `SetTileSet8Colors` (99.48),
  `PolyIsConvexCW` (94.85), and `CGruntzMgr::Init` (99.75), which picks another
  register and is exact again at 72366 names in front (its row says 72354).
- `CGrunt::SetFinalDestination` went from 99.96 to 92.76 the same way: one order
  (`Grunt.cpp`, the first sum) makes 210 of its 214 rows.
- Three came to 100: `CGrunt::SegmentCrossesRect`, `ImageRotateBlit` and
  `CMultiStartDlg::UpdatePlayers`.

## Kept as it is, for evidence

- Files of `verbatim-sources.tsv`, and the `0` of `Regmgr.cpp`.
- `gruntz verify constants` proposes `NULL` for an index 0 inside the arguments of
  `SERIAL_READ_*`: wrong.
- The virtual scans of `CTileImageSet` stay `i32`: two of the eight return a
  distance.
- Parameters that nothing reads: -1 of `IsLevelPerfect` and `RerouteIdleUnit`,
  1000 of `SetDirection`, the last four of `LoadScreen`.
- The hit type bits 0x300 in `Grunt.cpp`: the level editors have no name for them.
- `m_blockedMask = -1` and `m_buttonLatch = -1` are all bits, not "none".
- -1 as Win32, MFC and the C library document it, where no macro exists.
- Coordinates, sizes, times and percentages that are used once.
