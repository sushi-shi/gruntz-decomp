# Proposals: projectiles, dropped objects, icons and action areas

Changes the lane found and did not make, because they reach files of other
lanes. Scores in this file were measured in a trial and then reverted.

## Names the jump table gives back

Found with word lists on whole families, as in
`docs/todos/cleanup-proposals/jump-table-names.md`; none of these is in that
file yet.

| ours | retail | slots |
| :-- | :-- | --: |
| `struct CGameObject` in the constructor of every logic | `class CDynamic` | 68 of 68 |
| `DispatchActionAreaLogic(CGameObject*)` and the other dispatchers | `int ActionArea(CDynamic*)`: the name the game registers for the logic | 74 of 74 |
| the handler of act "A" (`Update`, `AdvanceAnim`, `Tick`, ...) | `int Idle()` | 39 of the 51 registered for "A", and 2 for "B" |
| `AdvanceAnim()` of `CAniCycle`, `CBehindCandyAni`, `CEyeCandyAni`, `CFrontCandyAni`, `CMenuSparkle`, `CSimpleAnimation` | `int Wait()` | 6 of 6 |
| `LaunchProjectile(PickupType, ...)` of `CProjectile`, `CBoomerang` | `virtual int Init(int, int, int, int, int, int, int)` | 2 of 2 |
| `RecordFrameTick()`, `StepAttackFire()` of `CUserLogic`, `CGrunt` | `int Bump()`, `int Attack()`, beside the `Hit()` the file has: `DispatchLogicHit`, `DispatchLogicBump` and `DispatchLogicAttack` call the three | 2 of 2 each |

- Replacing only `struct CGameObject` by `class CDynamic` makes 69 of 214 names
  fit: the 68 constructors and one that chance explains. The rest have another
  mistake as well, or another class there.
- The two "B" handlers that are `Idle` are `CGruntPuddle::Remove` and
  `CTeleporter::Update`; their "A" handlers are something else.
- `CGruntPuddle::Idle` and `CGruntStartingPoint::Idle` exist in our source: the
  first is on the wrong function.
- Not found: `GetTypeTag` as `int`, `unsigned int` or `unsigned long` of up to
  two words, `SerializeDispatch` with `CDynamic*` last.
- Single slots, sensible names, for a second look when the callers' files are
  open: `int CInGameIcon::GiveToGrunt(int, int)` for `TryGivePickupToGrunt`
  (0.22%), `int CInGameIcon::SetColor()` for `ApplyPickupPalette` (0.42%).
  `CDroppedObject::Dropping` (0.15%) and `CActionArea::Init(int)` (0.52%) are in
  the source now.

## Serialization

- `CWapX::SerializeAnimationState` belongs in the game's precompiled header,
  beside `CWapX`. Retail has its body at `0x8c00`, directly behind `~CWapX` in
  the tail of the ActionArea object. With `WapSerializationInline.h` included by
  `include/Gruntz/StdAfx.h` our object has it in that place too, no caller
  expands it, and the last ordering disagreement of `ingameicon` goes away. The
  rest of the tree only moved through compiler state (14 up, 18 down).
- So `WapSerializationInline.h` does not fold into `SerialRefMacros.h`: its
  body goes to the prelude or `UserLogic.h`. Only its two new macros,
  `SERIAL_READ_OBJECT_REF` and `SERIAL_WRITE_OBJECT_REF`, go to
  `SerialRefMacros.h`. The header then disappears.
- Those two macros count, then declare their own `id`. With them
  `CProjectile::SerializeDispatch` and `CInGameIcon::SerializeDispatch` are
  exact. They replace `SERIALREF` (`SerialRecordMacros.h`, used by `Grunt.cpp`
  and `StatusBarMgr.cpp`) and the open-coded references in `HazardLogic.cpp`,
  `Play.cpp` and `StatusBarMgr.cpp`. Not measured there.
- `SERIAL_READ_ANIMATION` and `SERIAL_WRITE_ANIMATION` take the caller's name
  buffer. In `CProjectile` that buffer stands inside the loop.

## Helpers

- `CTriggerMgr::GivePickup(playerIndex, unitIndex, type, ...)`, inline in
  `TriggerMgr.h`: "the unit there and committed, then `BeginPickupAnimation`,
  else 0". Four sites in three units: `InGameIcon.cpp` (twice),
  `PLAYERCMD_GIVE_TOOL` in `Play.cpp`, `BRICKPICKUP` in `GruntzCommandMacros.h`.
  As a file-local inline in `InGameIcon.cpp` it made `TryGivePickupToGrunt`
  exact.
- `CPlay::Anchor` is `Coord` (`Play.h`), and the four warp stone arms of the
  `CInGameIcon` constructor assign one: `*anchor.Set(x, y)`. Retail loads both
  coordinates before it stores them. 98.95 to 99.15.
- `CBoomerang::m_orbitCenterX/Y` and `m_orbitRadiusX/Y` are two `DoubleVector2`
  (`Boomerang.h`), as in `CSpotLight`, set through `Init`. Retail computes y
  before x and keeps it in memory. `LaunchProjectile` goes from 87.28 to 90.28.
- `SetDrawFillReversed` (`ResolveNodeInline.h`) may not have existed.
  `CObjectDropper::SerializeDispatch` is exact with `SetDrawFill` once the shade
  table is passed directly. Replacing the name alone costs its three other users
  something, so each needs the direct argument too.
- `CGruntzMgr::GetViewBounds` and `CGameObject::AddFlags` cost inline budget
  that `TryGivePickupToGrunt` and `UpdateHelpBook` do not have: both are exact
  only with the member written out. They are doubtful as original accessors.

## Spellings that VC5 produces itself

- `x - (-c)` is `x + c`: VC5 adds a constant by subtracting its negative. When x
  is a product of the same expression it subtracts from the constant instead, so
  retail's `fsub` behind an `fmul` shows a named local for the product. Four
  places still have the negative constant: `BootyStateActivate.cpp`
  (`angleDegrees + 225.0f`, same score), and `GruntBehavior.cpp` three times
  (with a named product `SetWingzEnabled` goes from 94.14 to 94.64, the other two
  keep their scores). Worth a page in `docs/vc5/patterns/`.
- `CExplosion::Update` (`EffectLogic.cpp`) is exact, from 98.48, with
  `i32 event = ...Advance(g_engineFrameDelta); if (event == ...)`. So is
  `CDroppedObjectShadow::Advance` in this lane. The frame-event number there is
  `ANIM_EVENT_COMPLETE`.

## Names and types elsewhere

- `LightFxColor.h` (new) has the names of `CLightFxMgr`'s first seven tables,
  `LMCT_LIGHT` to `LMCT_LTBLUE`. Use them for the bare indices in
  `LightFxMgr.cpp`, `HazardLogic.cpp` (5 three times), `FortressLogic.cpp` and
  `BootyStateActivate.cpp` (attribute defaults 1 and 3). Tables 7 to 9 are
  purple, orange and grey and have no known name.
- `CObjectDropper::m_scrollMode` to `m_dropScope` (`ObjectDropper.h`).
- `InGameTextVisibility` moves from `InGameIcon.h` to `InGameText.h`.
- `b32` with named parameters for `SerializeDispatch` in `UserLogic.h`,
  `Boomerang.h`, `TimeBomb.h`, `ObjectDropper.h`, `InGameText.h` and `ToyPeek.h`,
  and for `LaunchProjectile` in `Boomerang.h`; the definitions already say so.
  The `SERIALIZE_*` macros of `UserLogic.h` return `false` with it.
- `b32` for the last parameter of `CWapX::SwitchAnimationByName` (`UserLogic.h`)
  and of `CGruntPaletteTable::GetShadeTable` (`SpriteRefTable.h`); this lane
  passes `false`.
- `RegisterIconActions`, `RegisterIconState`, `RegisterTextLogic`,
  `RegisterCursorSnapActions` and `CProjActObj::RegisterType`
  (`ObjTypeRegistrars.h`) are the static `BuildStateMap()` of `CInGameIcon`,
  `CToyPeek`, `CInGameText`, `CCursorSnapSprite` and `CActionArea`: the name fits
  all five slots with those classes. `CProjActObj` is not a class.
- `Boomerang.h`, `TimeBomb.h`, `ObjectDropper.h`, `InGameText.h` and `ToyPeek.h`
  are in no lane's list although only `DroppedObject.cpp`, `Projectile.cpp` and
  `InGameIcon.cpp` define their classes. This lane wrote verdicts for their rows
  and changed one line, the declaration of `CToyPeek::Update`.
- The static action table of each logic is judged out of place in `.bss` for
  four of ten classes. `CActRegPool<T>::s_table` is our name, and the functions
  that fill and use it are `BuildStateMap` and `ProcessState`.

## Ledgers

- `docs/todos/syntactic-recovery.tsv`: drop `0x0c68b0` (95.17 again),
  `0x0986b0` and `0x0984b0` (both exact) and `0x0dec60` (exact).
- `docs/todos/rule-exceptions.tsv`, `0x0986b0`: the rows still hold and the
  function is exact now. One to add: its three
  `m_flags |= IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE)` stay direct, with
  `AddFlags` or `SetObjectFlags` it falls to 91.15.
