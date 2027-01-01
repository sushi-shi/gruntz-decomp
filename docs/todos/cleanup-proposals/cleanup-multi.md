# Cleanup proposals: the multiplayer state, its manager and players, the start dialog

Changes this lane found but could not make, because they reach files of other
lanes. Remove an item when it is done. "Fits" means retail's jump table
(`gruntz verify thunk-order`).

## For the lane that holds `GruntzMgr.cpp`

- **The three small virtuals of `CMulti` are inline in the class.** Its
  destructor is, since this lane. `GetType` (0x8d1e0), `UnusedPlayQuery`
  (0x8d200) and `GetGameFrameNumber` (0x8d220) are defined in `GruntzMgr.cpp`,
  so both files change together. Delete the three definitions there and write
  in `Multi.h`, with `#include <NetMgr/NetMgr.h>` in place of
  `class CMultiMgr;`:

  ```cpp
  RVA(0x0008d1e0, 0x6)
  virtual i32 GetType() OVERRIDE {
      return GAMESTATE_MULTI;
  }
  RVA(0x0008d200, 0x3)
  virtual i32 UnusedPlayQuery() OVERRIDE {
      return 0;
  }
  RVA(0x0008d220, 0xa)
  virtual i32 GetGameFrameNumber() OVERRIDE {
      return m_session->GetCommandTick();
  }
  ```

  Compiled and linked on this lane's tree: all four stay exact, 0 unresolved.
  Of the unedited functions only `play`'s move: `SaveUnderAndDrawCursor` 100 to
  99.98 with its best score held, four others up.
- **`CMulti::LoadAndSynchronizeLevel(int)` is `RestartLevel(int)`.** It fits at
  0.62%, the second name tried, and it is what the Restart button posts. Its one
  caller is `CGruntzMgr::OnCommand`, the case `CMD_MULTI_LOAD_LEVEL`.
- **`CMulti::RequestMultiplayerPause()` may be `OnPause()`**: it fits at 1.34%,
  the fourth name tried, lead. Its caller is in `GruntzMgr.cpp`.
- **`CMulti::m_session` is the `CMultiMgr`**: `m_multiMgr`, with `Session()`
  becoming `MultiMgr()`. `GruntzMgr.cpp` reads both, `LobbyDialogs.cpp` one.

## Files and ownership

- **`FileStream.cpp` is the tail of `Multi.cpp`: a merge, not a split.** It has
  been a file of its own here, and retail gives it no object. Its functions
  (0xbd3e0 to 0xbd4a3) follow `multi`'s last one (0xbd3c9), and no initializer
  stands in front of them, as one does in front of every neighbour (`multi`,
  `netlobbydialogs`, `multihelpdlg`, `multimgr`: `xcu` in `link_order.tsv`).
  Their only global, `g_gruntzLogFile`, lies inside `multi`'s `.bss` block in
  retail's hash order, and one of them is `CMulti::WriteTag`. Move the seven
  functions behind `CMulti::UpdateGameplayInput`, take the `filestream` rows out
  of `units.toml` and `link_order.tsv`, and make `CFileLog`'s functions members
  of `CMulti`. `FileStream.h` is included by files of other lanes. 29 names
  for the open function and 27 for the close were tried on both classes, none
  fits.
- **`CPtrListPool<GruntRec>::s_freeList` is a class static of the record**, as
  `s_freeList` is one of `CGruntzSingleCommand` and `CGruntzMultiCommand`; the
  template has this one instance. The record's own class name is not known, so
  the `.bss` order cannot test it. `PtrListPool.h` goes away with it.
- **`NET_COMMAND_RING = 128` in `NetPacketLayout.h`** for the extents of
  `CMultiMgr::m_commandByTick` and `m_commandRecords` and the loops and
  remainders over them in `Multi.cpp` and `MultiMgr.cpp`.
- `NetMsgId.h`: the seventeen `STAT_` enumerators repeat a `NETMSG_` value each.
  Nothing of this lane uses them any more; they can go. `NetCommandFlags` of
  `MultiPlayer.h` belongs to `NetPacketFlags` there.
- `NetMgr.h` holds `CMultiMgr`, `CMultiPlayer` and the packets of the game,
  which no NetMgr file uses: they belong to headers of their own beside
  `Multi.h`.

## Names

- **The command packets: `Out` and `In`.** `virtual unsigned long
  Out(unsigned char*, unsigned long)` for `EncodePacket` and the same with `In`
  for `DecodePacket` fit both classes each, four slots of four (chance 3 in
  10^9 for one pair). They were the only pair to fit among 15 million
  two-sided names, where 0.05 were to be expected, and of 194 million longer
  ones none reads as words. `GruntzCommand.h`, `CommandMgr.cpp` and one call
  each in `MultiMgr.cpp` and `MultiPlayer.cpp`; the buffers become `u8*`.
- `CMultiMgr::Dispatch` is likely `protected: int ProcessMessage(unsigned long,
  void*, unsigned long)`: name and types of the proven `CMulti` member, 0.22%.
  No other member of the class fits as protected, so it was left.
- Leads, one slot each, not applied: `CMulti::SaveDelaySettings` `void
  WriteSettings()` (0.87%), `HandleSystemMessage` `int
  HandleMessage(DPMSG_GENERIC*, unsigned int)` (0.37%), `SelectNetworkProvider`
  `private: struct CService* ChooseService()` (0.77%), `CMultiMgr`'s
  `AllPeerWindowsReached` `int AllAcked(int)` (0.64%).
- The struct the two-argument `SendDataToOthers` and `SendDataToPlayer` take was
  searched as `class` and `struct` with 1.4 million names on both slots: nothing
  sensible. The record of `SendDropMessage` has five slots and the same result.

## Types

- `CMiniMap` and `CGruntzChatBox` have destructors that call `Term()`: `CMulti`
  and `CPlay` hold the pointer in a local, call `Term` and delete, which is what
  an inlined destructor leaves. `SAFE_DELETE` without them costs 7 points in
  `CMulti::Term`.
- `CPlayer::GetPlayerId()` returns the id by value: four functions are exact
  only with the result in a local first. An earlier pass found that the value
  form disturbs `GetPlayerCaps` and `Receive` in `NetMgr.cpp`, so both need a
  look together.
