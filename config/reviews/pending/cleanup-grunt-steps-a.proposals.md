# Proposals: grunt steps, first half

Changes that reach files of other lanes. Scores were measured in this worktree
with the change applied and taken out again.

## Helpers

- `CGrunt::FinishCombat()` in place of `FinishGruntCombat(CGrunt*)`
  (`GruntToolInline.h`, used only by the step files):

  ```cpp
  inline void CGrunt::FinishCombat() {
      if (m_inCombat != false && m_attackQueued == false) {
          RESET_GRUNT_COMBAT_STATE(this)
      }
  }
  ```

  The body has to read the two members itself. With the accessors
  (`IsInCombat()`, `IsAttackQueued()`) cl drops a test that retail keeps.
  StepBrickLayerBehavior goes from 99.27 to 99.59, StepDiggerBehavior from
  98.56 to 99.26, StepGooSuckerBehavior from 97.96 to 98.25.
  StepObjectGuardBehavior can call it (93.02 with the accessors, 97.01 with
  this body) and drops its two written-out copies. StepDumbChaserBehavior and
  StepGauntletGruntBehavior do not change. The same condition around
  `RESET_GRUNT_COMBAT_STATE` stands 17 more times in `Grunt.cpp` (3),
  `GruntBehavior.cpp` (11), `TriggerMgrGrid.cpp` (2) and
  `GruntActionInline.h` (1), and in the four other step files as two early
  returns before the macro.
- One inline function for the four `SELECT_RANDOM_EXTENT_POINT*` macros
  (`GruntRandomPointMacros.h`):

  ```cpp
  inline Coord RandomExtentPoint(CGameObject* object, i32& spanX, i32& spanY) {
      spanX = abs(object->m_extent.right - object->m_extent.left);
      spanY = abs(object->m_extent.bottom - object->m_extent.top);
      Coord point = {object->m_extent.left, object->m_extent.top};
      if (spanX != 0) {
          point.m_x += rand() % spanX;
      }
      if (spanY != 0) {
          point.m_y += rand() % spanY;
      }
      return point;
  }
  ```

  Retail's code for this operation is the same in Bomber, Dumb Chaser,
  Gauntletz Grunt, Scroll Grunt, Magic Wand Grunt and Hit and Runner. The
  function gives it at each of the six; the first five are 100 with it. This
  lane's files already use only `SELECT_RANDOM_EXTENT_POINT_SPANS_FIRST`; the
  other three have one user left (`GruntScanTarget.cpp`), one
  (`GruntWanderStep.cpp`) and none (the `SEPARATE_BASE` one).
- Not helpers in the original: the combat block at the top of nine step
  functions (as one inline function it costs 5 to 29 points in the three
  measured, in two spellings) and the whole wander block (98.19 for the Scroll Grunt, which is
  100 with it written out). They were pasted from step to step.
- `MIRROR_GRUNT_ACROSS_ARRIVAL` has to stay a macro: as an inline function
  its `ScanCell` calls are called, and retail expands all eight.

## The other half of the step functions

The same changes, tried on the files as they stand:

- `StepHitAndRunnerBehavior` 91.63 to 93.23: the wander point through
  `SELECT_RANDOM_EXTENT_POINT_SPANS_FIRST`, the target's identity copied as
  one Coord (`Coord targetId = {...}; m_arrivalCell = targetId;`) instead of
  `SET_GRUNT_ARRIVAL_TARGET`, and the result of `TryAttackRememberedTarget`
  kept in a local before it is tested.
- `StepSmartChaserBehavior` 95.87 to 96.01 (identity and local; its wander
  point does not like the Coord form), `StepToolThiefBehavior` 96.36 to 96.56
  (local). `StepDefenderBehavior` does not change.
- What took Gauntletz, Scroll, Magic Wand and Dumb Chaser to 100 besides
  that: every arm ends in `break`, and in the attack state each place that
  gives up has its own state change and voice, because cl merges the tails
  itself.

## Types

- `b32` in `Grunt.h` for the results of all 16 `Step...Behavior` methods,
  `GruntInRadius`, `IsWithinReach`, `MoveToTile` and `IsArrivalRerollPending`,
  and for `TryAttackRememberedTarget`'s parameter. The 11 definitions here
  already say `b32`.
- `CGruntPuddle`: one `Coord m_tile` with `Coord GetTile() const` for
  `m_tileX`, `m_tileY`, `GetTileX` and `GetTileY`. `CellTargetable` went from
  89.47 to 100 when the puddle's tile was compared as a Coord.
- `b32 IsPuddleAt(Coord tile)` for `i32 CellTargetable(i32, i32)`
  (`GruntPuddle.h`): only one caller, and the by-value Coord compiles to the
  same bytes on both sides.
- An enum for `CTriggerMgr::UseEquippedToolAt`'s three results: -1 out of
  range, 0 refused, 1 used.
- `FIND_NEAREST_ENEMY_AT_TARGET` and `MARK_NEAREST_ENEMY_AT_TARGET`: the flag
  is a `b32` with `false` and `true`.

## Names

- File names. Retail links these 16 objects in the alphabetical order of the
  AI types: Bomber, Brick Layer, (Hit and Runner), Defender, Dumb Chaser,
  Gauntletz, Goo Sucker, Object Guard, Post Guard, Scroll, (Digger), Smart
  Chaser, Time Bomber, Tool Thief, Toyer, (Magic Wand), between
  `SBI_WarlordHead` and `SplashState`. So each original file was named for its
  AI type behind one prefix that sorts there. The three in brackets fit under
  another word: Digger as Shovel, Magic Wand as Wand (both words are in the
  attributes file), Hit and Runner as something from C to D. The prefix is
  not known; `Grunt<type>Step.cpp` keeps our scheme. One `rename:` row for
  each file is in the verdict list, the other half included.
- `m_blockedVoicePending` is `m_enemyDetectVoicePending`, with its two
  accessors: the only voice it gates is 870, ENEMYDETECT in the attributes
  file.
- `DWELL_STUCK_RESET_MS` is `DWELL_WANDER_MS`; a new `DWELL_BOMBER_REPATH_MS`
  for the bomber's 250.
- `AISTATE_PHASE_MIRROR_THEN_COOLDOWN` and `..._THEN_SEEK` are
  `AISTATE_BACK_OFF_THEN_COOLDOWN` and `..._THEN_SEEK`: the time bomber walks
  away from the breakable tile.
- Weaker: `m_arrivalCell` holds the chased grunt's player and unit index in
  the step functions that chase, and a tile in the time bomber's. A name for what the AI
  is after (`m_aiTarget`) would fit both.

## Ledgers and other files

- `include/Gruntz/VoiceGroupId.h` is the file `lane/cleanup-grunt-behavior`
  adds, byte for byte. If that lane changes it, its version wins.
- `docs/todos/rule-exceptions.tsv`, row `0x0f8240`: the reroll draw is
  `GetRandom(29999) + 30000` now and exact; only `rand() % 100` is still raw
  (`GetRandom(99)` gives `cmp edx, ebx` for retail's `test edx, edx`).
- `config/exact/names-in-front.tsv` after the merge: with 175 or 190 names
  more in front, the Gauntletz, Dumb Chaser, Magic Wand and Scroll steps are
  all 100 (99.11, 99.91, 99.91 and 99.92 without).
