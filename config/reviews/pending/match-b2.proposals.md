# Proposals: the grunt's matching lane, a fresh pass (match-b2)

This replaces `docs/todos/cleanup-proposals/match-b.md`. "Count" is the number of
names in front of a unit. Scores are those with no count unless a line says so.

## What to take from it

- **Points are passed by value.** `CGrunt::MoveTo`, `CGruntMgr::StepOffTile` and
  `StepOnTile` take one `Coord`. The signs: no local shares the stack slots of the two
  halves, because a half stored alone does not end the life of the point; and a
  caller loads both halves straight through the register rotation before it pushes.
  Other pairs of the grunt manager are candidates: `UseTool`, `UseToy`, `MoveUnitTo`,
  `PlaceItem`. `AttackGrunt` and `BeginAttack` compile the same either way.
- **The block weights of `register-trace --blocks` name the missing local.** A
  priority is the sum of block size times twice the references, less the blocks that are only
  crossed. Where two values have each other's register, work out which size or
  which reference would turn them. It gave `Exit` (34 against 26; 33 against 34 with
  one statement more in one block: a local for the level file) and `StepBombRun` (130
  against 126; 122 against 124 with one less: no local for the tile).
- **A store through `Coord::Set` is not a store through the grunt.** The address of
  the member holds the scheduler back. One setter that writes the two halves made
  `AttackGrunt` and `BeginAttack` exact together.
- **A case without `break`** shows as a boundary between two stores that would
  otherwise be interleaved (`MoveTo`), or as a missing jump (`SetAttack`).
- **An inline member that leaves no copy because nobody calls it** is evidence by
  absence: `ArrivalVelZ` beside the kept `ArrivalVelX` and `ArrivalVelY`.
- **A trial with one local more is in another phase of the count.** Compare it over a
  window of counts, not at one.

## The count

Exact with their source as it is:

| function | now | counts |
| :-- | --: | :-- |
| `StepOffTile` | 94.74 | 5, 8, 16, 32, 64, 6149, 6150, 6159; not 0 to 3, 128, 256, 384 |
| `UpdateSmartChaser` | 99.63 | all tried from 256 to 480; not 6145 to 6160 |
| `UpdateGauntletz` | 99.11 | 256, 320, 384, 448 |
| `HandleCombatContact` | 97.55 | 256, 384 (the five exact functions of the unit together) |
| `UpdateBrickz` | 99.98 | 4, 24, 48, 6159 of 20 tried |
| `UpdateShovelz` | 99.98 | 64 of 20 tried |
| `SetEnter` | 99.15 | 256 |

`gruntmgr` has 57 exact with none and 60 with 6149 and 6159. `grunt`, `gruntbehavior`,
`gruntcombat` and the step units gain no exact function near 6150.

Not moved by 0, 256 nor 6144 to 6160, so something in the source is still missing:
`SetIdle`, `SetMoving`, `SetWingz`, `SetUsingItem`, `FinalizeStep`, `FinishActiveAction`,
`Enter`, `GruntInRadius`, and by 0 and 6145 to 6160 `UpdateTimeBombz`, `UpdateObjectGuard`,
`UpdateGooberz`, `FindDetour`, `StepGruntMovement`, `ApplyCombatHitEffects`.

## What still differs

- **`MoveTo`** (99.34; 99.96 with 34 counts of 512 and with 6149). One text gives retail within
  three instructions at 6149, and the version of Europe, Poland and February 1999 within
  sixteen at 6150, so the structure is settled. In all seven builds the first look-up of
  the rock addresses `[row + column]` where ours has `[column + row]`: no count turns it.
  A pointer to the cell or the row, added in one or two steps, a copy of the cell: same or
  worse over a window of 15 counts.
- **`StepToyMovement`** (96.89, 86.02 before). In three default arms retail reloads the
  start position from its stack slot, row first. `next` started at the tile, the cases
  built from `m_tilePx`, and the tile built by halves were tried; all lose.
- **`StepGruntMovement`** (81.93, 75.62). The exit for an empty route is the last block but one in
  retail and has its own epilogue; nine nestings put it elsewhere. The three words of the
  direction and the first tile are in other registers.
- **`ApplyCombatHitEffects`** (96.89, 94.31). Retail works the blocked mask out in front of the
  first test of `CanStepBetween` and keeps it on the stack. Named, it takes the register of
  the new row; written out, it is worked out late. 137 rows are the order of the slots of
  the sound look-ups.
- **`Move`** (99.96, 98.00). `CanEnterCell`: the flags weigh 30 and their blocked part 36;
  retail has them the other way round. Ten forms of the helper and its call.
- **`UpdateObjectGuard`** (99.56, 97.01), **`GruntInRadius`** (99.59): the shifted rows of two tiles
  have each other's register, at equal weight; the one created later loses.
- **`UpdateGooberz`** (99.65, 98.60): the step of the route has ebx in retail and edi here with both
  free, and the load of the own column takes one scratch register more here.
- **`SetIdle`** (98.29): the pose number weighs 12 and needs more than the 20 of the voice
  manager's pointer.
- **`FinalizeStep`** (98.55): one scratch request more in front of the opposite direction. With
  the column turned before the row it reads 99.83, but retail turns the row first. Not taken.
- **`SetMoving`** (98.37): with a named map the width is loaded once, without one the
  registers of the first look-up are wrong (97.30). 16 forms.
- **`SetUsingItem`** (96.30): the arm of the second wand voice stands behind the function.
- **`UpdateTimeBombz`** (98.52): the cell backed off from, in both expansions. 21 forms.
- **`SetWingz`**, **`Enter`**, **`FinishActiveAction`**, **`FindDetour`**, **`Init`**, **`StepBehavior`**,
  **`SegmentCrossesRect`**: read or scanned only, nothing tried in this pass.

## Ledgers

- `docs/todos/state-drops.tsv`: the row of `0x04b370` `MoveTo` goes; `0x0692f0` `SetFreeze` too if
  it has one.
- `docs/todos/syntactic-recovery.tsv`: the row of `0x04b370` goes.
- `HazardLogic.cpp`: `CSpotLight::Idle` is exact and still carries `@early-stop`; its lane's.

## Tools

- `walls diff --try` has no way to give a count. A three line wrapper that replaces
  `names_in_front.told` did: reading a function at its best count is what separated the last
  rows of `MoveTo`. A `--count N` beside `--try` would be worth having.
- `git stash` and a scan that reads the tree do not go together: a header edit has to wait for it.
