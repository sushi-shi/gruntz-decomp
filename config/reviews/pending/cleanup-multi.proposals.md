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
