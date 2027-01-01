# Proposals: the network library's header and the multiplayer classes

"Fits" is the test of retail's jump table (`gruntz verify thunk-order`).
"Narrowed" means the slot is bounded by every name of ours that stands in
order, not by the proven ones only (next section).

## The jump table

- **Our fitting names narrow the slots about five times.** Of the 2,118 names
  that fit their slot, 2,096 stand in one ascending order of buckets. Bounding a
  slot by the nearest of those, instead of by the RTTI and library names only,
  leaves 1 to 8 buckets where the tool shows 10 to 100. That gave this lane its
  names, and it refuted four leads. A `--narrow` option of `thunk_order.py`: the
  longest ascending run of `table.fits` names, then the same window code. The
  search itself wants a compiled loop; a small C program tried about ten million
  names a second.
- **Twenty-two names fit the wide slot and not the narrowed one**, so each is
  wrong or has a wrong neighbour: `CCreditsState::StepVideo`,
  `CMultiStartDlg::OnUpdate` and `HandleTypeSelchange`,
  `CInitLevel::InitLevel26`, `CGruntzMgr::DumpMemoryStats`, `BrowseWeb`,
  `OnMusicMuteBegin` and `FadeInMusic`, `CGameApp::ShowError`,
  `CLevelTimer::AddTime` and `SetTime`, `CBootyState::ShowSecretz`,
  `CCommandMgr::AddCommand(int, unsigned char, unsigned short, unsigned short,
  unsigned char)`, `CGruntzWnd::OnKeyDown`, `CPlay::UpdateLogic` and
  `UpdateCursorSnap`, `CGruntPaletteTable::Init`, `CGrunt::ShowSelectedSprite`,
  `CGruntzStatusBar::SetWellLevel`, `CTileTriggerTransition::GetUserClassType`,
  `CMultiMgr::KeepEveryoneAlive` and `ProcessMessage`.
- **`CMultiMgr::ProcessMessage` against `CCompConAI::AddGruntz`.** The first
  hashes to bucket 25 and stands in front of the second, 24. Both cannot be
  right. `ProcessMessage` is kept: same name and types as `CMulti`'s, and
  protected as `ProcessSystemMessage` beside it, which fits a single bucket.
- **Refuted leads of this family**: `CMulti::HandleMessage` (it is
  `ProcessSystemMessage(void*, unsigned long)`), `ChooseService` with `struct
  CService` (3486 where 3478 and 3479 are left), `CMultiMgr::AllAcked` (1846
  where 1851 to 1856 are left; it is `IsEveryoneNetFrameAck`).
  `CMulti::WriteSettings` (3056) is refuted only if
  `CBootyState::GetRandomStartPoint` (3059) in front of it is right, a lead
  itself; `SaveDelaySettings` stays.
- **Leads, not applied**: `private: class CNetService* SelectNetworkService()`
  for `CMulti::SelectNetworkProvider`, our name with the word of the dialogs and
  the registry (`MULTI_HOSTSERVICES`, "Service"); `private: int
  UpdateGameFrame()` for `AdvanceGameFrame`, beside the fitting `DrawGameFrame`;
  `int ProcessMsg(unsigned long, unsigned char*, unsigned long)` for
  `CMultiPlayer::ProcessPacket`; `GetFirstAndLastNetFrame` for
  `GetNetFrameExtents`; `void SetEveryoneLagTime()` for `KeepEveryoneAlive`.
- **Still without a name: two structs.** The one `SendDataToOthers(X, unsigned
  long)` and `SendDataToPlayer(CPlayer*, X, unsigned long)` take, 3 and 11
  buckets: neither function tests it for `NULL`, as their void pointer sisters
  do, so a reference was tried beside the pointer, with and without `const`, as
  class, struct and union, for 8,000 single words and 34,000 pairs with nine
  prefixes and seven endings, and with the methods called `SendTo`, `SendMsgTo`,
  `SendMessageTo` and `SendPacketTo`. And the net frame itself, on `AddNetFrame`
  (1 bucket), `FindNetFrame` or `GetNetFrame` (3) and `SendDropMessage` (5): no
  spelling of `NetFrame`, `FrameInfo` or `NetMsg` fits two of them.

## For the lane that holds `GruntzMgr.cpp`

- **`g_localVersion` is `g_rezSync`**: the attribute `General/RezSync` is read
  into it. **`g_remoteVersion` is `g_gameVersion`**: a constant of the program
  that both sides send and compare. Neither is local or remote. The fields of
  the version message are renamed. `g_cfgWord`, sent between them and read by
  nobody, keeps its placeholder.
- The four are declared in `RezSync.h` now. That header is the public half of
  `GruntzMgr.cpp`'s globals; its own name says one of them.

## Code

- **`CNetWireMsg` can go.** Only `CMulti::ProcessMessage` uses the union. Its
  parameter is a `void*`, so `static_cast<CNetPlayerTablePacket*>(packet)` and
  its like do the same. Left alone because another lane may edit that body.
- **`HRESULT`** for the locals that hold DirectPlay's results in `Multi.cpp`
  (`hr`, `status`), as in `MultiMgr.cpp`; same reason.
- **`IsKeyDown(key)` and `WisKeyDown(key)`**: `NetStart.cpp` of Shogo and Blood II,
  whose author wrote the network library, defines them as `GetAsyncKeyState(key)
  & 0x80000000` and `& 0x80000001`, the two masks of `Multi.cpp` and
  `LobbyDialogs.cpp`. One header for the macros; `FontConfig.cpp` has 0x8000.
- **`MsgParam.h`**: `m_provider` and `m_player` have no user, and the one of
  `m_sessionListing` in `FillSessionList` goes with `ListBox_SetItemData(hList,
  itemIndex, listing)`, as the library writes it.
- `CNetMgr::FillSessionList` and the free `FillSessionList` of `Multi.cpp` are
  two functions; the second cuts the name out of the session string.

## Tables

- `config/exact/link-marks.tsv` tells stand-ins under old names: the thunk rows
  of `multi`, `multimgr` and `multiplayer` for 0xb86c0, 0xbad00, 0xbcc10,
  0xbf1d0, 0xbf700, 0xbf7c0, 0xc0290 to 0xc0430, 0xc04f0, 0xc0590, 0xc0f10,
  0xc0fa0, 0xc11b0, 0xc1230, 0xc12e0 and 0xba1a0 can go, the names fit. The
  `bss` row of 0x24aca8 becomes `?s_freeList@NetFrame@@2VCPtrList@@A`. The two
  `order` rows of `netmgr` (0x178590, 0x178750) name `SelectCurrentProvider`,
  `AddSession`, `FillProviderList` and `ClearSessions`.
- `config/reviews/enum-reuse.tsv`: the rows of `NetConnectionType.h` and
  `NetSlotState.h` move to `ConMgr.h` and `MultiPlayer.h`.
