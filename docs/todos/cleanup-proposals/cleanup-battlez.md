# Cleanup proposals: Battlez files

Changes the Battlez cleanup lane found but could not make, because they reach
files of other lanes. Remove an item when it is done.

## Enums and types

- Delete `BattlezUnitKind` (`include/Gruntz/BattlezUnitKind.h`). It is an
  alias of `EnemyAiType`: `TriggerMgrGrid.cpp` switches on `SpawnGrunt`'s
  `aiType` with `BZUNIT_*` labels, and each arm sets that AI type's tool
  (Bomberz the bomb, Brick Layerz the brick, Diggerz the shovel). Use
  `AI_DUMBCHASER` to `AI_SCROLLGRUNT` there; the `typeKind = 1/3/5/7/13/17/19`
  in those arms are `PICKUP_*` values, and `SpawnGrunt`'s `aiType` parameter
  is `EnemyAiType`.
- `b32` results: `CGrunt::MoveToTile`, `CGrunt::IsAtSavedScreenPos`,
  `CMapMgr::FindPathWithEndpointOverrides`, `CBrickStack::IsRevealedToPlayer`,
  `CBrickStack::IsClaimCandidate`, `CLatencyList::Dispatch(NetConnectionType)`.
  `b32` parameters: the `clearEndpointFlags` chain, `BeginPickupAnimation`'s
  `forced` and `countStats`, `TryAttackRememberedTarget`'s parameter.
- `CBattlezAiController` methods defined outside the Battlez files still say
  `i32` and `return 1`: `StepDefenderUnit` (`GruntStateStep.cpp`),
  `ScanRegion` (`GruntTileScan.cpp`), `RerouteSwitchSeeker` (`TileScan.cpp`).
  Tests of their results written `!= 0`: `Grunt.cpp`, `GruntStateStep.cpp`,
  `GruntTileScan.cpp`, `GruntzPlayer.cpp`, `Multi.cpp`, `TriggerMgr.cpp`.
- `enum { IDD = 194 }` and `195` for `CBattlezDlgColors` and
  `CBattlezDlgCustom` in `Dialogs.h`, as `Gruntz.rc` numbers them.

## Bare numbers

- `BATTLEZ_BLOCKED_TERRAIN` for the bare `0x983` and `0xd87` in
  `GruntStateStep.cpp`, `GruntTileScan.cpp` and `TileScan.cpp`.
- Still unnamed and shared: the -1 "no target player" sentinel, the extent of
  `CTileTriggerLogic::m_linkKeys[24]`, voice id `0x366`.

## Names

- `BZTASK_UNASSIGNED` is `BZTASK_DEFEND` (`Grunt.cpp`): `TrySpawnGrunt` gives
  task 0 on the `DefenderChance` roll and its handler is `StepDefenderUnit`.
- `ClaimCellFromRow` is `AlertToIntruder` (called from `GruntBehavior.cpp`):
  it receives a grunt that stepped on this player's territory and assigns
  units to it.
- Inferred, weaker: `EnterDefenderMode` is `QueueForTool`, with `CGrunt`'s
  `m_defenderPickupType` and `m_defenderQueuePosition` holding the tool a
  blocked unit waits for and its place in the queue.
- `g_battlezWandUseChanceDenominator` does not fit retail's `.bss` order; no
  fitting name that describes it was found.

## Files and ownership

- `BattlezMapConfig.{h,cpp}` holds `CBattlezAiController` and should be named
  for it (123 includers). `BattlezRepath.cpp` holds the goo-puddle route,
  `BattlezRetarget.cpp` the spy carrier, `BzKindDispatch.cpp` is
  `CLatencyList::Dispatch`. `BzState.h` declares nothing and only gathers six
  includes for `BootyStateActivate.cpp`.
- Out-of-line copies of inline functions sit in Battlez files and belong in
  their owners' headers: `CUserLogic::GetScreenPos`,
  `CGrunt::IsAtSavedScreenPos` and `CLevelPlane::SnapToTileCenter`
  (`BattlezMapConfig.cpp`), `CGrunt::GetTilePos` (`BattlezUnitStep.cpp`), the
  two `CGrunt` setters in `BattlezGruntInline.h`.
- Check the object boundary between `battlezdlgcolors` and `customleveldlg`:
  the `CBattlezDlgCustom` constructor is in the first, the rest of the class
  in the second.

## One operation written several ways

- The "can this unit take orders" test is written four ways across seven
  functions; the saved-screen-position test three ways; the unset coordinate
  three ways. Each is probably one inline helper.
