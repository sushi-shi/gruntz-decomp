# Cleanup proposals: the fortress, marker and candy logics

Changes that reach files of other lanes, with the evidence. Slots are those of
`gruntz verify thunk-order`; `.bss` pairs are those of `gruntz verify bss-order`.

## Names retail gives back

- **The function that enters a state is `Set<State>`.** The warlord's six fit 6
  of 6. Three have callers outside these files: `ResolveDeathAnimation` is
  `SetDeath`, `ResolveJoyAnimation` is `SetJoy`, `NotifyFortUnderAttack` is
  `SetPanic` (`GooWellMgr.cpp`, `GruntzMgrCmd.cpp`, `Play.cpp`,
  `SpriteLoaders.cpp`, `TriggerMgr.cpp`).
- `CGruntPuddle::Place` is probably `Init`: `int Init(int, int, int, int)` fits,
  but it is one slot, and `Drop` fits as well. Called from `TriggerMgr.cpp` and
  `TriggerMgrGrid.cpp`.
## Helpers that return a `Coord`

`include/Gruntz/ObjectCoordInline.h` (new) has `ScreenPos(object)`,
`FrameSize(image)` and the macro `CENTER_OBJECT_ON_TILE(object)`. Eleven
constructors are exact through them.

- When `CUserLogic::GetScreenPos()` returns its `Coord`, as the hazard lane
  proposes, `ScreenPos(m_object)` becomes that call.
- `FrameSize` is probably `Coord CImage::GetSize() const`.
- Move the other users of `SNAP_OBJECT_TO_TILE_CENTER` over. Measured before
  the rebase, with the macro changed and nothing else: `CVoiceTrigger` 92.51 to
  98.92, `CGrunt::StartDeath` 97.71 to 98.49, `CInGameText` 97.01 to 80.13,
  `CStaticHazard` 95.25 to 92.26. The last two run out of inline budget:
  `RegisterLogicTypesOnce` is no longer expanded.
- **Constructors read plain fields.** `CInGameText` is exact with the snap once
  `GetGameMode()`, `GetEasyMode()` and `GetHealth()` are the fields. The budget
  leaves room for 16 inline calls in `CGruntCreationPoint`'s constructor, and
  with the accessors there are 17. So an accessor in a logic's constructor needs
  evidence of its own.
- `CKitchenSlime` goes from 99.70 to 99.97 with a by-value
  `Coord TileCenter(x, y)` for its two speed fields.
- `CLevelPlane::SnapToTileCenter` (0x311e0) and `CGruntzMgr::GetRect` (0x8e3a0)
  return the address of their first argument in EAX: they return a `Coord` and
  a `RECT` by value. `Coord::Set` (0x75a10) returns `this`, so it may be the
  constructor `Coord(i32, i32)`.

## One lookup helper, 23 places

Retail has the same code wherever a registered object is looked up by its id:
`test eax, eax / je L / mov eax, [found] / L:`, so on a miss the zero that
`Lookup` returned is the result. It stands at 23 places in 11 units, among them
`CLevelTimer::Tick`, `CTriggerMgr::UpdateFrame`, `CTriggerMgr::Load`,
`CPlay::ClearPlacedObjects` and both functions of `CExitTrigger` below 100. We
have it at 2. About 25 spellings were compiled: a conditional expression or an
early return becomes `neg / sbb / and`, and clearing the variable leaves a store.
Only reusing `Lookup`'s result as the pointer gives retail's branch, with
`cmp eax, ebx` for `test eax, eax`; nobody writes that, so it is not in the
source. The spelling is open.

## Smaller ones

- `100000` as the base of the layer sorted by screen y is
  `SORTKEY_ROLLING_BALL_BASE` in `SortKeyLayer.h` and a bare number for grunts,
  eye candy and the fortress flag. One name for all, such as
  `SORTKEY_SCREEN_Y_BASE`.
- Names for the -1 arguments of `CVoiceManager::PlayVoice` (any variant, default
  priority, default percent) and for the 17 passed to `CGameText::AddMessage`
  as a colour.
- `b32` for `usingToy` of `CGruntPaletteTable::GetShadeTable` and for
  `advanceImmediately` of `CWapX::SwitchAnimationByName`; `return false` in the
  `SERIALIZE_USER_LOGIC...` macros of `UserLogic.h`.
- `GruntzPlayer::m_focusX` and `m_focusY` as one `Coord`.

## Ledgers

- `docs/todos/rule-exceptions.tsv`: remove `0x045270` and `0x045100`. Both are
  exact with `GetRandom(6000, 30000)` and `ClockInterval::Start`.
- `docs/todos/syntactic-recovery.tsv`: `0x0ab310` still stands; `0x045d30` is
  above its lost score now (97.06, was 97.00).
