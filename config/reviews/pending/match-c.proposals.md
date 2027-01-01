# Proposals: match-c

## The position of a grunt

- `CUserLogic::GetScreenPos(Coord* out)` (0x29a50) is inline and writes through
  the pointer; it is not returned by value, as `inline-recovery.md` and the
  branch `lane/inline-recovery-cpoint` have it. By value, a named tile loses the
  stores that retail keeps in eight functions. `GetScreenTile(out)` calls it and
  `ScreenTile(out)`, and the by-value `GetScreenTile()` (0x31c70) calls
  `GetScreenTile(out)`.
- The cost of `GetScreenPos` lies between 74 and 78, its body (a `POINT` filled
  and copied) costs 76. `RouteUnitToGoal` and the brick step call it with 73 left,
  `RerouteSwitchSeeker` expands it with 78. `GetScreenTile(out)` must not cost
  more than 40, or `PursueNearbyEnemy` calls what retail expands.
- With that, which form a site has can be read off: two pairs of stores are
  the unnamed `GetScreenTile()`, one pair is a named tile filled through the
  pointer, a single shift without a store is `GetTileX()` or `GetTileY()`.
- `CMapMgr::IsValidTile` has one user, where it is needed for the budget.
  Fourteen more sites in the grunt steps, in `MiniMap.cpp`, `Projectile.cpp` and
  `Play.cpp` write the two tests out.
- `IsGruntAtSavedScreenPos` (free, in `GruntMovementInline.h`) has the body of
  `CGrunt::IsAtSavedScreenPos` (0x29a80), which retail keeps behind
  `UpdateAllGruntz` and calls three times. As an inline member it would be
  expanded at those three places; not settled.
- Refuted here: `MoveToTile` with the tile by value (98.4 in three exact
  functions), `SetArrivalCell(x, y)` (`TrackAssignedEnemy` 100 to 76), and
  `CanIssueAiOrders` in front of `HandleUnitContact` in `StepDefenderUnit`.

## `CPlay::DrawDebugStats` with `RECT GetViewRect()`

- 99.54, one stack slot: retail puts the returned `RECT` where `text` stands, and
  its frame is 16 bytes smaller. Every instruction is the same otherwise.
  Nineteen forms compiled: direct and copy initialisation, assignment, a `CRect`
  for the line, the locals in every order and at the top, `text` in each block,
  the result held by name or by reference (97.58), and three inline helpers. VC5
  lets an object share the slot of a character array only if it holds one
  itself, which the old `RecordBytes<RECT>` did.
