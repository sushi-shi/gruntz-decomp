# Proposals: the grunt's matching lane, second round

## Ledgers

- `docs/todos/state-drops.tsv`: drop the `0x059230` `HandleCombatContact` row; the
  function is exact. The point copied in front of its lookup was ours, and what
  the first round said about the register of the unit index is wrong.

## The count

Exact with their source unchanged when the unit is told more names in front; left
alone.

- `UpdateBrickz` (`gruntbrickzstep`), 99.98 now: 12 to 18, 20 to 30, 44 to 46, 60 to 62, 76 to 82, 84 to 94, 108 to 126,
  140 to 143, 148 to 152, 156 to 158, 172 to 174, 188 to 190, 204 to 207, 212 to
  216, 220 to 222, 236 to 238, 244 to 248, 252 to 254, 268 to 271, 276 to 277.
  Counts 0 to 277 and 384 were tried.
- `UpdateShovelz` (`gruntshovelzstep`), 99.98 now: 3 to 11 and 256, of 0 to 15, 32,
  64, 96, 128, 192, 256, 384.

Changed by the count and exact at none of the 78 counts tried (0 to 15 and every
eighth up to 504), with the worst and best score:

- `RectSegProbe` 92.17 to 97.34; `GruntInRadius` 99.55 to 99.59; `StepBehavior` 93.78
  to 94.76; `Move` 97.60 to 98.00; `Init` 97.12 to 97.23; `StepCompassMove` 73.60 to
  86.02; `MoveTo` up to 31.80.
- `UpdateGooberz`: 98.60 to 98.62; `UpdateSmartChaser`: 99.18 to 99.57;
  `CMotionMgr::Step`: 89.06 to 89.93 (the 23 counts above only).

Not changed by any count tried, so the count is not their problem: `AttackGrunt`,
`BeginAttack`, `ApplyCombatHitEffects` (215 counts); `SetFreeze`, `SetIdle`, `Exit`,
`SetWingz`, `SetAttack`, `SetMoving`, `Freeze`, `Enter`, `FinishActiveAction`,
`FinalizeStep`, `SetUsingItem`, `GiveItem`, `SetCarriedToy`, `ClaimSwitchTile`,
`StepGruntMovement`, `PathScan` (those 78 counts); `UpdateToolThief`, `UpdateTimeBombz`,
`UpdateObjectGuard` (23 counts).

## What was tried in this round

- `Exit`: the world number stands in front of `this` in the allocation queue of
  retail. Six forms of the number, the state and the guard are the same or worse.
- `SetIdle`: the same between the pose number and the constant 0. Six forms worse.
- `SetWingz`: the output argument of the first `FindAnimation` is cleared in front of
  one push in retail and behind it here. Read only.
- `SetFreeze`, `AttackGrunt`, `BeginAttack`: one more setter around the value, as the
  library lane found elsewhere, gives the same code or worse in fifteen forms.
- `UpdateSmartChaser`: the player index is taken out of the loop in front of the
  tile in retail. Twelve forms of the tile worse or the same.
- `UpdateToolThief` (98.27): retail loads both coordinates of the candidate first.
- `PathScan`: 88.20 and 92.68 come from the same text, and a trial file with another
  name gives a third value, so a trial's score says nothing here.
- `CMotionMgr::Step` (89.93): as long as retail; the loads of `0.0` and the square
  of the speed stand otherwise on the floating-point stack.
- `MoveTo`: retail has one walk step, entered from the first path, from the reroute
  and twice from the last retry, and the shared ending right behind it, all in front
  of the retries. cl moves ours behind the last `goto`. A loop with the walk on top
  (`for (;;)`) aligns 335 instructions against 321 but makes a value of the first
  result, which retail tests directly, and the walk still moves. Not applied.

## The change for `GameSerializationCallback`

Ready, not applied: it waits for lane E. Tried as one trial over `serialobjectfactory`,
`hazardlogic`, `gruntmgr`, `gruntbehavior`, `grunt` and `gruntcombat`: the callback is
100.00, `CVoiceTrigger()` stays 100 and no function of the six units is worse.
Two details the first round had wrong or open: `ToolTargetTile()` returns the `POINT`
itself (a `Coord` built from it costs `MoveUnitTo` and `UseToy` their copies), and the
hazard keeps its code in all 29 lines that use the three vectors.
