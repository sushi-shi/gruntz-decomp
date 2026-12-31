# Cleanup proposals: dialogs and save games

Changes this lane found but could not make, because they reach files of other
lanes, rename files or join units. Remove an item when it is done.

## Files and ownership

- `CBattlezDlgCustom`'s constructor (0x18030) and deleting destructor
  (0x180b0) belong to `CustomLevelDlg.cpp`, not `BattlezDlgColors.cpp`: the
  nine direction initializers of `customleveldlg` end at 0x1801a and a unit's
  initializers stand in front of its functions. Compiled there with
  `: CDialog(IDD, pParent) {}`; nothing else of the unit changes.
- `FileStream.cpp` is the tail of `Multi.cpp`. It follows `multi`'s last
  function (0xbd3c9) without initializers of its own, its global
  `g_gruntzLogFile` is defined in `Multi.cpp`, and one of its functions is
  `CMulti::WriteTag`, which `CNetSessionMgr` calls on its `CMulti` owner with
  `"[end]\n"`. The class `CFileLog` is ours: its functions are `CMulti`'s debug
  log, `OpenLogFile`, `CloseLogFile`, `OpenGruntzLog`, `IsLoggingEnabled`, with
  `WriteTag` as `WriteLog`, compiled out in this build. `Multi.h` declares
  them, `FileStream.h` and its includes in `GameLevel.cpp`, `GruntzMgr.cpp`,
  `LevelRezPath.cpp`, `Image.h`, `FileMem.h` and five DDrawMgr files go away.
  `SaveGame.h` no longer includes it.
- `SaveFrontBufferShot.cpp`, `ChainForward.cpp`, `SaveScreenshot.cpp`,
  `GlyphStringDraw.cpp` and `Fonts.cpp` are one object. The nine direction
  statics that `data_compgen.tsv` gives to `fonts` (0x24ea18 to 0x24eab0)
  enclose `g_tinyFont` (0x24ea58), and their initializers (0x114bf0 to
  0x114ead) stand directly in front of `SaveFrontBufferShot` (0x114ec0). No
  unit in between has an initializer. The font initializers at 0x115570 stand
  where the fonts are defined, in the middle of that file.
- `Dialogs.cpp` becomes `BattlezDlg.cpp` and `CustomLevelDlg.cpp`
  `BattlezDlgCustom.cpp`: each holds one RTTI-proven class, and ClassWizard
  names the file after it, as `BattlezDlgColors.cpp` already is.

## Helpers

- `CGruntzMgr::SetCheckpointPrompts(b32 enabled)`, inline in `GruntzMgr.h`
  beside `SetEasyMode`. `CCheckpointDlg::OnToggleCheckpointPrompts` written as
  `g_gameReg->SetCheckpointPrompts(doNotAsk->GetCheck() == BST_UNCHECKED);` is
  exact through a setter; a direct store of the member gives another register
  order (71%). The function holds the manager in a local for now.

## Types

- `CDialog(IDD, pParent)` in `BattlezDlgColors.cpp` (194, 195),
  `MultiStartDlg.cpp` (0xc5) and `MultiHelpDlg.cpp` (0xcb): the classes have
  their `enum { IDD }` now. In `MultiStartDlg.cpp`, `OnInitDialog` and
  `DestroyWindow` return `BOOL` as `Dialogs.h` declares them, and
  `SetPlayerColor` returns `b32`.
- `b32 append` for `saveFlag` of `SaveBackBufferShot` and
  `SaveOverlayBufferShot` (`ChainForward.cpp`), `flag` of
  `CDDSurface::SaveFile` and `SaveDispatch` and `mode` of `SaveBmp`: `SaveBmp`
  opens the file with `modeNoTruncate` and seeks to its end when it is set.
  They return `b32`.
- `GruntzMgr.cpp`: `CopySlot`, `FillSaveInfo`, `Quicksave` and the tests of
  `RunModalDialog` are `b32`; `FillSaveInfo`'s second parameter is the name
  the player gave, not a `snapshot`.
- `MsgParam` in `MsgParam.h` loses `m_slot` and `m_wndproc`; the dialogs were
  their only users. `m_intProc` goes with them.

## Bare numbers

- `IDS_SAVING_GAME` and `IDS_QUICKSAVING_GAME` (`SaveGame.h`) for `0x81a6` in
  `GruntzMgr.cpp` and `Play.cpp` and `0x81a7` in `GruntzMgr.cpp`.
  `IDS_TRAINING_WORLD_NAME` for `0x81ab` in `GruntzMgr.cpp`.
- `SAVESLOT_PRESENT` for the two `m_flags & 1` in `GruntzMgr.cpp`.
- `MULTI_START_WATCHDOG_TIMER` for the five `KillTimer(1)` in
  `MultiStartDlg.cpp`.
- `MultiplayerPlayerKind` (`MultiStartDlg.h`) is what the player-type box of
  both dialogs lists, `None` to `Human`: it moves to `Dialogs.h` as
  `PlayerType`, with `PLAYER_TYPE_NONE`, `PLAYER_TYPE_COMPUTER_EASY`, `_NORMAL`,
  `_DIFFICULT` and `PLAYER_TYPE_HUMAN`. `MultiStartDlg.cpp` writes 0, 4 and
  `+ 1` for it.

## Names

- Control ids get MFC's prefix, as `IDC_MULTI_*` and `IDC_NET_*` have it:
  `CTRL_PLAYER_*` and `CTRL_COLOR_LIST` of `Dialogs.h` and `CTRL_SAVESLOT_*`
  and `CTRL_SAVEDLG_*` of `SaveSlotCtrlId.h` become `IDC_...`.
  `IDC_MULTI_WORLD`, `IDC_MULTI_CUSTOM_WORLD` and `IDC_MULTI_GAME_NAME` name
  the same controls in `CBattlezDlg` and lose `MULTI_`.
- `CSaveGame`: `CheckMagic` is `IsCampaignComplete`, `SetMagic` is
  `SetCampaignComplete`, `SetCurLevel` is `SetCompletedLevel` and
  `CurrentLevel` is `GetCompletedLevel`. The members they read and write are
  renamed.
- `TempFileExists` is `SlotFileExists` (`LoadGameMenu.cpp`), with
  `CSaveGame::TempFileExistsAt`.
- `g_slotState` is `g_dialogSaveSlot`: a `SaveSlot*`, the slot that the info,
  delete and overwrite dialogs are about.
- `LevelPreviewDlgProc` is `GameInfoDialogProc` and `OkCancelDialogProc` is
  `SaveMessageDialogProc`, after their templates `GAME_INFO` and
  `GAME_SAVEMSG`.
- `SaveFrontBufferShot` (0x114ec0), a wrapper that drops the result, is
  `TakeScreenshot`, and `SaveFrontBufferShotImpl` is `SaveFrontBufferShot`, the
  third of the three `Save...BufferShot` functions.
- `WwdFile::ValidateMainBlock` is `WwdFile::GetBaseLevel`: it returns the
  number in the level name of a WWD header, which the custom level dialog
  shows beside the label "Base Level:", or -1.
- `CBattlezDlgColors::OnOkCommand` is `OnDblclkColorList`, the `LBN_DBLCLK`
  handler of its list.

## Still open

- `SlotCheatsUsed` (0xe57d0): retail loads the flag dword, masks it with 0xff
  and then takes bit 1. Some fifty forms were compiled: every byte type narrows
  the load, every dword type drops the mask.
- Unnamed for want of a caller: `BattlezNoOp`, `BattlezNoOpArg`,
  `CBattlezDlg::UnusedMsgHandler`, `FileLogNoOp`, `FileLogNoOpNext`.
