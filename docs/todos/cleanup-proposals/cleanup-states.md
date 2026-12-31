# Cleanup proposals: front-end states

Changes this lane found but could not make, because they reach files of other
lanes, rename files or join units. Remove an item when it is done.

## Files and ownership

- `State.cpp`: join `GameAssetNamespaces.cpp`, `StateReleaseResources.cpp` and
  `Attract.cpp`, in that order. All three hold only `CState` code, they are
  neighbours in the link order (0xf9ea0 to 0xfb328), only the first has an
  entry in the initializer table, and `.bss` is one block: the direction
  statics of the first at 0x24e2d0 to 0x24e35c, then
  `g_skipNextRestoreMessage` at 0x24e35c and `g_skipNextScreenShade` at
  0x24e360. Compiled as one file, all 19 functions are byte exact.
- `AttractState.cpp` then becomes `Attract.cpp`: it holds only `CAttract`, and
  its header is `Attract.h`.
- `StateDispatch.cpp` becomes `LevelTime.cpp`: it holds only `CLevelTime`'s
  constructor and logic dispatch, and its header is `LevelTime.h`.
- `CPlay::SerializeHeader` (0xfafa0) and `CPreviewState::LoadPreviewImage`
  (0xfab90) are `CState` methods: they stand inside `State.cpp`'s object, touch
  only `CState` members and call only `CState` methods. Move the declarations
  from `Play.h` and `PreviewState.h` to `State.h`.
- `CCreditsState` moves from `GameMode.h` to its own `CreditsState.h`.
  `GameMode.h` holds five states.
- The destructors of `CCreditsState`, `CMenuState`, `CMulti`, `CBootyState` and
  `CMultiBootyState` are inline in their classes, as are `CMulti`'s
  `GetStateId`, `UnusedPlayQuery` and `GetNetworkCommandTick`. In retail each
  deleting destructor stands directly in front of its destructor inside
  `gruntzmgr`'s band (0x8ce30/0x8ce60, 0x8d240/0x8d270, 0x8d410/0x8d440,
  0x8d4e0/0x8d510, 0x8d5b0/0x8d5e0), behind the class's other inline virtuals.
  Done here for `CAttract`, `CHelpState`, `CSplashState` and `CDemo`, and tried
  for `CCreditsState`: every body stayed exact and no other function of
  `gruntzmgr` moved. The `RVA_COMPGEN` labels of the deleting destructors go to
  `GruntzMgr.cpp`, `??1CRgn` (0x8c400) with them.
- `CState::LeaveState` (0x8c530, defined in `GruntzMgr.cpp`) is inline in
  `CState`: it stands between `EnterState` and `OnChar`, in declaration order.
- `CRenderBuffer::CopyFrom` (0x3a1d0, defined in `CreditsState.cpp`) is an
  inline of `CRenderBuffer`: it stands behind the template instances at the end
  of the object, and its body is `COPY_RENDER_BUFFER`.
- `g_warpX` and `g_warpY` (0x212610, 0x212614) were defined in `GruntzMgr.cpp`,
  whose other `.data` ends at 0x20fac8. This lane moved the two definitions to
  `Play.cpp`, in front of `g_lastLevelNum` at 0x212618, because the
  `data-tu-order` gate found them. Their `extern` is still in `GruntzMgr.h`,
  and only `GruntzMgr.cpp` uses them; confirm the owner.
- `g_buildNumber` (0x251614, defined in `GameAssetNamespaces.cpp`) stands among
  the start-up globals: `g_pApp` 0x251600, `g_versionMajor` to
  `g_versionMinor` 0x251608 to 0x251610, `g_appResHandle` 0x251618. `WinMain`
  writes it. The version globals in `MenuState.cpp` have the same problem.

## Helpers

- `BltToSurface` in `Attract.cpp` is an inline member of `CRenderSurface`
  (`DDrawSubMgrPages.h`), of the form
  `void Blt(CDDSurface* source, RECT* rect = NULL)`. Three fades became exact
  with it. What the bytes need is a second arm that copies the same source
  through the same render surface and is dropped because its argument is
  constant; a rectangle and an x, y pair both do it, a plain wrapper, a test of
  the source and a wrapper of `CDDSurface` do not. The untaken arm's body is a
  guess.
- The following inlines were compiled as file-local functions in
  `AttractState.cpp`, `CreditsState.cpp`, `HelpState.cpp` and
  `SplashState.cpp`, wherever the operation occurs, and changed no byte:
  - `CInputDeviceGroup::Poll()`: the loop over `m_items` that polls each
    device, in those four and in `MenuState.cpp`.
  - `CDDSurface::IsLost()`: `GetDirectDrawSurface() == NULL` or its `IsLost()`
    not `DD_OK`, in those four, `BootyStateActivate.cpp` (twice) and
    `LevelPreview.cpp`.
  - `SoundCueRegistry::StopAllStreams()`: the guarded call on
    `GetSoundStream()`, beside `TickVolumeRamps`, which has the same shape.
    Also in `BootyStateActivate.cpp`, `LevelPreview.cpp`, `MenuState.cpp`,
    `GruntzMgr.cpp` and `Play.cpp`.
  - `CGruntzMgr::GetTitleNumber()`: `m_numRuns % g_attractStateCount + 1`,
    seven sites in `AttractState.cpp`, `CreditsState.cpp`, `MenuState.cpp` and
    `Multi.cpp`.

## Types

- `g_gameAppFrameDeltaMs` (`GameApp.h`, `GameApp.cpp`) is `u32`: it takes the
  `u32 delta` of `PerFrameTick`, and `SplashState.cpp` and `LevelPreview.cpp`
  cast it to compare. With that type the open-coded countdown in
  `CSplashState::Render` is `CountDown(m_splashCountdownMs,
  g_gameAppFrameDeltaMs)` with the same code (compiled); the same holds for
  `CPreviewState::UpdatePreview` by inspection.
- `previousStateId` of `LoadGameAssetNamespaces` is `GameStateId` in `CState`
  and every state: the overrides cast it, `TransitionState` passes
  `IDX(previousState)`.
- `b32` results in `State.h`: `LoadGameAssetNamespaces`, `IsActive`, `Render`,
  `RestoreDisplay`, `OnPaint`, `RestoreGraphics`, `EnterState`, `LeaveState`,
  the input handlers, `CompleteLevel`, `DrawStateText`, `PauseGame`,
  `ResumeGame`, `HeaderWrite`, `HeaderRead`, `LoadTitlePage`,
  `PresentTitlePage`, `LoadAndPresentTitlePage` and the five fades. The
  definitions in `Attract.cpp` and the overrides in this lane already say so.
  `m_cursorSavedSurfaceValid` is `b32[2]`.
- `b32` results in `GameMode.h` for `CCreditsState`; its `m_flashTimer`,
  `m_fadeCountdown` and `m_scrollReseedTimer` are `u32` (compiled, no byte
  changes, and `SetupTitle` loses a double cast); `FlashColor` returns
  `COLORREF`.
- `b32`: results of `CDisplayBuffers::LoadPageImage`, `RestoreLostSurfaces`,
  `CreateOverlay` and `HasOverlay`, the first parameter of `CreateOverlay`, the
  third of `CFader::RunFade` and `RunFadeStepped`, `drawShadow` and
  `centerText` of `DrawTextToFrontSurface`, and the parameter of
  `CPlay::LoadLevelWorld`, which `LoadLevel` gives its reload flag.
- `CreateOverlay`'s second parameter is `RenderBufferFlags`. Write 0x30000 as
  `RENDER_BUFFER_SYSTEM_MEMORY | RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW` in
  `GruntzMgr.cpp`, `MenuState.cpp` and `Play.cpp`.
- `WwdFlags` needs a member for bit 4: `CGameLevel::DispatchMove` then calls
  `ApplyMove` directly. `Demo.cpp` and `PlayAssetLoad.cpp` set it as a bare 4,
  `GameLevel.cpp` tests it.

## Names

- `CMD_SHOW_BOOTY_STATE` (0x8035) is the help command: F1 sends it
  (`Gruntz.rc`), the main menu's HELP item sends it, and it goes to
  `GAMESTATE_HELP`. `CMD_SHOW_HELP` (0x8021) goes to `GAMESTATE_CREDITS`.
  `CMD_SHOW_STATE0` (0x80ab) goes to `GAMESTATE_SPLASH` and `CMD_SHOW_STATE07`
  (0x8022) to `GAMESTATE_DEMO`.
- `CGruntzMgr::SetAssetRoot(char* path)` is `ShowSplash(char* titleName)`: it
  stores the splash state's title page name and sends the splash command.
- `g_attractStateCount` is `g_numTitles`: `GruntzMgr.cpp` counts the
  `\SCREENZ\TITLE%d` images with it.
- `CCreditsState`: `LoadCreditzAssets` is `ToggleDance` (it switches the
  "Now is the time at Monolith when we dance" mode and its music and loads
  nothing), `m_fxEnabled` is `m_dancing`, `m_fadeCountdown` is
  `m_danceTextCountdown` (it only times that text), `SetupTitle` is
  `LoadCreditsText`, `InitAttractTitle` is `DrawBackground`, `FinishState` is
  `StopVideo` (it clears `m_videoPlaying`), `m_videoHandle` is
  `m_moviePlayer`, `m_scrollStep` is `m_scrollSpeed` (pixels per second).
- `MainMenuBuilder.cpp` includes `HelpState.h` only for the string this lane
  removed; drop the include.
