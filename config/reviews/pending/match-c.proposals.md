# Proposals: match-c

## The position of a grunt

- `CUserLogic::GetScreenPos` (0x29a50) and `GetScreenTile` (0x31c70) are inline
  and return the point by value. The cost of `GetScreenPos` lies between 75 and
  85: `RouteUnitToGoal` and `ScanRegion` call it with 74 left,
  `RerouteSwitchSeeker` expands all five with 85 left. The body that stands (a
  `POINT` filled and returned) costs 80. The plain `return Coord(x, y)` of the
  point branch costs 58 and is refuted by the same three functions.
- Retail keeps the stores of a shifted tile only where the local stands inside an
  inlined helper, and reads the other operands behind the call there. That gave
  `MoveToGrunt`, `GetTileDistance`, `FindDefenderTarget` and `WanderIdleUnit`; look
  for the same pair of stores in other functions.
- `CMapMgr::IsValidTile` has one user. Fourteen more sites in the grunt steps, in
  `MiniMap.cpp`, `Projectile.cpp` and `Play.cpp` write the two tests out.
- `IsGruntAtSavedScreenPos` (free, in `GruntMovementInline.h`) has the body of
  `CGrunt::IsAtSavedScreenPos` (0x29a80), which retail keeps behind
  `UpdateAllGruntz`: one inline member, with about fifty users in other lanes.

## `CPlay::DrawDebugStats` with `RECT GetViewRect()`

- 99.54, one stack slot: retail puts the returned `RECT` where `text` stands, and
  its frame is 16 bytes smaller. Every instruction is the same otherwise.
  Nineteen forms compiled: direct and copy initialisation, assignment, a `CRect`
  for the line, the locals in every order and at the top, `text` in each block,
  the result held by name or by reference (97.58), and three inline helpers. VC5
  lets an object share the slot of a character array only if it holds one
  itself, which the old `RecordBytes<RECT>` did.
