# Cleanup proposals: multiplayer start dialog, lobby dialogs, latency list, chat box

Changes this lane found but could not make, because they reach files of other
lanes, rename files or join units. Remove an item when it is done. "Fits"
means retail's jump table (`gruntz verify thunk-order`).

## Names the jump table gives back

- `CBattlezDlg` has the same members as `CMultiStartDlg`, where they are
  renamed already. All of these fit its slots too:
  `OnPlayerTypeSelection0..3` are `OnSelChangeType1..4`, `OnPlayerColor0..3`
  `OnColor1..4`, `OnPlayerNameChange0..3` `OnChangeName1..4`,
  `OnPlayerNameKillFocus0..3` `OnKillfocusName1..4`, `OnMaxGruntzSelection0..3`
  `OnSelchangeMaxgruntz1..4`, `OnCustomWorld` `OnLoadCustom` and
  `OnWorldSelectionChange` `OnSelchangeMaplist`, all `protected`;
  `GetPlayerTypeControl` `GetTypeComboBox`, `GetMaxGruntzControl`
  `GetMaxGruntzComboBox`, `GetPlayerNameControl` `GetNameEditCtrl`,
  `GetPlayerColorControl` `GetColourButton` (returns `CButton*`),
  `SetPlayerTypeSelection` `SetType`, `GetPlayerTypeSelection` `GetType`,
  `GetMaxGruntzSelection` `GetMaxGruntz`, `SetMaxGruntzSelection`
  `SetMaxGruntz` (returns `void`, not `int`), `SetPlayerName` `SetName`,
  `SetPlayerColor` `ChangeColor(int, int)`, `PaintPlayerColorControls`
  `UpdateButtonColours`, `HandlePlayerNameChange` `HandleNameChange`,
  `ReadPlayerName` `HandleNameKillfocus`, all public. Its `DoDataExchange`,
  `OnInitDialog`, `OnOK`, `OnDrawItem` and `OnMeasureItem` are `protected`.
- ClassWizard names a handler after its control, so the control ids of both
  dialogs are proven with them: `CTRL_PLAYER_TYPE0..3` are `IDC_TYPE1..4`,
  `CTRL_PLAYER_COLOR0..3` `IDC_COLOR1..4`, `CTRL_PLAYER_NAME0..3`
  `IDC_NAME1..4`, `CTRL_PLAYER_READY0..3` `IDC_READY1..4`,
  `CTRL_PLAYER_MAX_GRUNTZ0..3` `IDC_MAXGRUNTZ1..4`, `IDC_MULTI_CUSTOM_WORLD`
  `IDC_LOAD_CUSTOM`, `IDC_MULTI_WORLD` `IDC_MAPLIST`, `IDC_MULTI_LATENCY`
  `IDC_NETLIST`, `IDC_MULTI_ECHO_LATENCY` `IDC_MULTIHELP`, `IDC_NETCHAT_SEND`
  `IDC_SEND`. `IDC_MULTI_GAME_NAME` loses `MULTI_`. This replaces the names
  the dialogs lane proposed.
- `Multi.cpp`: `NetSetupDlgProc` is `Multi_ServiceDlg` and `MultiJoinDlgProc`
  `Multi_JoinDlg`. One slot each, in the pattern the six dialogs of
  `LobbyDialogs.cpp` prove (18 of 18 with their `_Init` and `_UpdateButtons`).
- `CMulti::GetCommandDelay` is `GetCmdDelay`; it and `GetResendDelay` fit as
  `int` members. The program prints "Using CmdDelay of %d and ResendDelay of
  %d." and stores `_CmdDelay` and `_DynCmdDelay`, so `m_commandDelay` is
  `m_cmdDelay`, `m_resendInterval` `m_resendDelay` and `m_autoCommandDelay`
  `m_dynCmdDelay`, in `CMulti` and in the packet of `NetPackets.h`.
- The nine direction statics of `GruntDirStatics.h` are probably named by their
  compass letters: `E`, `N`, `S`, `W`, `NE`, `NW`, `SE` and `SW` hash to 0x45,
  0x4e, 0x53, 0x57, 0x181, 0x193, 0x196 and 0x1a8, which is retail's order in
  every unit, and of 182 globals in 42 units none lies between two of the
  first four, as only names that differ in one last letter allow. The centre
  lies between `SE` and `SW` (`None` and `ZERO` do). Some prefixes give the
  same order (`MoveE`, `PointE`), so the letters alone are the simplest
  reading, not the only one. With them every `.bss` window gets narrower.

## Helpers

- `CCheatMgr::AddNonCheat(const char* code, i32 cmdId)`, inline in
  `CheatMgr.h`, is added with this lane: `CChatBox::HandleTextInputKey` is
  exact only through it. `CCheatMgr::LoadCheatConfig` is exact through it as
  well (98.10 to 100, compiled): its first arm is

  ```cpp
  AddNonCheat(
      g_buteMgr.GetString(group, "Text", defStr),
      g_buteMgr.GetInt(group, "Value", IDX(CHEAT_KEVIN_LAMBERT_ALT))
  );
  ```

  and its second the same with `AddCheat(..., 0)`, without the two locals.
  `RegisterCheats` passes 1 in every call and can use it too. `AddCheat`'s
  last parameter and `CheatEntry::m_nonCheat` are `b32`.
- `CChatBox::~CChatBox() { Deactivate(); }`: `CPlay::LoadGameAssetNamespaces`,
  `CPlay::ReleaseResources` and `CMulti` call `Deactivate` directly before
  every `delete`, which is an inlined destructor; the sites become
  `delete m_chatBox` or `SAFE_DELETE(m_chatBox)`.
- `CMulti::GetCmdDelay` and `GetResendDelay` are inline in `Multi.h`. Their
  copies stand in `multistartdlg` directly behind `OnOK`, the only function
  that takes their addresses, as the copies of `PlayerName` and
  `BuiltInLevelName` stand behind their first users.

## Files and ownership

- `BzKindDispatch.cpp`, `KeyedList.cpp` and `LatencyList.cpp` are one object,
  `LatencyList.cpp`: the eleven functions of `CLatencyList` and its node stand
  together from 0x37910 to 0x38293 and no unit in between has an initializer.
  `PopulateOptions` comes first, then `Clear`.
- `LobbyDialogs.{h,cpp}` holds the dialogs of the running game, none of a
  lobby: `MultiDialogs.{h,cpp}`. `NetDialogCtrlId` of the header joins
  `NetLobbyCtrlId.h`.
- `ChatBoxOwner.{h,cpp}` is `ChatBox.{h,cpp}`. `NameRecord.cpp` and
  `GameInfoString.cpp` hold one class, `CGameInfo`, in one stretch (0x118040
  to 0x1185c0): `GameInfo.cpp`.
- The `NetLobby` namespace is ours: all twenty functions of `LobbyDialogs.cpp`
  fit at global scope. `g_curDlg` and `g_sessionFlag` in `NetLobby.h` leave it
  too. `g_curDlg` lies in `gruntzmgr`'s `.bss` block and is defined there.
  `g_sessionFlag` is written by `Multi_Dlg_OnTimer` and read nowhere.
- `g_multiState` is used by `MultiStartDlg.cpp` only: its `extern` leaves
  `Multi.h` and it becomes `g_multi`, which fits retail's order (the present
  name does not).

## Types and names

- `PlayerType` in `Dialogs.h` for `MultiplayerPlayerKind`, as the dialogs lane
  proposed; `MultiStartDlg.h` is empty then.
- `b32` for `BroadcastChatLine`'s `prefixPlayerName` and `echoLocally`, for the
  results of `VerifyCustomLevel`, `ExchangeLevelChecksums` and
  `AllActiveLatenciesWithin`, and for the results of `CGameInfo`'s members
  (`GameInfo.h`). `CGameInfo::CopyBody` takes a `const CGameInfoBody*`.
- `CMulti::m_lastSenderId` is `m_waitDialogReply`: it holds the value of
  `NETMSG_WAIT_DIALOG_REPLY`, the button id the waiting dialogs end with.
- `CChatBox::Configure` is `SetLayout`. `IDC_NET_LOBBY_LAUNCH` is
  `IDC_NET_MENU`: `Multi_MenuDlg` is the procedure Get Medieval runs on
  `MULTI_MENU` ("Another Player is Using the Menu", buttons Menu and Abort).

## Still open

- No name found that fits: `CMultiStartDlg::BroadcastPlayerSlotChanges`,
  `EnableChatControls` and `CommitReadySelection`, the classes `CLatencyList`
  and `CChatBox` with all their members, and the members of `CGameInfo`.
- `CMultiStartDlg::HandleTypeSelchange` (97.19): `slot` and `player` swap `esi`
  and `edi`, at register priorities 157 and 152. `UpdateMapControls` (99.72):
  three locals rotate between `ebx`, `ebp` and `edi`; the demo, linked three
  minutes before retail, has them in a third order.
