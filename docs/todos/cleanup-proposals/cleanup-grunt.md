# Proposals: the grunt

Changes that reach files of other lanes. Scores were measured in this worktree
with the change applied and taken out again.

## With a measured effect

- **`CAni::RecordAt` holds the bounds test itself** (`AniElementInline.h`),
  instead of calling `GetAt`; `GetAt` goes. `CTeleporter::Idle` 98.91 to 100,
  `CGrunt::SetEnter` 99.15 to 100, and `CGrunt::SetFacing` is exact through
  `DECLARE_FIRST_ANIMATION_FRAME` again (it writes `GetAt(0)` out until then).
  `CAni::AtChecked` (0x06b270) is then the out-of-line copy of this same
  function: give `RecordAt` its `RVA`, delete `AtChecked` from
  `GruntBehavior.cpp` and call `RecordAt` in `WwdFactoryObject.cpp`.
- **`CTimer::Stop()`**, an inline member that sets `m_interval = 0`
  (`ClockInterval.h`), and **an inline
  `HideSprite(CSprite*& sprite)`** in place of the macro
  `HIDE_AND_CLEAR_GRUNT_SPRITE` (`GruntSpriteMacros.h`). With both in
  `CGrunt::ClearWingz` (`GruntActionInline.h`), `GiveItem` goes from 99.63 to
  99.86 (the register rotation of its last block is left) and `SetWingz` from 94.14 to 94.70. Retail keeps
  the three stores and the load of the sprite in source order, which only the
  two calls give. Then use `Stop` wherever an interval alone is cleared.
- **`CGrunt::SettleTubeMove`** (`GruntActionInline.h`) snaps a copy of the
  screen position, as `ConsiderArrival` does now (98.87 to 100):

  ```cpp
  Coord center = ScreenPos(m_object);
  Coord saved = LastTilePx();
  center.m_x = (center.m_x & ~TILE_MASK_PX) + TILE_HALF_PX;
  center.m_y = (center.m_y & ~TILE_MASK_PX) + TILE_HALF_PX;
  ```

  `StepBehavior` 94.54 to 95.52, `FinishActiveAction`, `SetFreeze`,
  `SetStruck` and `AttackGrunt` up by 0.05 to 0.11; `Teleport` 95.38 to 93.47,
  one inline site short. The other users of
  `DECLARE_SNAPPED_SCREEN_PIXEL_PAIR` (`HazardLogic.cpp`, `GruntMgr.cpp`,
  `Play.cpp`) were not tried.
- **One inline `CUserLogic(CDynamic*)` in `UserLogic.h`.** Its body stands at
  0x58cd0, behind the last function of `Grunt.cpp`, where the compiler leaves
  copies of inline functions. Moved to the header as `inline`, and with the 56
  calls of `CUserLogic(obj, INLINE_BASE)` in 17 files turned into
  `CUserLogic(obj)`, every logic constructor keeps its score; 17 functions go
  up and 18 down through compiler state. The overload with `EInlineBase` is not
  needed.
- The same holds for what else stands there: `CSprite::SetAni` (0x58b60,
  already proposed), `CMotionMgr::Init` (0x58bc0) and `CMotionMgr::SetMaxStep`
  (0x58ca0) belong in their class headers. With the last two `inline`,
  `CGrunt::CGrunt` expands `SetMaxStep` and falls from 100 to 94.37, so the two
  `CMovingLogic(CDynamic*)` constructors have to become one first:
  they differ only in writing that setter out.
- **Act tests compare the act name.** `GetAnimationActName() == "D"` in place
  of `IsAnimationAct("D")` gives retail's calls in `GiveItem` for every natural
  spelling of the rest, where the helper needs hand-expanded accessors. The two
  helpers of `CUserLogic` and the macros over them (`GRUNT_IS_USING_TOY`,
  `COMPLETE_ACTIVE_PICKUP`, `SETTLE_ACTIVE_TUBE_MOVE`,
  `TERMINATE_ACTIVE_BOMB_RUN`) probably do not exist in the original;
  `FinishActiveAction` has the chain that `Teleport` has now.

## Names from the jump table

One pass over the grunt's movement functions found three that belong together,
and a pair. The rows are in the verdict list.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `IsDropReady(int)` | `int SnapBack(int)` | 0.35% | 17 | the three together |
| `SnapToLastTile(int)` | `void SnapForward(int)` | 1.07% | 15 | the three together |
| `ConsiderArrival(int)` | `void SnapGrunt(int)` | 0.47% | 14 | calls `SnapBack`, else `SnapForward` |
| `IsWithinReach(int, int)` | `int IsPtInToolAA(int, int)` | 0.52% | 440 | the pair; `ToolAA` is the attributes key of its rectangle |
| `IsInToyUseRange(int, int)` | `int IsPtInToyAA(int, int)` | 1.34% | 55 | the pair |
| `SetEntrancePos(int, int)` | `void StopGrunt(int, int)` | 0.50% | 20 | likely |
| `CanShowStamina()` | `int CanUseItem()` | 0.10% | 105 | its meaning, likely |
| `ReadConfigFromButeMgr()` | `void SetAttributes()` | 0.67% | 61 | lead |
| `FaceTowardPixel(int, int)` | `void TurnToFace(int, int)` | 0.15% | 21 | lead |

Applied here, because only the grunt's own files use them: `CalcSpeed(double)`
(0.5%, 17 tries) for `ComputeFacing`, and `RestartLoopingSounds()` for
`ReapplyLoopSoundParams`.

Looked for and not found: the next-tile functions (`StepGruntMovement`,
`StepCompassMove`, `ClaimSwitchTile`) with 34 verbs and 28 nouns in one pattern;
the four loop sound functions with 14 and 15 verbs, 37 and 16 objects and 37
nouns; `GetDirectionTo` with 15 names, three classes and `CDirection` results.

## Names of the three positions

- `m_lastTilePx` is the tile the grunt occupies (`m_tilePx`), `m_commitPx` the
  tile it left (`m_previousTilePx`), `m_entrancePx` the destination of the walk
  (`m_destinationPx`): `MoveTo` stores its goal in the last, each step moves the
  first into the second, `StopGrunt` copies the first into the third. Their
  accessors with them.
- `m_arrivalPending` is set by a step and cleared when the grunt is put on a
  tile: `m_betweenTiles`.

## Types

- `Coord CGrunt::GetTileAhead()` for `Coord* EntranceTileOffset(Coord* out)`:
  the function fills the hidden result of a by-value return. One caller, the
  time bomb in `GruntBehavior.cpp`.
- `CGruntDirectionData m_directionData[3][3]`: every index is
  `3 * row + column` and both loops walk rows and columns. Users:
  `GruntBehavior.cpp`.
- `SpellId` for `m_scrollSpell`, `m_activeSpell` and `m_wandSpellOverride`, and
  `ColorTint` for `m_colorIndex`, as proposed before. `CGrunt::SetColor` and
  `Init` bound the tint with `PICKUP_TIMEBOMB` and `PICKUP_MOVEICON_END`.
- `Archive` returns `i32` in every logic class; `b32` only for all of them
  together.

## Other files

- `g_traitorMode` (0x2455b0) is defined in `Grunt.cpp` and belongs to
  `GruntzMgr.cpp`, `= 0`, between `g_gooPuddlez` and `g_disableAudio`.
- `GruntEntranceMove.h` and `GruntEntranceArrival.h` have no user left: delete.
- `MakeRect` (`include/MakeRect.h`) has no caller left: `GiveItem` is the same
  with `CRect` since its act tests compare the name. Delete the header and its
  ten includes.
- `docs/todos/rule-exceptions.tsv`: drop the `0x052fb0` `Teleport` row; the
  function calls `SetSmarts` and is 95.38 (93.89 before).
- `config/exact/link-marks.tsv` names `GetDirectionTo@MotionEntity`,
  `ComputeFacing` and `ReapplyLoopSoundParams`.

## Open in this lane's files

- `MoveTo`: retail places the step that starts the walk in front of the retries
  that jump back to it; no form tried does (`if` with either arm first, two
  gotos into the arm). The two gotos that are left are those two jumps.
- `SetCarriedToy` and the same last block of `GiveItem`: retail leaves `eax` out
  behind the test of the screen position; six spellings of the test are worse.
- `ClaimSwitchTile`: `tile.m_y -= TILE_SIZE_PX; next = tile;` in each arm scores
  87.10 but subtracts where retail adds -32, so the `Set` form stays at 79.24.
