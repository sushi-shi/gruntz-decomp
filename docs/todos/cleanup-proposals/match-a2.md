# Proposals: match-a2, second pass over `gruntmgr`, `mapmgr`, `gruntzmapmgr`, `objectdropper`

"Count" is the number of names in front of a unit. These lines replace the entries
of the same functions in `match-a.md`.

## What closed the functions

- **Values the compiler shares by itself lie in memory; a named local stays in a
  register.** Where retail keeps an address or a product on the stack, the source
  has no local for it. `FindPathWithEndpointOverrides` has no pointer to either
  cell, `CMapMgr::Init` has no `count`, `SelectGruntzInRect` asks the world for its
  level twice, `UseTool` asks for the map manager at both uses.
- **Several arms with the same store.** `ComputeCellFlags` and `UpdateDiagonals` test
  four pairs in an `else if` chain and each arm sets the flag. The compiler merges
  the stores, and what is left is the weight of the variable. One condition with `||`
  gives the same code in other registers.
- **A closing assignment is written once.** In `BeginLevelFinish` retail has it
  twice because the compiler copies it into the arm.
- **Positive nesting.** `if (x == false) return true;` keeps its own exit; retail's
  jump to a shared exit is the body inside `if (x != false)` (`StepOnTile`, `UseTool`).
- **A constant stored in front of a call and another behind a test** tell the order
  of `found = false` and `stop = false` (`StepOnTile`).

## The count: the source is right, leave it alone

`gruntmgr` has 61 exact functions without a count and 67 with 6556 to 6560 names
more in front; no function that is exact today is lost. Measured in steps of 2 from 6530
to 6626 and in steps of 16 over 0 to 511 and 6144 to 6700.

| function | now | exact at |
| :-- | --: | :-- |
| `GetClosestEnemyGrunt` 0x077df0 | 99.81 | 6144 to 6176, 6530 to 6560 and others; at none below 512 |
| `PickGruntAtScreenPoint` 0x06be30 | 84.61 | 6144 to 6688; at none below 512 |
| `OpenActionOptionsMenu` 0x0798d0 | 96.79 | 6530 to 6616 |
| `StepOffTile` 0x06d300 | 94.74 | 32 to 80, 6556 to 6618 and others |
| `DeselectAllGruntz` 0x078430 | 99.39 | 240 to 480, 6530 to 6624 |
| `UpdateCameraTracking` 0x0788d0 | 99.14 | 176 to 416, 6530 to 6560 |
| `CenterOnGruntz` 0x07cf40 | 92.96 | 480, 6622 to 6626; the one that does not fit the window |

In the map units: `DeleteClosed` at 11 to 16, 6159, 6540 and 6550; `LineIsClear` at 6150 to
6550 and 6570. `CObjectDropper::Idle` is exact at 0 and at 6540 to 6570, not at 6150.

## What still differs

None of these turns at any count above.

- `UseTool` 0x06dae0 (98.74, 99.53 from 17 on): the two loads of the target tile in
  front of the puddle loop stand the other way round.
- `StepOnTile` 0x06c130 (98.73): retail's arm for the right arrow jumps into the east
  arm of the current arrow; ours are not merged. In the checkpoint two scratch registers
  are swapped.
- `UseToy` 0x06e120 (99.69): one dead store and its slot, the raw x of the target. All
  forms that copy a point have it, all others lose the order of the registers (95.87).
  With the target as a point by value (99.71) the frame is 0x20 where retail has 0x18:
  retail uses the homes of `worldX` and `worldY` for two different values, so they are
  two parameters. The same holds for `UseTool`.
- `FindDetourStep` 0x06f2f0 (99.60): retail's calls now. The blocked mask read from its
  field saves the cost that was 13 too much. The goal as one point with the accessor
  kept fits as well and gives the same bytes; the function has no caller to decide it.
  Left: at ten places a load from the stack stands in front of a load through a pointer.
- `OnAction` 0x079520 (99.85): a point assigned from a constructed point gives the four
  argument registers of `OpenActionOptionsMenu` exactly, and is one scratch request
  short of retail for the rest of the function (91.73). Not applied. A request that
  leaves no instruction is missing between that call and the toy arm.
- `OnMouseMove` 0x078a50 (88.39): the two ends of the path preview are four integers.
  `this` and the tile's y have each other's register from the top; the second compiled
  version differs only in the operand order of one addition and says nothing here.
- `GruntUsingItem` 0x075e90 (86.68): 1246 of 1361 instructions align. The spy's ring as
  a radius from 1 to 2 over the coordinates reads 88.98 and aligns fewer (1238, 894 the
  same against 960), and calls one `SetValue` that retail expands. Retail counts the two
  loops down from `span + 2` and `span`. Not applied.
- `RessurectGruntzInRadius` 0x07be60 (91.97): the only place in the image with two loads
  of `g_pGruntzMgr` in a row. The slot by expression in both arms (81.43) and a constructed
  centre between the loads (77.50) do not give it.
- `AddGrunt` 0x06b6d0 (96.16): the manager is loaded in front of x, y and z at both
  `CreateSprite` calls. Wrappers on the manager and on the world, the field and a
  getter by reference are all flat.
- `UnregisterUnit` 0x079fb0 (99.80): base and index of the row look-up, twice, as in
  `SetObjectIdAt` of `CInGameIcon`. Three spellings of `ReleaseCellOccupancy` are flat.
- `ExplodeBomb` 0x07b440 (99.90): the shifted x of the look-up key is stepped in front of
  the pixel x in retail, in EDX. Where the pixel x is computed changes nothing.
- `CGruntzMapMgr::Init` 0x0810f0 (98.58): its loop is right now. The plane and the sum of
  the weights have other registers; the thresholds as a chain give 96.90.
- `ExpandNeighbor` 0x09f010 (91.95): `closed` holds EDI from the top and `gCost` lies in
  memory. Costs as `g + h`, and the new node in `closed` or `open`, change nothing.
- `FindPath` 0x09eca0 and both dropper constructors were not worked on again.

## For others

- `StepToyMovement` (`grunt`) and `SegmentCrossesRect` (`gruntbehavior`) move with the
  count when `CPlay::ShowPathPreview` takes five parameters; their best scores stand.
- `GruntNeighborhoodInline.h` is gone; `config/lithtech_lineage.tsv`,
  `config/reviews/names.tsv` and `constants.tsv` still name it.
- A local `CGruntzMapMgr* grid = g_pGruntzMgr->GetMapMgr()` that is used twice is the
  first thing to take out of a function with swapped registers.
