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
- `CGrunt::SetIdle` (GruntBehavior.cpp): `if (focused && idle > 90)`. `idle` is 1 or 2, so the
  first voice of an idle grunt is never heard. The bytes prove that this is the original: the
  result of the roll before it is thrown away and the register of `idle` is compared with 90. It
  evidently should be the roll. Mark it `Retail bug:` when the function matches.
- `CGrunt::PreprocessState` (GruntBehavior.cpp): `m_shimmerTiming` is stopped and never started, so
  an invulnerable grunt changes its colour in every frame. The ghost and the invulnerability end
  without removing `m_powerupSprite`, so the sign of an earlier powerup stays above the grunt.
  `GetRandom(5) + row - 3` gives -3 to 2, which is not even around the middle.
- `CGrunt::OnStruck` (GruntCombat.cpp): the easy mode rounds with `halfDamage + halfDamage % 5`,
  which is no rounding to five (8 gives 11). A kill by reactive armour is credited to -1, nobody.
- `CPlay::OnKeyDown` (Play.cpp): with the mission page open, `S` finishes the level and has no
  `return`, so the key goes on to the resource tab as well. In the placement of a toy chip the third
  row tests only `VK_CLEAR` and not `VK_NUMPAD5`, as the other rows test both keys: with Num Lock
  on, 5 puts the chip back and takes it again at once. `VK_NUMPAD0` is missing beside `VK_INSERT`,
  though `VK_DECIMAL` stands beside `VK_DELETE`.
- `CPlay::ProcessGruntzCommand` (Play.cpp), `PLAYERCMD_PLACE_GRUNT`: the sound GAME_BADSELECT is
  played whoever the order came from. Every other answer here asks for `g_curPlayer` first.
- `CCompConAI::Init`: `m_idleWanderRangeY` is taken from the width of the map and should be the
  height. The value of "EasyDifficulty" is read and thrown away, while the two other grades use
  theirs. `g_battlezWandUseChanceDenominator` is one global for all computer players, so the last
  one set up decides for the others, too.
- `CCompConAI::UpdateAllGruntz`: the action "C" is tested twice in the list before the flight from a
  time bomb, where the other lists have "I". Many arms leave with `return true` and not `continue`,
  so the gruntz behind them in the list are not updated in that frame.
- `CCompConAI::ResolveArrival`: `MoveToTile` gets the difference of two tiles where it wants a tile.
  `rowCell` is not moved on in the scan, so every column asks for the cell of the first one (perhaps
  OUR fault). The loop over the nine tiles around a rock returns with the first valid one.
- `CCompConAI::FindClosestGrunt`, `RouteToNearbyEnemy`: `PtInRect` leaves out the right and the
  lower edge, so the search reaches one tile less on these sides.
- `CCompConAI::AlertToIntruder`: for an intruder that advances, `ArrivalCell().x` is compared with
  the player. An advancing grunt keeps its target in `m_battlezTargetPlayerIndex`, and its arrival
  cell is -1, so a computer player is never alarmed by the advancing gruntz of another one.
- `CGruntzMapMgr::Init`: exit cells outside the map are not given back to the pool.
- `CRollingBall::Idle`: `m_fallLatch` is tested and never set.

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
- `CGrunt::MovingToy` (GruntBehavior.cpp): once `m_idleDelayTiming` has run out, the voice of a grunt
  on a toy is asked for in every frame. Retail bug, or meant: `PlayGruntVoice` may hold it back.
- `CGrunt::GiveItem` (Grunt.cpp): the conversion always runs for its own time and ignores the
  duration the level gives, as the other powerups do not. Retail bug, or meant.
- `CGrunt::SetIdle` and `SetAnis`: the idle poses 4 and 5 are loaded and never chosen.
- `CMultiBootyState`, `CBootyState::ShowSecretz`: both arms of the title are the same, "Secret Bonus
  Acquired:". Retail bug, or meant: one of them may have been the plural.
- `CState::OnRestore` (State.cpp): `m_cursorSavedSurfaceValid[1]` is set to true where
  `CPlay::EnterMode` sets both to false. Retail bug, or meant: with a back buffer in system memory
  only the first one is used. The picture is drawn over at once, so nobody sees it.
- `CAttract::OnUpdate`: `m_titleCountdownMs` is set and counted down, and nothing happens at 0.
  Retail bug, or meant: the title may have led to the demo once.
- `CCreditsState::ToggleCheat`: the song is played although the music is switched off, which
  `OnUpdate` asks for. Retail bug, or meant.
- `CPlay::SetLevel`: two areas do not set `g_nHazardDeath`. They have no hazards of their own, so
  the value left from the level before is never used unless a level maker puts one there.
- `CPlay::SetSoundDelays`: GRUNTZ_DEATHZ_DEATHZUNFREEZE1A stands twice. The freezing sounds are 1A
  and 2A, so the second was probably meant for 2A, if there is such a sound.
- `CPlay::ClearPlacedObjects`: a pad whose tile names an object that is gone is taken out of the
  list for good. Retail bug, or meant.
- `CPlay::GetMidi`: the tune of battles is drawn once for the whole run of the program, since the
  variable is static. Retail bug, or meant.
- `CPlay::AddObjects`: a switch under an uncovered powerup looks at the tile beneath, a trigger does
  not. Retail bug, or meant.
- `CExitTrigger::Idle`: a computer player that conquers a fort gets its creation points, but its own
  list of them is not extended, so it never uses them. Retail bug, or meant.
- `CSecretLevelTrigger::Idle`: a grunt without the right tool uses the trigger up. Retail bug, or
  meant as the only chance.
- `CWarlord::SetIdle`: the first idle animation is loaded and never chosen.
- `Multi_DropPlayerDlg`: the answer of one player goes to all, so the one who chooses to leave sends
  everybody home who has the dialog open. Retail bug, or meant.
- `FillSessionList` and the timer of `Multi_JoinDlg`: the line stays selected and not the game, so
  another game may be under it after a refresh.
- `ScreenPos_Update`: the shaking is added to the place of the camera and never taken back, so the
  view drifts. Retail bug, or meant.
- `ExistProcess` (Utils.cpp): the snapshot stays open when the process is found. The program ends
  right after that.
- `STEP_AXIS` (MotionMacros.h): the highest speed is held only in the positive direction. Nobody sets
  `m_maxVelocity`, so it stays at its huge first value and this is never seen.
- `CellKey` (TriggerMgr.h): `tileX * 0x100 + tileY` gives two tiles the same key in a level of more
  than 256 rows. Retail bug, or meant as the limit of a level.

## 3. Statements of exact functions that look like a fault of ours

No statement of a function at 100 looks wrong because of us: instructions, constants and targets
are retail's. What looks wrong are names:

- `TILEKIND_REVEALED_POWERUP`, `CELL_FLAG_REVEALED_POWERUP`: the tile is a hole. A grunt on it dies
  `DEATH_HOLE` (GruntBehavior.cpp), an object that falls on it vanishes (Projectile.cpp), the flag
  stands together with `CELL_FLAG_DEATH`, and it is what a grunt with a shovel may cross. The remark
  in `CDroppedObject::Dropping` therefore says "hole".

Two remarks that stood in the source before this pass are in functions below 100:
`CCompConAI::UpdateAllGruntz` and `CPlay::LoadScrollSpeedOptions`. They were left as they stood,
and their statements were not checked against the bytes again.
