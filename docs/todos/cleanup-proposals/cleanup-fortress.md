# Cleanup proposals: the fortress, marker and candy logics

Changes that reach files of other lanes, with the evidence. Slots are those of
`gruntz verify thunk-order`; `.bss` pairs are those of `gruntz verify bss-order`.

## Names retail gives back

- **`struct CGameObject` is `class CDynamic`.** All 24 constructors of these
  files that take the object fit their jump slots as
  `??0C<logic>@@QAE@PAVCDynamic@@@Z` and none fits with our name. It is the only
  hit of six or more among 5.9 million names tried (2.9 million words, as
  `struct` and as `class`). The level editor calls the same flag word "Dynamic
  Flags". Every signature with a `CGameObject*` has to take it before its own
  name can be tested, so do this one first.
- **`CActRegPool<T>::s_table` is a public static member `m_stateMap` of the
  logic**, of type `zDArray<int (CUserLogic::*)()>`. With it all 34 neighbouring
  pairs in ten units stand in retail's `.bss` order; no other of the names
  tried puts more than 29 there. It agrees with `BuildStateMap`, found
  independently from the jump table. Done for the 18 logics of these files. The
  others follow, then `CActRegPool` and `DispatchRegisteredAct` go from
  `ActReg.h`: the plain body is exact in all 18,
  `if (m_stateMap[id] != NULL) { (this->*m_stateMap[id])(); }`.
- **The seven free registrars are `static void C...::BuildStateMap()`.** 7 of 7
  slots: `RegisterGruntStartingPointActions`, `RegisterWormholeLogic`,
  `RegisterLogic` (the puddle), `CTeleporter_RegisterActs`,
  `RegisterWarlordActions`, `RegisterSimpleAnimLogic` and
  `RegisterMenuSparkleActions`. Declared in `ObjTypeRegistrars.h`, called from
  `GameObjectLogicTypes.cpp`. The hazard lane's free registrars are probably the
  same.
- **State handlers are named for the state.** `AdvanceAnim` is `int Wait()` in
  `CAniCycle`, `CSingleFrameMessage`, `CSimpleAnimation`, `CEyeCandyAni`,
  `CFrontCandyAni`, `CBehindCandyAni` and `CMenuSparkle`, and `int Idle()` in
  `CExitTrigger`, `CGruntCreationPoint`, `CFortressFlag` and
  `CSingleAnimation`. Test both on the other classes that have an `AdvanceAnim`.
- **The function that enters a state is `Set<State>`.** The warlord's six fit 6
  of 6. Three have callers outside these files: `ResolveDeathAnimation` is
  `SetDeath`, `ResolveJoyAnimation` is `SetJoy`, `NotifyFortUnderAttack` is
  `SetPanic` (`GooWellMgr.cpp`, `GruntzMgrCmd.cpp`, `Play.cpp`,
  `SpriteLoaders.cpp`, `TriggerMgr.cpp`).
- `CGruntPuddle::Place` is probably `Init`: `int Init(int, int, int, int)` fits,
  but it is one slot, and `Drop` fits as well. Called from `TriggerMgr.cpp` and
  `TriggerMgrGrid.cpp`.
- Not found: the 25 `Dispatch...Logic` functions (no prefix or suffix of 2.2
  million fits eight of them with a `CDynamic*` parameter), `GetTypeTag` and
  `SerializeDispatch`.
- The nine direction statics of `GruntDirStatics.h` very probably end in `E`,
  `N`, `S`, `W`, `NE`, `NW`, `SE` and `SW` behind one prefix: retail has them in
  that order, which is the order of those letters in the hash. The buckets of
  `m_stateMap` bound them: the first four lie between 0x011 and 0x120, the rest
  between 0x17f and 0x1ae. The prefix is not found, nor the centre's name.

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
