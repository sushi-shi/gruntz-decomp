# Proposals: match-c2, second pass over the computer player, `play`, the game and the session units

"Count" is the number of names in front of a unit. These lines replace the entries
of the same functions in `match-c.md`.

## What closed the functions

- **A tile is one point.** A parameter pair whose values do not take the
  parameters' own places on the stack though they could is one aggregate by value
  (`RouteToLinkedSwitch`, `SendTeammateToSwitch`, `ClaimTilesAround`); a member pair
  copied x first is one `Coord` (`CGruntPuddle::m_tile`,
  `CTileTriggerSwitchLogic::m_tile`). The reverse shows two scalars: values that do
  lie in the homes of used-up parameters (`HandleUnitContact`).
- **The parameters themselves.** `ProcessGruntzCommand` has no locals for the
  player, the target player and the target unit: all its cases then share one
  temporary for each conversion, which is what orders the stack.
- **A command that succeeds leaves the switch.** `return true;` in every case gives
  each case its own tail. With `break` and the one return behind the switch the
  compiler merges the success paths and leaves the failures alone, as retail does.
- **Budget.** An inline wrapper gets its own share of the budget. Two sites of the
  form `Clip(NULL); ResetDwell();` cannot have retail's calls of `CRect::CRect` from
  the function's own budget; in a helper they do (`FinishRoute`,
  `RouteToNearbyEnemy` 83.05 to 99.54). `x != false` costs 2 in the body where `x`
  costs nothing, 4 in the budget.
- **One pair of locals for two distances.** When `dx` and `dy` are written twice the
  compiler cannot move the first sum behind the second pair
  (`AdvanceToEnemyBase`).
- **Where a zero is stored decides who shares a register.** `nearby = false` as the
  first statement of the helper puts the zero of `UpdateSpyzGrunt` in a register
  from the top of the function.
- **Results nobody reads.** `UpdateAllGruntz` reads the flags of the next tile and
  the grunt's tool and uses neither; retail has the loads.

## The count: the source is right, leave it alone

| function | now | better at |
| :-- | --: | :-- |
| `StepDefenderUnit` 0x033520 | 98.79 | 99.28 at 64, 6150 to 6160; 99.99 at 256, 288 |
| `CalcSyncCRC` 0x0c0590 | 96.41 | 99.91 at 6150, 6160; 99.93 at 6560 |
| `AddTime` 0x09c0e0 | 99.82 | exact at 6150, 6160, 6556 to 6560 |
| `ScanObjectsInRect` 0x092250 | 91.95 | exact at 256, 6556 to 6560 |
| `CChatMgr::DrawCursor` 0x021f20 | 96.15 | exact at 256, 6556 to 6560 |
| `Encode` 0x0e5410, `Decode` 0x0e5460 | 83.71, 83.76 | exact at 256; at none near 6150 |
| `DrawCenteredString` | 93.64 | 97.42 at 256 |

`RepathAroundBlockedTiles` (99.98), `RerouteSwitchSeeker` (99.90), `CLevelTimer::Update`
(99.98), `LoadScrollSpeedOptions` (98.75) and `OnCommand` (99.92, 99.93 at 6556) do not
turn at 0, 256, 6145 to 6160 or 6556 to 6560.

## What still differs

None of these moves with the counts above unless it says so.

- `RouteToNearbyEnemy` 0x02e3a0 (99.54): retail writes the shifted tile of the
  chosen enemy back into the temporary in front of `RouteUnitTo`, ours drops the two
  stores. A tile filled through its address keeps them and moves the frame by 8.
- `ProcessGruntzCommand` 0x0d1b60 (96.95): in the two cases that pick a grunt at a
  point, the player index of the grunt hit is referenced before its unit index:
  it has the first free place on the stack and the first scratch register. Which
  of the two comes first follows the order in which `SetGruntActionTarget` reads
  them. A helper, locals for both, dead reads and other declarations leave it. One
  tail merge follows from the register.
- `GiveRandomResource` 0x02f620 (98.51): retail gives wings and the black brick in a
  last arm (`mov eax,22` behind the last test), and the other arms jump past the
  `PICKUP_WARPSTONE` and `PICKUP_BRICKZ_FIRST` tests while that arm falls into them.
  A plain `else` lets the compiler remove the tests altogether (53.67), a default in
  front keeps every arm in them. The value of the last arm is something the compiler
  did not know to be constant at that point.
- `ResolveArrival` 0x02c690 (92.84): at the `Clip(NULL)` of the path found the budget
  has to be 4505 to 4690 (is 4069), and in front of the spy's `RecycleCoords` at most
  2592 (is 2688) with 27 sites left.
- `ValidateUnitPath` 0x029b40 (97.67): retail reads the head of the route again, ours
  keeps the pointer; the registers of the first cell follow.
- `UpdateAllGruntz` 0x0267c0 (99.42): two y values of the first probe are stored into
  the upper halves of two points. Twelve ways to build the point do not store them.
- `ResolveTileClaim` 0x02dfa0 (99.13): all instructions are there, `this` and `bottom`
  have each other's register: their priorities are 134 and 136.
- `AdvanceToEnemyBase` 0x032060 (95.82): the opponent has to be placed before the three
  scratch values of the block that sets the two route masks (34 against 36).
- `UpdateSpyzGrunt` 0x0358a0 (99.91): one swapped pair at the end. The count moves it
  to 97.44.
- `StartLevelPlay` 0x0d60b0 (99.70): `jbe` where retail has `je`. Written with `!= 0`
  the compiler lifts the clock's start out of both branches and four instructions go.
- `OnKeyDown` 0x0cbcc0 (98.39): retail compares the five guards at the top without
  the zero register and loads the 1 in two places below.
- `ProcessMsg` 0x0c0c70 (88.08): retail takes the sizes off one read at a time
  (`sub 8`, `sub 4`, `dec`), copies `packet` and steps the original, and takes a new
  register for the cursor behind the first read. Each of the three can be had, the
  registers do not follow and the score falls (87.35 and below); not applied.
- `SlotCheatsUsed` 0x0e57d0 (88.89): retail masks the loaded flags with 0xff. Casts to
  a byte load a byte, masks are folded.
- `FindNearestEnemyInBox` 0x02ab80 (83.36): retail keeps the centre's x in a register
  and the unit index on the stack.
- `AddObjects` 0x0d2dd0 (96.19, 96.71 from 6150 on): the kind of the switch's tile lies
  in `edi`, ours in `eax`; no call lies in its range.
- `AlertToIntruder` 0x030730 (97.28), `CCompConAI::Init` 0x025020 (98.65), `Exit`
  0x08f530 (94.67), `OnUpdate` 0x0b6890 (99.26), `HandleTypeSelchange` 0x0c2ab0 (97.19)
  and `OnStatusBarMove` 0x0d5b20 (99.64): one register exchanged for another, every
  instruction there.
- `TrySpawnGrunt` 0x026470 (99.11), the constructor 0x024dc0 (96.03), `UpdateCredits`
  0x0396f0 (97.54) and `SetNetFrameReady` 0x0c0f10 (95.88): the order of one to three
  stores or loads.
- `GetLevelCRC` 0x093d40 (97.86): retail keeps the exception state 1 in `bl`.
- `CMultiBootyState::Init` 0x01d440 (99.02): retail clears the five zeros of the
  `spread` table with the register of the test in front.
- `UpdateWarp` 0x01b690 (99.42): retail keeps the zero in `ebx` in the loop over the
  letters, ours the -1.
- `UpdateDrag` 0x0d0db0 (97.41): the 1 of `Hide()` and of the return share a register
  in ours.

## For other owners

- `CFlyingWarpStone::Update` (`GruntzStatusBar.cpp`) has been exact (99.98 in this
  tree, by the count) and still has its `@early-stop` mark.
- `Coord` behaves like a class derived from `POINT` (MFC's `CPoint`) in
  `ResolveTileClaim` and `ClaimTilesAround`: a point is passed where a `Coord` is at
  hand and no constructor is charged. Not applied: the type is seen everywhere.
- `OnKeyDown` stopped at a player who never joined; retail goes on to the next. The
  change is in this lane and matters for the port.
- `CLevelTimer::m_remainingMs` is unsigned now.

## The tools

- `gruntz walls stack-trace --json` refuses `--try`; the weights of the stack values
  are only in the JSON and were what explained `ProcessGruntzCommand`.
