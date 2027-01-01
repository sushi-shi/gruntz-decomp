# Proposals: menus, dialogs and options

Changes this lane found but could not make, because they reach files of other
lanes, rename files or need a decision. "Fits" is the test of `gruntz verify
thunk-order`; a percentage is the chance that an unrelated name fits the slot.
Remove an item when it is done.

## How retail names what stands beside a dialog procedure

The helpers do not repeat the procedure's name. They are `<Short>_<Verb>`,
with the last word of the resource or nothing in front, and the verbs repeat:
`InitDialog`, `FillDialog`, `ReadDialog`, `ResetDialog`, `OnCommand`,
`RestoreSettings`, `Update<X>Controls`. Nineteen functions fit that way:
`Audio_` (8) and `Display_` (2) for `Config_AudioDlg` and `Config_DisplayDlg`,
`Save_` (2) and `Load_` (2) for `SaveMgr_SaveDlg` and `SaveMgr_LoadDlg`, and no
prefix in `AdvancedOptions.cpp` (3) and `CustomWorldDialog.cpp` (2). Get Medieval still has the
dialog `CONFIG_AUDIO`; look for a lost dialog name there first. The same
verbs with 65 prefixes on the free functions of the other units gave nothing.

## Renames with callers in other lanes' files

- `CState::FadeSineToBuffer` is `DissolveFadeIn` (0.32%), the third of
  `DissolveFade`, `DissolveFadeOut` and `DissolveFadeIn`, which fit their three
  slots together with the types of `CircleFadeIn`. 19 calls: `HelpState`,
  `MenuState`, `CreditsState`, `LevelPreview`, `BootyStateActivate`, `Multi`,
  `Play`.
- `CState::LoadAndPresentTitlePage` is `LoadAndDisplayScreen` (0.55%): it calls
  `LoadScreen` and `DisplayScreen`. 11 calls: `Attract`, `HelpState`,
  `CreditsState`, `Multi`, `SplashState`.
- `CMultiStartDlg::EnableChatControls` is `UpdateGameSettings`: the empty
  function at the same place in `CBattlezDlg` fits the same name.
- `CChatMgr::AddMessage` is `int AddString(const char*, unsigned long, unsigned
  int)`, beside `DrawString` and `DrawCenteredString`: `GruntzMgr`, `Multi`,
  `FortressLogic`.
- `CChatMgr::DrawCenteredString` fits with a `CString*`. `DrawCenteredPageText`
  and the three functions behind it in `Tools.cpp`, `GlyphStringDraw.h` and
  `EngStr.h` hold the text const, so it is const here.
- The control ids of `Dialogs.h` are settled by the handlers the jump table
  proves, in the verdicts of `names.tsv`: `IDC_TYPE1` to `4`, `IDC_COLOR1` to
  `4`, `IDC_NAME1` to `4`, `IDC_MAXGRUNTZ1` to `4`, `IDC_READY1` to `4`,
  `IDC_AGAIN`. Two lanes have put them off because the other one holds a user.
  Nobody holds `MultiStartDlg.cpp`, `BattlezDlgColors.cpp` or
  `CheckpointDlg.cpp` now: do it in one commit with `Dialogs.cpp`.
- `CPlayerSlot::GetBattlezAiController` and its member are `GetCompConAI` and
  `m_compConAI`, after the class (26 calls).

Leads, one slot each, not applied: `CCheatMgr::AddCheat` as `SetCheat(const
char*, unsigned int, unsigned long)`, `RegisterCheats` as `SetDefaultCheats`,
`CheckCode` as `TryCheat`, `CPlayerSlot::Deactivate` as `DeactivateCompCon`,
`CState::UnusedStateAction` as `UpdateMenu`, `SetRegBool` of
`AdvancedOptions.cpp` (in the source, the weakest name there).

## Files

The link order is alphabetical by file name, so it tests these:

- `FontConfig.cpp` is `ChatMgr.cpp`: it holds `CChatMgr` and stands between
  `ChatBoxOwner.cpp` and `CheatMgr.cpp`.
- `VideoConfig.cpp` and `VideoOptions.cpp` stand between `Battlez...` and
  `ConMgr.cpp`: `Config_Audio.cpp` and `Config_Display.cpp`, as
  `Edit_Attribs.cpp` and `Edit_Rects.cpp` are named. `Config_DisplayDlg` and its
  two helpers then get a header of their own.
- `GruntzPlayer.cpp` stands between `Play.cpp` and `PlayAssetLoad.cpp` and holds
  `CPlayerSlot`: `PlayerSlot.cpp`. The header of that name holds two enums
  today and would take the class.

## Headers and types

- `QuestLevel.h`: the 32 enumerators `QUESTLEVEL_AREA<n>_STAGE<n>_END` are
  second names of `QUESTLEVEL_AREA<n>_STAGE<n>` and have no user left.
  `IsTrainingLevel`, file-local in `SaveGameDialogs.cpp`, belongs there.
- `Wap32/Object.h` declares nothing; drop it with its includes, as `Wnd.h` went.
- `MsgParam.h`: `m_icon`, `m_hwnd`, `m_slot`, `m_wndproc` and `m_intProc` have
  no user.
- `GruntzPlayer.cpp` carries the hundred includes it got when it was cut from
  `Play.cpp` and needs about ten. Not done: it changes what stands in front.
- `VideoOptions.cpp` has two control ids as numbers. 1237 is the check box
  "Special Effects" of Get Medieval's `CONFIG_DISPLAY`, which Gruntz no longer
  carries; 1135, the high detail switch, is not in that dialog.
- `ChatBoxOwner.cpp` passes 0 for `CHEAT_ENTRY_NO_FLAGS`.
- `RunCustomWorldDialog` belongs to `CustomWorldDialog.h`; `GruntzMgr.h`
  declares it.
- `g_colorNames` and `g_difficultyNames` still stand in `Play.cpp`, which is not
  a file of this lane; `GruntzPlayer.cpp` is their only reader.

## Rule exceptions to take out

- `docs/todos/rule-exceptions.tsv`, 0x021d80 (`CChatMgr::Update`): the function
  is exact with `delete message;` inside `if (message)`. The two allow entries
  in `compiler_artifacts.py` are gone.

## Refuted or not found

- Forms: `CMenuState::OnEnter` and `OnRebuild` have the loading of the title
  screen written out twice; as one inline they fall to 86 and 84.
  `CPlayerSlot`'s constructor does not call `Clear` (97 and 90).
- `CMenuTree`: 6 million class names of up to three words about menus on its
  destructor, with some forty names each for `InitializeMembers` and
  `BuildMainMenu` at once; nothing reads like a name.
- `SaveSlot`: 490 million names of two words and some 180 million of three
  about saved games, as class and struct with six kinds of affix, on thirteen
  functions, among them `Encode` and `Decode`, overloads of `SetSlot`, and
  `Info_InitDialog`. No name fits more than five.
- `SlotCheatsUsed` (88.89): sixteen more forms (inline helpers with byte
  parameters, bit fields, copies); every byte type narrows the load, every
  dword type drops the mask.
