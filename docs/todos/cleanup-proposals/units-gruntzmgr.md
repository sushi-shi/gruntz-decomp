# Proposals: units-gruntzmgr

- **`CMulti`'s destructor and three small virtuals are inline in the class.**
  Retail keeps `??1CMulti` (0x8d270) from `gruntzmgr`, behind
  `??_GCMulti` (0x8d240); our `multi` defines it. In `Multi.h`:
  `~CMulti() { CMulti::Term(); }` (`RVA(0x0008d270, 0x124)`),
  `GetType() { return GAMESTATE_MULTI; }` (`RVA(0x0008d1e0, 0x6)`),
  `UnusedPlayQuery() { return 0; }` (`RVA(0x0008d200, 0x3)`) and
  `GetGameFrameNumber() { return m_session->GetCommandTick(); }`
  (`RVA(0x0008d220, 0xa)`), `#include <NetMgr/NetMgr.h>` in place of
  `class CMultiMgr;`; the destructor leaves `Multi.cpp`, the three virtuals
  leave `GruntzMgr.cpp`. Compiled and linked: all four stay exact, things in
  another object 105 to 102, 0 unresolved. Unedited functions of `play` move:
  `SaveUnderAndDrawCursor` 100 to 99.98, three others up. Not made: `Multi.cpp`
  and `Multi.h` belong to another lane.
- **`CPlay::OnSharedAssetDirectoriesResolved` (0xd0030) is defined in
  `Play.cpp`**, empty, between `SetRezDirs` (0xcffe0) and
  `CountObjectsByCategory` (0xd0050), not inline in `Play.h`: retail keeps it
  from `play`, ours from `gruntzmgr`. Compiled and linked behind the change
  above: 102 to 101, no edited function lower. Not made: `Play.cpp` and
  `Play.h` belong to another lane.
- **`CGruntzMgr::IsValid` (0x83300) is inline in `GruntzMgr.h`**: retail has it
  between `~PlayerLatency` and `??_GCGruntzMgr`, behind the constructor that
  stores the vtable. Compiled: it stays exact and takes retail's place.
  Fourteen unedited functions of other units move through compiler state
  (`CAniPlayer::RenderCel` 99.64 to 77.15, `CSaveMgr::Decode` 100 to 83.76,
  `CSBI_Image::Draw` and `CSBI_MenuItem::Draw` 74.07 to 92.04), so it waits
  until no lane edits those units.
- **`GruntzMgr.h` includes too much.** `MidiMgr.h` and `GruntzMapMgr.h` come
  through it in front of `SaveMgr.h`; retail's `gruntzmgr` has the class
  order `CSaveMgr`, `CCommandMgr`, `CGruntMgr`, `CGruntzMapMgr`, `CVoiceMgr`,
  `CCheatMgr`, `CAmbientSoundMgr`, `CChatMgr`, `CDirectInputMgr`, `CMidiMgr`
  (destructors, 0x85b50 to 0x86089).
- **A row for `docs/todos/rule-exceptions.tsv`**, as `SerialObjectFactory.cpp`
  has one: include-order, `src/Gruntz/GruntzMgr.cpp` keeps the state and
  manager headers in retail's class-definition order
  (`config/cleanliness/include-order-pinned.tsv`).
