# Proposals: grunt steps, second half

Changes that reach files of other lanes. Scores were measured in this worktree
at 71b593f73 plus this lane, with the change applied and taken out again.

## Helpers

- `ScreenTile(CGrunt*)` (`GruntMovementInline.h`) reads the sprite for each
  coordinate and shifts in place, without the `object` local:

  ```cpp
  inline Coord ScreenTile(CGrunt* unit) {
      Coord tile;
      tile.Set(unit->GetSpriteObject()->m_screenX, unit->GetSpriteObject()->m_screenY);
      tile.m_x >>= TILE_SHIFT_PX;
      tile.m_y >>= TILE_SHIFT_PX;
      return tile;
  }
  ```

  Retail loads the position once and shifts a copy per use; only this body
  gives that. `RerouteSwitchSeeker` 92.66 to 99.90, `StepHitAndRunnerBehavior`
  99.60 to 99.94, `StepToolThiefBehavior` 98.81 to 98.83, `CGrunt::Place`
  96.44 to 96.49, `RectSegProbe` 92.20 to 97.34, and the next item. Down, all
  by compiler state in statements that do not use it:
  `StepDefenderBehavior` 100 to 99.99, `StepDiggerBehavior` 95.38 to 95.36,
  `FinishActiveAction` 95.60 to 95.57. No other function of the 13 units that
  use it moves.
- `CTriggerMgr::FindNearestEnemy` (`BrickzCellFlags.cpp`) goes from 92.77 to
  100.00 with that body and the text the Smart Chaser's search was pasted
  from (96.62 without the new body):

  ```cpp
      for (i32 i = 0; i < PLAYER_SLOT_COUNT; i++) {
          if (i != w->GetPlayerIndex()) {
              for (i32 j = 0; j < TM_UNITS_PER_PLAYER; j++) {
                  CGrunt* cell = UnitAt(i, j);
                  // the test and the distance as they are
              }
          }
      }
      i32 reach = w->GetDefenderRadius() + w->m_reachRect.right + 1;
      CRect rc(
          ScreenTile(w).m_x - reach,
          ScreenTile(w).m_y - reach,
          ScreenTile(w).m_x + reach + 1,
          ScreenTile(w).m_y + reach + 1
      );
      if (best) {
          Coord bestTile = ScreenTile(best);
          if (!rc.PtInRect(CPoint(bestTile.m_x, bestTile.m_y))) {
              best = NULL;
          }
      }
  ```

  Then `GruntNeighborhoodInline.h` has no user left and can go.
- `CGrunt::FinishCombat()` as the first half of the step functions proposes
  it, reading the two members itself: confirmed on four more functions.
  `StepDefenderBehavior` is 100 with it and 99.98 with today's
  `FinishGruntCombat`; `StepToolThiefBehavior` 98.81 against 95.26;
  `StepHitAndRunnerBehavior` and `StepSmartChaserBehavior` do not change.
  Until it exists `GruntReticleScan.cpp` and `GruntSeekTarget.cpp` write the
  two tests out in front of `RESET_GRUNT_COMBAT_STATE`; replace all four
  places with the call.
- `RandomExtentPoint` (same proposal): the Smart Chaser takes the Coord form
  too now that its arms end in `break`, so
  `SELECT_RANDOM_EXTENT_POINT_SPANS_FIRST` is the only one of the four macros
  with users. The other three can be deleted, and with them
  `SET_GRUNT_ARRIVAL_TARGET`, `COPY_LAST_TILE_TO_DEFENDER`,
  `GRUNT_X_AT_SAVED_POS`, `GRUNT_SCREEN_Y_AT_SAVED_POS` and
  `AdjacentTileNeighborhood`.
- Open: `CGrunt::GetTilePos` (0x31c70) is probably that `ScreenTile` as a
  header inline. Its body is the same operation, and it is emitted right
  behind `PursueNearbyEnemy`, its first caller, as retained inlines are.
  Against it: as an inline it is expanded where `PursueNearbyEnemy` and
  `StepDefenderUnit` call it. Both calls stand in a square-root distance, so
  an inline distance function round them would explain it, but the one tried
  (`TileDistance(CGrunt*, CGrunt*)`) uses up `StepDefenderUnit`'s inline
  budget (92.34).
- Tried and refuted: `CUserLogic::GetScreenPos` as a header inline.
  `ScanRegion` falls from 100 to 76.32, because all four calls are expanded.

## Object boundaries

- `BattlezSpecialAnim.cpp` is not a retail object; its bodies belong at the
  end of `GruntStateStep.cpp`. Every object of this stretch ends with its nine
  direction-static initializers. `StepDefenderUnit` (0x33520) has none behind
  it; one set stands at 0x349a0 to 0x34c60, after `RecycleCoords` (0x343f0),
  `CanIssueAiOrders` (0x34460) and `zErrHandling::handle_inl` (0x34960).
  `link_order.tsv` already shows no initializer for `battlezspecialanim`.
  Compiled as an ordinary function behind `StepDefenderUnit`,
  `CanIssueAiOrders` stays 100 and the order of the four bodies is retail's.
  Rows 22 and 23 of `config/retail/link_order.tsv` become one.
- `SaveFrontBufferShot.cpp`, `ChainForward.cpp` and `SaveScreenshot.cpp` are
  probably one file: they are adjacent (0x114ec0 to 0x1151a3), have no
  initializers between them, and hold one operation, `SaveScreenshot` and its
  callers for the front, back and overlay buffer. Nothing in the image proves
  or excludes it.

## Names

- File names of the AI steps: the mapping of the first half is confirmed from
  the code for all five files here (Hit and Runner, Defender, Smart Chaser,
  Tool Thief, Toyer).
- The Battlez handlers follow the same rule. Objects 20 to 28 link in the
  order attack (`BattlezUnitStep`), brick (`GruntTileScan`), defender
  (`GruntStateStep`), queued spawn, goo (`BattlezRepath`), reserve, spy
  (`BattlezRetarget`), switch (`TileScan`): alphabetical by what each handles,
  and they stand between the checkpoint dialog and the configuration dialogs,
  so their prefix was probably a word like Computer. `Battlez<what>Step.cpp`
  keeps our scheme.
- `CBattlezAiController::ScanRegion` is `RouteToNearbyBrick`.
- `CGruntHealthSprite::HealthUpdate` is `Update`; `CGruntToySprite::m_lastLayer`
  is `m_toyType`.
- `PRIO` (`ScanGridMacros.h`) ranks a tool: `PICKUP_RANK`. The header scans no
  grid.
- `ChainForward.{h,cpp}` is `SaveBufferShot.{h,cpp}` if the three files are not
  merged; `DirCellMethods.cpp` is `GruntDirection.cpp`.

## Types

- `b32` in the headers for results that only say yes or no; the definitions
  here already say it: the 16 `Step...Behavior` methods (`Grunt.h`),
  `BindToGrunt` of the four sprite classes, `CGruntDirectionRecord::Serialize`
  (`GruntDirection.h`). Also `SaveScreenshot`, whose result
  `SaveOverlayBufferShot` returns.
- `CGrunt::m_arrivalCell` holds -1 in `m_x` when the tool thief chases nobody
  and 0 after its target vanished; the second looks like a slip of the original,
  not another state.
