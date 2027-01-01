# Cleanup proposals: the play state

"Fits" is the test of `gruntz verify thunk-order`; the percentage is the chance
that an unrelated name fits the slot.

## Names retail gives back, with callers outside the lane

- `CPlay::ExecuteCommand` is `ProcessGruntzCommand` (0.52%). It fits with the
  `u8` and `u16` parameters the tree has now; `ProcessCommand` does not.
  Caller: `CommandMgr.cpp`.
- `CPlay::StepScroll` is `UpdateCursorSnap` (0.87%). It puts
  `m_cursorSnapSprite` on the tile under the cursor. Caller: `Multi.cpp`.
- `CPlay::OnStatusBarDockChanged` is `OnStatusBarMove(int, int)` (1.16%), so
  its two parameters are no `StatusBarDock`. Caller: `GruntzStatusBar.cpp`.
- Leads, not verdicts, because one slot and many tries: `HandleDragMove` as
  `UpdateDrag`, `ResetViewport` as `RestoreViewport`, `SaveUnderAndDrawCursor`
  as a protected `DrawCursor(CVirtPage*)`, `DiscardQueuedInput` as
  `RemoveInputMessages` (0.69%), `EnterMode` as `EnterGame`,
  `CloseLevelOverlay` as `CloseGameMenu`, `SetDefeatCountdown` as
  `DoCountdown`, `CanQuickSave` as `IsGameRunning`, `SetCameraPosition` as
  `SetView`, `StepViewportResize` as `ChangeView` or `StepView`,
  `SetTinyViewportCurse` as `DoScreenShrink`, `DrawStateMessage` as
  `ShowPauseScreen`, `PrepareReturnToMenu` as `DoGameOver`, `DrawMessageText`
  as `DisplayTextMessage`, `ForwardReady` as `EndChat`, `FindStartPointAt` as
  `CanCreateGrunt`, `LoadRequiredCharacterAssets` as `CheckGruntz`.
- Refuted: `UnloadLevel` as `TermLevel` fits one of the two overrides.
- The curse members follow the recovered `DoBlackScreen`, `DoScreenShake` and
  `DoRandomColors`: `m_darknessCurse*` is the black screen, `m_monitorCurse*`
  the screen shake. `Multi.cpp` uses them.
- `m_anchors` holds the tiles of the four warp stone pieces:
  `m_warpStonePositions`. The typedef `CPlay::Anchor` goes as soon as
  `GruntMgr.cpp` says `Coord`.
- `m_stepCountdown` is the number of frames in which the message is drawn again,
  one per page (`m_redrawFrames`; `LoadGameMenu.cpp` sets it), and
  `m_scrollEdgeLock` the arrow keys that are down (`m_scrollKeysHeld`;
  `Multi.cpp` clears it).

## Helpers, measured

- **`~CGruntzChatBox() { Term(); }`, inline.** `SAFE_DELETE(m_chatBox)` then
  replaces the local, the call of `Term` and the `delete` in `CPlay::Init` and
  `CPlay::Term`; both stay exact. `Multi.cpp` has the same text.
- **`CSoundMgr::StopAllStreams()`, inline.** The walk over the streams stands in
  `SetLevel`, `ClearLevelState`, `ModeCleanup` and `OnNextLevel`. As an inline
  member it removed the first differences of `SetLevel` (99.24 to 99.38 at that
  point; the function is exact now without it).
- **Two command helpers.** `EnqueuePlaceGrunt` and `EnqueueGiveTool` are
  file-local in `Play.cpp` and made `OnLButtonDblClick` exact. As inline members
  of `CCommandMgr` they give the same bytes: move them to `CommandMgr.h`. The
  status bar lane wants a member for `PLAYERCMD_GIVE_TOOL` as well.
- **The music tick.** `t = timeGetTime(); TickVolumeRamps(t); TickStreams(t);`
  stands three times in `Play.cpp`, twice in `Multi.cpp` and once in
  `BootyStateActivate.cpp`: one inline member of the stream manager. Not
  measured.
- **Chat box and tab keys.** The input to the chat box, and the selection of a
  status bar tab in the A, S, D and G keys and in `OpenLevelOverlay`, are one
  inline helper each, with the receiver in a local. Not measured.
- **Not helpers.** The `...OnMainPlane` functions of `CGameLevel` are ordinary
  functions: inline, `OnUpdate` falls to 95.61 and `CWap::LoadSnapshot` from
  97.84 to 96.89. The 14 open-coded tests of `m_mainPlane` stay open-coded: as
  inline members of `CPlay`, `EnterMode` falls from 100 to 87.58.
  `CLevelTimer::Start` with `m_running = true` last costs `StartLevelPlay`
  98.77 to 94.19; the rest of that function's difference is in this inline.
- `LookupTileCollisionAtPixel` and `LookupTileCollisionAtPixelDirect`
  (`LevelCollisionInline.h`) have no user left: `PROBE_TILE` and
  `PROBE_TILE_VIA_HANDLE` replace them in `AddObjects` (91.79 to 93.97 at that
  point). Delete them.
- `SerialRefMacros.h` replaces `SerialWorkerRefMacros.h` in `Play.cpp`; `Save`
  and `Load` stay exact, as the status bar items lane expected.

## Files and ownership

- `g_levelBias100` is a boolean, `g_isSecretLevel`: 100 is added to the level
  number while it is set. Its `extern` belongs in `GruntzMgr.h`, since
  `GruntzMgr.cpp` defines it, and `SECRET_LEVEL_OFFSET` beside it; the `0x64` in
  `PlayAssetLoad.cpp` is that constant.
- `g_colorNames` and `g_difficultyNames` belong to `GruntzPlayer.cpp`, their
  only reader, where they stand in front of their strings (units-rest says the
  same). Their declarations and those of `g_playerColorAvailable`,
  `FindAvailablePlayerColor`, `SetPlayerColorAvailable`,
  `IsPlayerColorAvailable`, `ResetPlayerColorAvailability`, `GetColorName` and
  `GetDifficultyName`, which that unit defines, then leave `Play.h` for its
  header.
- `Play.h` still declares `ActiveWait` by hand, because `Attract.cpp` takes it
  from there: include `<Utils/DebugTiming.h>` in `Attract.cpp` and drop the
  line.
- `ToolCursorId` belongs in a header of its own: `kPickupCursorIdBase`
  (`GruntMgr.cpp`) is its `CURSOR_TOOL_FIRST`.
- `MapCellFlags.h` lacks the five flags `AddObjects` sets: 0x100000, 0x200000,
  0x400000 and 0x800000 for the tiles around a guard point of player 0 to 3,
  and 0x2000000 for toob spikez.
- `CPlay::SerializeHeader` is a method of `CState` (as the states lane says);
  0xfafa0 is no address of `Play.cpp`.

## Exceptions to a rule

- `CPlay::DrawDebugStats` (0xcf770) copies the view rectangle through
  `RecordBytes<RECT>`. Written as an ordinary copy of a by-value
  `GetViewRect()` it is 99.52, in this form 100. It needs a row in
  `docs/todos/rule-exceptions.tsv`, or a second look when
  `RECT CGruntzMgr::GetViewRect()` is restored.

## Behaviour of retail that looks wrong and is kept

- `SetLevel` has 37 flags for the loaded asset groups, and
  `LoadRequiredCharacterAssets` sets index 37, one past the end.
- `OnLButtonDown` takes both world coordinates from `y` while the game is
  paused.
- In `AddObjects` a guard point of a player above 3 gets the flag of the guard
  point before it: the variable has no initial value.
