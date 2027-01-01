# cpoint: what the conversion of `Coord` to `CPoint` leaves open

`Coord` is gone. 12 functions of the game with a point in their signature have a name that
fits retail's jump table, among them the `Init` of four grunt sprites, whose
names nobody had looked at for this.

## What retail's calls say about the points

- `GetPos` costs 77 to 89 to expand and `GetCurLocation` 41 to 46: in that range
  14 of the 18 functions of the computer player that use them kept retail's calls
  before any of them was touched. `GetPos` with two named ints and
  `return CPoint(x, y)` costs 78. Of nine other bodies none is in the range and
  leaves `GetCurLocation` (0x31c70) exact.
- **Two ways of taking a grunt's tile.** `CPoint tile = grunt->GetCurLocation()`
  leaves no store; where retail writes the shifted tile back to its slot, the
  point came straight from `GetPos` through another inline and was shifted in
  place: `CPoint tile = grunt->GetLocation(); ScreenTile(&tile);`.
- **A point is assigned by component** where `Coord::Set` stood, in most places:
  `= CPoint(x, y)` is right in `AdvanceToEnemyBase` only.
- Reading `.x` of a `CPoint` costs the inline budget 1 more than a member of a
  plain struct, and MFC's operators take their point by value.
- The braces of a macro count: `FindDetourStep` has retail's calls with `{ }`
  around its steps and not with `do { } while (0)`.

## Open

- **`CMapMgr::SetClipRect(CRect*)`** fits its slot, and with `if (src)` for
  `if (src != NULL)` every function keeps its calls but one:
  `RepathAroundBlockedTiles` (0x2a570) then calls the last `SetClipRect`, which
  retail expands. It is short of 1 unit of budget (cost 186 against 185 left).
  The parameter stays `const RECT*`.
- **Points with a name that does not fit yet**: `RouteToLinkedSwitch`,
  `RouteUnitToGoal`, `ResolveTileClaim`, `SendTeammateToSwitch`,
  `ClaimTilesAround`, `StepOnTile`, `StepOffTile`, `FindDetourStep`,
  `SegmentCrossesRect` and `CMiniMap::ScreenPointToCell`. 290 to 1,200 names for
  each of the first four, `StepOnTile` and `StepOffTile`, with `CPoint` and
  `POINT`: no hit that stands out.
- **The incremental build kept a stale data map.** While `CMovingLogic::Move`
  expanded `ArrivalVelY`, `build/gen/delink_data_manifest.tsv` was written without
  the constant of `Move`; it was not made again when the call came back, and `Move`
  read 99.97 until the file was deleted.
