# Proposals: the grunt's matching lane

## Ledgers

- `docs/todos/rule-exceptions.tsv`: both rows of `0x052fb0` `Teleport` describe
  code that is gone; `SetSmarts` is called and the function is exact. One new
  row: `0x052fb0`, plain member access, `m_object->m_screenX` and `m_screenY`
  are assigned directly; `SetScreenX` and `SetScreenY` are two inline sites more
  and then one `operator[]` is called that retail expands.

## `GameSerializationCallback` is exact with two changes that go in together

Measured as headers on `serialobjectfactory` (99.99 to 100.00, every other row of
the unit held, on main at `f2708088e` plus this lane):

- **Four points of `CGrunt` have no constructor**: `m_reserved1dc`,
  `m_arrivalTargetPx`, `m_toolTargetTile` and `m_pendingTriggerPx` are `POINT`.
  They are the only four that no function copies or assigns as a whole. Each
  point member with a constructor costs 11 in `CGrunt()`; 44 less puts
  `CCoveredPowerup` (79 of 79) and `CGruntToyTimeSprite` (78 of 79) right.
  `ToolTargetTile()` then returns `Coord(m_toolTargetTile.x, m_toolTargetTile.y)`.
- **`CPathHazard` has three `DoubleVector2`**: position, unit and round bias, as
  `CBoomerang` and `CSpotLight` have. Without them the 44 reach the end of the
  function, `CVoiceTrigger()` (59 of 79) expands and its kept copy 0x13470 is lost.
  At least 25 and at most 103 are wanted behind the sprites. Two pairs of
  `CKitchenSlime` were only tried together with others.
- Not `CProjectile`: with its three pairs as vectors its kept constructor 0x126e0
  falls from 100 to 21.70.

Users to change: `GruntBehavior.cpp`, `Grunt.cpp`, `GruntMgr.cpp` (two writes of
`m_pendingTriggerPx`), and the path hazard's own functions. Not applied here,
because the last two are other lanes' bodies.

`CGrunt(CDynamic*)` and `CMovingLogic(CDynamic*)` decide nothing about such members:
`SetMaxStep` (53) stays a call while the grunt's constructor has 39 sites or more,
and it has 51.

## After the position is returned by value

Lane C has `Coord GetScreenPos()` and `GetScreenTile()` in work. Measured with that
form here: `UpdateGooberz` 95.66 to 96.81, `UpdateTimeBombz` stays at 93.17. A tile
costs 52 then and 58 now; the bomb step wants 46, so that the first `CRect` inside
the first `Clip` gets its 60.

## What a constructed point explains

`next = Coord(x, y - TILE_SIZE_PX)` adds -32, `Set` and the steps in place subtract 32.
It settled `StepBombRun`, `StepToyMovement` and the knock-back of
`ApplyCombatHitEffects`, where its 18 calls also supply the inline sites that were
missing behind `GAME_CONVERSIONHIT`: no further accessor is wanted in the 41 sound
lines. `ProcessGruntzCommand` (28 short) and `OnKeyDown` (16 short) have the same
shape and are worth the same test.

An act compared by name (`GetAnimationActName() == "O"`) leaves twice the share to
its `operator[]` that `IsAnimationAct("O")` does; both exist, and the budget tells
which stands where.

## Open, and why

- `HandleCombatContact`, `StartToyUseAnimation`: the unit index of `UnitAt(m_arrivalCell...)`
  is a variable with a register of its own in one and a scratch value in the other,
  each time the reverse of ours from the same line. Compiler state.
- `Freeze`, `Enter`, `SetMoving`, `FinishActiveAction`: the width in `CellFlagsAt` is
  compared from memory in retail and loaded first here; eleven spellings of the tile are
  the same or worse.
- `SetFreeze` (one register pair), `GruntInRadius` (four shifts), `AttackGrunt` and
  `BeginAttack` (one store, one load out of order), `SetAttack` (two equal arms merged
  in retail), `SetCarriedToy` and `GiveItem` (the switch calls behind the position
  test), `UpdateObjectGuard` (one reload): bounded.
- `Init`: retail's frame has 8 bytes more that nothing uses, one unnamed point, and
  the constant 1 in a register for the last call and the returns. Sixteen forms
  tried.
- `SetUsingItem`: 96.81 without `pose = GRUNT_ITEM1` in the second arm, but retail
  has that store, so it stays at 96.30.
- `StepGruntMovement`: not solved. Retail spills the column of the direction and keeps
  the row in a register, ours the other way round.
- `Move`, `SegmentCrossesRect`: the differences were read and the forms tried are worse.
- `UpdateSmartChaser`, `UpdateToolThief`, `StepHitAndRunnerBehavior`, `UpdateBrickz`:
  only the list of differences was read (registers, stack slots, load order; one
  extra block in the first). Nothing was tried.
- `MoveTo`: only the constructed point was tried. `FindDetour` and `CMotionMgr::Step`
  were not worked on.

## Tool

`fp_pool_rows` (`scripts/gruntz/delink/data_manifest.py`) names pooled floats by
pairing a function's absolute relocations with retail's, and clips ours at retail's
length. A candidate that is longer loses the end of its switch tables and the build
stops with UNPROVISIONED. `ApplyCombatHitEffects` carries five `DATA_COMPGEN` pins for
that reason; they can go when it is no longer than retail or the clip is the
candidate's own end.

## Rule exceptions to add

- `0x0597a0`: the five pins above.
