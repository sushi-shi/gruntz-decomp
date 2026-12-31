# Cleanup proposals: menus

Changes this lane found but could not make, because they reach files of other
lanes, rename files or join units. Remove an item when it is done.

## Files and ownership

- `g_versionRect` (0x245cc8, `MapMgr.cpp`) and `g_menuTextRect` (0x245d88,
  `MainMenuBuilder.cpp`) are the two copies of one header static:
  `static CRect s_versionRect(5, 453, 635, 478);` in `MainMenuBuilder.h`, the
  header `MenuState.cpp` and `MainMenuBuilder.cpp` share. No other code in the
  image builds this rectangle, both copies stand first in their unit's `.bss`
  block in front of the nine direction statics, and the second one has no
  reader.
- The nine direction statics at 0x245cd8 to 0x245d58 and their initializers
  (0x9fb20 to 0x9fdd9), with the rectangle's (0x9fdf0, 0x9fe10), belong to
  `MenuState.cpp`, not `MapMgr.cpp`: a unit's initializers stand in front of
  its functions (`loadgamemenu` 0x9dd40 to 0x9dfc0, `mainmenubuilder` 0xa0ec0
  to 0xa1190), `mapmgr` has no room for its own between 0x9e64c and 0x9e700,
  and the initializer table has one block of ten for the two units (0x208c00
  to 0x208c24).
  `MenuState.cpp` includes `GruntDirStatics.h`, `MapMgr.cpp` does not. The
  copies in `data_compgen.tsv` change owner from `mapmgr` to `menustate`.
  Compiled together with the item above: no function of the three units
  changes and the initializers come out in retail's order.
- `g_joystickDevices` (0x245574) is defined in `GruntzMgr.cpp`, between
  `g_inputMgr` and `g_gameplayInput`; `CGruntzMgr::Run` creates it from
  `g_inputMgr`.
- `g_versionMajor`, `g_versionMid` and `g_versionMinor` (0x251608 to 0x251610)
  are defined in `WinMain.cpp`, behind `g_pApp` and in front of
  `g_buildNumber`: `WinMain` reads the four from the FileVersion string.
  `MenuVersion.h` then declares all four and is named for them.
- `CMenuState` moves from `GameMode.h` to `MenuState.h`, which now only
  includes `GameMode.h`. Its destructor (0x8ce60) is inline there, as the
  front-end states list says.
- `LoadGameMenu.cpp` and `.h` become `LoadGameDialog`: the file holds the
  `GAME_LOAD` dialog, the twin of `SaveGameDialogs.cpp`, and no menu.
- `menutree` has `flags = "cpp-rtti"` in `config/units.toml`; `menupage` and
  `menuitem`, from the same archive, have `cpp`. No byte depends on it
  (compiled both ways).

## Helpers

- `CInputDeviceGroup::IsPressed(u32 buttons)`, inline in
  `DinMgr2/InputDeviceGroup.h`: the loop that tests every device for a button.
  `MenuState.cpp` has it as a file-local function now and uses it for six
  buttons. The same loop stands in `SplashState.cpp` (`IsAdvanceRequested`),
  `HelpState.cpp`, `Demo.cpp` and `AttractState.cpp`. With it
  `CMenuState::HandleControllerInput` goes away: written straight into
  `Render` the chain is still exact, with `CInputDeviceGroup::Poll()` of the
  front-end states list as well.
- `CImageSet::GetFirstFrame()`, inline in `DDrawWorker.h`:
  `m_frames.GetAt(m_minIndex)`. It replaces
  `IMAGE_SET_FRAME_AT_UNCHECKED(set, set->GetMinIndex())` at 13 sites in
  `MenuTree.cpp`, `MenuPage.cpp`, `GruntzMgr.cpp`, `SBI_MenuItem.cpp`,
  `StatusBarMgr.cpp`, `Play.cpp` and `ChatBoxOwner.cpp`. Compiled everywhere:
  no function loses its best score.

## Types

- `b32` results of `CMenuState` in `GameMode.h`; the definitions already say
  so. `m_activateCueDurationMs` is `u32`: it is added to `timeGetTime()`.
- `BuildMainMenuTree` returns `b32`, and its unused second parameter is a
  `GameStateId`.

## Names

- `CMenuState::StopMusicChain` is `StopMusic`, the pair of `StartMusic`;
  `BuildVersionString` is `DrawVersionString`: it formats the text and draws
  it on the overlay. `CommitState` is declared and has no body.
- `MENUSTATE_NORMAL`, `MENUSTATE_SELECTED` and `MENUSTATE_DISABLED` are
  `MENU_ITEM_NORMAL`, `MENU_ITEM_SELECTED` and `MENU_ITEM_DISABLED`: states of
  a menu item, not of `CMenuState`. `MainMenuBuilder.cpp` uses them.
- `GruntzLoadGameDlgProc` is `LoadGameDialogProc`, `DrawSaveGameMenu`
  (`SaveGameDialogs.cpp`) is `SaveGameCommand`: it handles the save dialog's
  buttons and draws nothing. `g_saveDlgSink` is defined in
  `SaveGame.cpp` and used only in `SaveGameDialogs.cpp`: a file static
  `s_saveDlgSaveGame` there, as the load dialog's is.
- Command ids, from their handlers and from the menu item that sends them:
  `CMD_RESTART_LEVEL` (0x8170) plays the logo movie, `CMD_RESTART_WORLD`
  (0x8171) the intro, `CMD_RESTART_WORLD_NO_CURSOR` (0x8172) the intro without
  the cursor loops, `CMD_RESTART_GAME` (0x8173) the final movie: menu items
  `LOGO`, `INTRO`, `FINAL`. They become `CMD_PLAY_LOGO_MOVIE`,
  `CMD_PLAY_INTRO_MOVIE`, `CMD_PLAY_INTRO_MOVIE_NO_CURSOR` and
  `CMD_PLAY_FINAL_MOVIE`; the macros `RESTART` and `RESTART2` are
  `PLAY_MOVIE_FROM_MENU` forms.
  `CMD_CAPTURE_WORLD` (0x8042, `CUSTOMLEVELZ`) asks for a custom level and
  starts it: `CMD_CUSTOM_LEVEL`, with `CGruntzMgr::CaptureWorldFile`.
  `CMD_CONTINUE_AT_MAX_LEVEL` (0x8174, `QUICKSTART`) is `CMD_QUICK_START`,
  `CMD_CONFIG_SETTINGS` (0x80e2, `OPTIONZ`) is `CMD_OPTIONS`.
  `CMD_NEXT_STATE` (0x8036) is `CMD_PREVIOUS_STATE`, with
  `CGruntzMgr::SwitchToNextState`: it leaves the current state for the one
  suspended below it.
- `MainMenuBuilder.cpp` passes 13 command ids as bare hexadecimal numbers;
  each has an enumerator.
