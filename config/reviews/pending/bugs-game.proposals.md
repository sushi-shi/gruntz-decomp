# The original's bugs in the game's units: what was not marked

Remarks that start `Retail bug:` stand in the source of every function whose
statement is retail's. This list holds the rest.

## 1. Leads for the matching lanes: suspected faults in functions below 100

- `CGruntMgr::GruntUsingItem` (spy arm, four places): when the object of a cell is
  gone, `SetObjectIdAt(tileX, tileY, 0)` clears the spy's own tile; the object
  was read at `(x, y)`. Probably retail's own slip: mark it when the function
  is exact. In the same arm the light and the peek sprite of the left column
  take `SORTKEY_GRUNT_HUD` and `SORTKEY_OVERLAY` the other way round than the
  rows do.
- `CGrunt::StepHitAndRunnerBehavior` (HIST 100): `GetRandom(3) + tileY - 2` gives
  -2..1, so the grunt backs off further up and left than down and right.
- `CGrunt::UpdateGooberz`: the same area as `UpdateBrickz` (`tileX + r`, `tileY + r`
  without + 1), so the last column and row of the radius are left out; and the
  same `m_enemyDetectVoicePending = false` with no enemy near.
- `CProjectile::Init` (wingz arm): the loop started is `WINGZGRUNTLOOP`, the one
  `Move` starts is `PROJECTILELOOP`; as the first plays already, the second is
  heard only after the projectile has left the view once.
- `CGrunt::UpdateTimeBombz`: `m_enemyDetectVoicePending = false` with no enemy near, as in
  the marked steps of the other computer gruntz.
- `CGruntzMgr::OnCommand` (CMD_LOAD_SAVED_GAME): the arm of a custom Questz level does not
  clear `m_isBuiltInBattlezLevel`. Loaded out of a built-in Battlez game, which
  keeps the play state, `CPlay::SetLevel` looks for the custom file among the
  Battlez maps and fails. (CMD_TOGGLE_MUSIC): it asks for
  `GAMESTATE_CREDITS_OVER_CURRENT`, which `SetGameState` never creates;
  `OnActivateApp` asks for `GAMESTATE_CREDITS`. So music turned on or off in the
  credits changes nothing until they end.

## 2. Doubtful cases, not marked

- `CGruntzStatusBar::UpdateConveyorBelts`: the arms for dropping, backing up,
  retracting and returning test `m_clock.Expired()` and never start the clock
  again, so only the first frame waits `ConveyorBeltDelay`; the machines beside
  them start their clock for every frame. Retail bug, or meant: a belt that
  runs at the speed of the game.
- `CGruntzStatusBar::AddStatusBarSprite`: x is clamped at `cx - 0x22`, y is tested
  at `cy - 9` and set to `cy - 0x22`. Every caller places the sprite itself.
- `CGrunt::UpdatePostGuard`: in the state every post guard starts in
  (`AISTATE_SEEK`) it does nothing; only a blow puts it into `AISTATE_ATTACK`.
  Retail bug, or meant: a guard that never strikes first.
- `CGruntMgr::AddGrunt`: wand and scroll gruntz both get `TINT_DKYELLOW`; every
  other kind of computer grunt has a colour of its own.
- `SF_Init`: `g_sfDeviceRatings` has 16 places and the number of devices is not
  held to it.
- `CRandomAmbientSound::SetTimes`: a sound begins in its playing phase but
  nothing starts it, so its first play time passes in silence. Retail bug, or
  meant as a random delay.
- `CInGameIcon::GiveToGrunt`: an icon that comes back after a while is hidden, but its
  glitter stays and is removed only with an icon that does not come back.
  Retail bug, or meant: the glitter marks the place.
- `CGrunt::UpdateToolThief`: when the victim is gone, `m_arrivalCell.x = 0` names the
  first grunt; the same case below sets -1. The next pass mends it.
- `CGruntzMgr::BrowseWeb`, `LaunchApp`: the handles of the new process, and the one
  `ExistProcess` hands out, are never closed.
- `CGruntzMgr::Save`, `Load`: `m_loadingSaveGame` goes through the file, so it is false
  from the first lines of a load on. Nothing asks for it that late.

## 3. Statements of exact functions that look like a fault of ours

