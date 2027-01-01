# Cleanup proposals: switches, triggers and bricks

Changes this lane found but could not make, because they reach files of other
lanes, rename files or join units. Remove an item when it is done.

Slots below are those of retail's jump table ([the table](../../vc5/thunk-order.md));
the percentage is the share of all names that would fit the slot by chance.

## Class names the jump table gives back

- `CTileTriggerContainer` is `CTriggerMgr`. Seven slots fit it and none fits
  ours: the destructor (0.12%, no choice of signature), `int Init()` for
  `Initialize` (0.37%), `void Term()` for `Shutdown` (0.40%),
  `int Update(unsigned long)` for `UpdateTimedLogics` (0.47%),
  `void RemoveAll()` (1.14%), `int RemoveTrigger(CTileTriggerLogic*)` for
  `RemoveIdleLogic` (0.35%), `int RemoveBrickz(CBrickzLogic*)` for
  `RemoveBrickStack` (0.62%). Found by trying `Init`, `Term` and `Update` with
  4.7 million class names; it is the only short one.
- Our `CTriggerMgr` is `CGruntMgr`: the destructor (0.27%), `void Term()` for
  `Cleanup` and `int Update(unsigned long)` for `UpdateFrame` all fit, and
  `ConvertGrunt(int, int, int, int)` (0.30%) fits with the class renamed and
  nothing else. `IsGruntSelected(int, int)` for `IsUnitSelected` (0.69%) and
  `AddInGameIcon(int, int, int, int, int, int)` for `SpawnPickup` (0.87%) are
  leads with one slot each.
- `CBrickStack` is `CBrickzLogic`: the constructor (0.20%), `int SetTile(int)`
  for `SetBrickTile` (0.30%), `int Destroy(CGrunt*)` for `BreakTopBrick`
  (0.45%), `int AddBrick(int, int)` for `AddTopBrick` (0.50%), and as a type
  the manager's `RemoveBrickz` and both of its `AddBrickz(int, int, int, int,
  RECT)` (1.02%) and `AddBrickz(int, int, int, int, int)` (0.52%) for
  `AddBrickStack` and `AddPlayerBrickStack`. It is the editor's logic name
  with the ending of `CGiantRockLogic` and `CCoveredPowerupLogic`.
  The header `TileActionEvent.h` holds only this class: `BrickzLogic.h`.
- The two renames of the managers swap the meaning of `CTriggerMgr`, so they
  are one commit: first ours to `CGruntMgr`, then the container.

## Method names the jump table gives back

- `int Idle()` is the handler of state "A": it fits 40 classes, each at 0.05%
  to 1.3%. In this lane `AdvanceAnim` of `CWarpStonePad`, `CTileTriggerSwitch`
  and `CTileTrigger`, `CBrickz::Trigger` and
  `CTileTriggerTransition::UpdateTransitionAnimation`; elsewhere `AdvanceAnim`
  of `CToobSpikez`, `CExitTrigger`, `CFortressFlag`, `CGruntCreationPoint`,
  `CCursorSnapSprite`, `CStatusBarSprite`, `CLightFx`, `CSingleAnimation`,
  `Update` of `CRollingBall`, `CParticlez`, `CExplosion`, `CTeleporter`,
  `CObjectDropper`, `CGruntSelectedSprite`, `CGruntPowerupSprite`,
  `CGruntToySprite`, `Tick` of `CKitchenSlime`, `CSpotLight`, `CVoiceTrigger`,
  `CSecretLevelTrigger`, `UpdateIdleAnimation` of `CGrunt`, `UpdateIdleState`
  of `CStaticHazard`, and one act each of 14 more. (`Give` has the same hash.)
- `int Toggle()`, public, is `Tick` of `CTileTriggerLogic` (0.20%) and
  `CTileSecretTriggerLogic` (0.99%, private in ours). Of four million words
  the only sensible one that fits both.
- `int Update(unsigned long)` is `CTileTriggerLogic::UpdateTimedSequence`
  (0.45%), `int Start()` is `StartTimedSequence` (0.22%; it does not fit with a
  void result, and the source returns the manager's result now).
- `int Destroy()` is `CGiantRockLogic::BreakRock` (0.45%) and
  `int Destroy(int)` is `CCoveredPowerupLogic::UncoverPickup` (0.37%).
- `void ChangeTile(int, int, int)` is `CGruntzMgr::SetTileHandle` (0.20%).
- `int Init(CTriggerMgr*, int, int, int, int, int, unsigned long, int)` fits
  `CTileTriggerSwitchLogic::Setup` (1.0%): inferred. The seventh parameter, the
  editor's Damage field, is a time then. `BuildSmall` is ours; no name tried
  with 42 pointer types fits both its slots. Until it is found it is `Build`,
  as the same operation of `CTileTriggerLogic`.
- Every fit spells `int` where we have an enum (`BrickTileId`, `TrigLogicId`,
  `TileCollisionKind`, `PickupType`, `PlayerSlot`). So
  `m_requiredPickupType` becomes a `PickupType` as a field only, with the cast
  in `Setup`; its two comparisons are in `TriggerMgrGrid.cpp`.

## One set of inlines for the tile of a cell

`CTileTriggerLogic::Tick` is byte-exact when every arm is written the same way:

```cpp
if (world->GetLevel()->LookupTile(m_tileX, m_tileY) == TILEKIND_GREENPYRAMID_UP) {
    g_gameReg->SetTileHandle(m_tileX, m_tileY, IDX(PYRAMIDTILE_GREEN_UP));
} else {
    g_gameReg->SetTileHandle(m_tileX, m_tileY, IDX(PYRAMIDTILE_GREEN_DOWN));
}
```

with these inlines visible:

```cpp
inline void CLevelPlane::SetCell(i32 tileX, i32 tileY, i32 tileHandle) {
    i32 index = m_tileRowOffsets[tileY] + tileX;
    m_tileHandles[index] = tileHandle;
}
inline i32 CLevelPlane::GetTileHandle(i32 tileX, i32 tileY) {
    i32 index = m_tileRowOffsets[tileY] + tileX;
    return m_tileHandles[index];
}
CLevelPlane* const& CGameLevel::GetMainPlane() const { return m_mainPlane; }
inline TileCollisionKind CGameLevel::LookupTile(i32 x, i32 y) {
    CLAMP_TILE_TO_PLANE(x, y, GetMainPlane());
    i32 tile = GetMainPlane()->GetTileHandle(x, y);
    if (tile == WWD_TILE_FILLED || tile == s_tileInvisible) {
        return TILEKIND_CLEAR;
    }
    CTileImageSet* image =
        static_cast<CTileImageSet*>(m_imageSets[tile & WWD_TILE_IMAGE_SET_INDEX_MASK]);
    return image->GetCollisionAt(0, 0);
}
inline void CGruntzMgr::SetTileHandle(i32 x, i32 y, i32 tileHandle) {
    CLevelPlane* plane = World()->GetLevel()->GetMainPlane();
    plane->SetCell(x, y, tileHandle);
    GetTileGrid()->ComputeCellFlags(x, y, tileHandle);
}
```

The compiler's inline budget then gives retail's split by itself: everything
expanded as far as the orange pyramid, `SetCell` called from the black one on,
`GetTileHandle` from the white one on, `LookupTile` and `SetTileHandle` from
the toggle bridges on (`gruntz walls inline-trace`). The costs
decide it, which is why the accessor and the locals are as above; the crumble
arms read the tile through `GetTileToken()`. Retail keeps one copy of each
outside (0x77dc0, 0xd53a0, 0x82600, 0x111ec0), behind a function that uses it.

They replace `SetMainPlaneTile` (`MapCellInline.h`),
`LookupTileOriginCollision` and `LookupTileOriginCollisionDirect`
(`LevelCollisionInline.h`) and the definitions in `BrickzCellFlags.cpp`,
`Play.cpp`, `GruntzMapMgr.cpp` and `TileTriggerSwitchLogic.cpp`.

- With them in the headers and this lane's source, all 50 functions of
  `tileswitchlogic` are exact, `Tick` among them (99.63 without them, a state
  drop).
- The whole tree was compiled with them on the source before this lane. These
  fell and want the same pass, because they mix a macro with a call:
  `CGameLevel::CanLandOnPlatform` 89.5 to 77.4, `FreeMove` 96.7 to 93.6
  (`PROBE_TILE` beside `PROBE_TILE_VIA_HANDLE`, which are one lookup by pixel),
  `CGruntzMapMgr::BuildCellAttributes` 97.6 to 85.0 (retail calls `LookupTile`
  there), `HandleToolAnimationCue` 87.8 to 84.3, `HandleTargetSelection` 99.9
  to 90.8 and `HandleActionOptionsPointer` 100 to 95.8.

## The random number of `CGruntzMgr`

- `CGruntzMgr::Rand()` and `RandRange(i32, i32)` are
  `int GetRandomNumber()` (1.26%) and `int GetRandomNumber(int, int)` (0.25%),
  both inline in the class, the first with the generator and its static in its
  own body. `CCheckpointTrigger::Unset` shows it: with that the line
  `m_switchKeys[g_gameReg->RandRange(0, m_switchCount - 1)]` compiles to
  retail's code, the first use expanded and the second called: measured
  98.25 and 99.89 in two forms of the rest of the function, 98.36 as it is.
  With a wrapper around the free `GetRandomNumber()` the first is called and
  the second expanded (78.1). Now the function has the
  expansion written out.
- All 54 references to the static are expansions of this one function, so the
  free `GetRandomNumber()` of `GameRand.h`, the two `RandRange` there and in
  `RandomRange.h` and `WapRand` are copies of it. `CGruntzMgr::Rand` in
  `WorldSoundSet.cpp` has an unused local `seed`.

## Sound cues

- `SoundCueRegistry::PlayCueIfElapsed` (0x114120), `PlayCue` in the class and
  `PlayRegistryCueIfElapsed` (`SoundCueInline.h`) are the same function, and
  `SoundCueRegistry::Lookup` (0x5b7e0) is `FindCue`, `SoundCue::PlayIfElapsed`
  (0x1f940) is `PlaySoundCueIfElapsed`: three inline members that retail keeps
  a copy of. `PlayMovementSound` is not explained by them yet: its first two
  sounds are expanded with `Lookup` called, the other four call
  `PlayCueIfElapsed` although the budget is not spent.

## Names and numbers in other files

- `TrigLogicId`: retail's messages name the switches. `TRIGID_SWITCH_1`,
  `_2`, `_5` are `TRIGID_TOGGLE_SWITCH`, `TRIGID_HOLD_SWITCH` and
  `TRIGID_ONCE_ONLY_SWITCH`, `TRIGID_TILE_TRIGGER_24` is
  `TRIGID_CRUMBLE_TRIGGER`; the others lose the number. In the same way
  `TILEKIND_SWITCH_A`, `_B`, `_C` are `TILEKIND_TOGGLE_SWITCH`,
  `TILEKIND_HOLD_SWITCH`, `TILEKIND_ONCE_ONLY_SWITCH`.
- `TileCollisionKind`: `_UP` and `_DOWN` of pyramids, bridges and switches name
  where the tile goes next, not where it is: `TILEKIND_WATERBRIDGE_UP` is a
  sunken bridge (`CELL_FLAG_WATER`), `TILEKIND_SWITCH_A_UP` a pressed switch.
  `BridgeTileId` and `PyramidTileId` name the state. A `_RAISED` and
  `_LOWERED`, `_PRESSED` and `_RELEASED` say it.
- `TRIGSITE_APPLY_SWITCH_40`, `_34`, `_36`, `_38`, `_42`, `TRIGGER_36` and
  `_38` are numbered by the tile kind: `APPLY_TIME_SWITCH`, `TOGGLE_SWITCH`,
  `HOLD_SWITCH`, `MULTI_SWITCH`, `CHECKPOINT`, `HOLD_TRIGGER`,
  `MULTI_TRIGGER`.
- `CTileTriggerLogic::m_tileToken` and `GetTileToken` (`Play.cpp`) are
  `m_replacementTile` and `GetReplacementTile`, `m_typeTag`
  (`TileTriggerContainer.cpp`) is `m_typeId`, as in the switch logic.
- `SORTKEY_ROLLING_BALL_BASE` (100000) is the base of everything sorted by its
  screen row: `SORTKEY_SCREEN_ROW_BASE`. `HazardLogic.cpp` and
  `VisualAndMarkerLogic.cpp` have it as `0x186a0`.
- `BRICKTILE_NONE = 0` in `BrickTileId.h`, for the brick that has no color in
  `BreakTopBrick`.
- `TileTriggerContainer.cpp`: the results of `UpdateTimedSequence` are
  `TIMED_SEQUENCE_DONE` and `TIMED_SEQUENCE_IDLE`; `BuildSmall` and `Build`
  return b32, so their results are compared with `false`, not `TRIGID_ANY`.
- `BattlezMapConfig.cpp`: the two loops to 24 over `GetLinkKeys()` go to
  `TILE_TRIGGER_SWITCH_MAX`.
- `TerrainTileLoader.cpp` and `TriggerMgr.cpp`: `0x5a` and `0x5b` are
  `ROCKTILE_A_BROKEN` and `ROCKTILE_B_BROKEN` (`ToggleTileId.h`).
  `TriggerMgrGrid.cpp`: `0x9d`, `0x75` and `0x72` are the tiles left by a
  crumbled water and death bridge; `0x335` is `VOICE_CHECKPOINT_BAD`, `0x3f2`
  `VOICE_SECRETSWITCH`. `Play.cpp`: `0x12f` to `0x149` are
  `BRICKTILE_BROWN_1` to `BRICKTILE_BLACK_3_TOP`.

## Files

- `TileLogicPump.cpp` pumps nothing. It holds `CWarpStonePad`,
  `CTileTriggerSwitch`, `CTileTrigger`, `CBrickz`, `CCheckpointTrigger`, the
  three logics derived from `CTileTrigger` and `CTileTriggerTransition`:
  `TileTrigger.cpp`.
