# Proposals: shared inline helpers

What the lane measured and could not settle, or may not change itself. "Fits"
is the test of `gruntz verify thunk-order`. "Budget" is the inline budget of
cl 5.0 as `gruntz walls inline-trace` prints it.

## Units

- **`Brickz.cpp`, `BrickzLoad.cpp` and `GruntzMapMgr.cpp` are one object.** Their
  six functions stand side by side (0x810f0 to 0x82600), only the first has
  dynamic initializers, and `CGameLevel::LookupTile`, which only
  `BuildCellAttributes` calls among them, is kept behind `Archive`, the last.
  Joined as `GruntzMapMgr.cpp`, no score moves and the kept copy is in place
  (`gruntz exact marks --source` names it today). Rows to change: three in
  `units.toml`, three in `link_order.tsv`, nine in `data_compgen.tsv`.

## One function under two names

- **0x6b330, `CGameLevel::PointInBounds`, is the kept copy of the free
  `PtInRect(RECT*, int, int)`** of `Globals.h`: it fits (0.20%) with the
  declaration of the surviving NOLF header. So `PLAY_VOICE_IF_VISIBLE` and
  `PLAY_GRUNT_CUE_IF_VISIBLE` are `PlayVoiceInView` and `PlayGruntVoiceInView`
  with `PtInRect` refused by the budget. With `b32 CGruntzMgr::IsInView(CDynamic*)`
  nested in `PlayVoiceInView` more than thirty functions are right, `SetExit`
  and `UpdateScrollz` among them; `SetDeath` falls to 88, and
  `ResetIdleAnimation`, `SetUsingItem`, `SetAttack` and `SetWingz` fall too.
  Something else in those five is missing. Not applied.
- `SetExit` is also where retail keeps `CAni::RecordAt` (0x6b270); ours is kept
  by `AniAdvanceCursor.cpp` until then.

## Functions whose budget is known

The helper is right, the function around it lacks inline calls or body cost.
All sites count, free ones too: an accessor in place of a direct member read
adds one.

- `CRandomAmbientSound::Update` (0xcb30): each of the two draws must leave under
  49 to the inner `GetRandomNumber()`. 795 is left behind `CountDown`. An inline
  of the phase that costs about 207 with two more calls behind it gives it for
  both; nothing says what those two are. Until then the kept copy of
  0xcd00 comes from `BootyStateActivate.cpp`.
- `CGruntMgr::GruntUsingItem` (0x75e90): 150 of body cost, or six inline calls
  fewer, in front of the Gauntletz rocks. Then `SetCell` is refused at the
  shovel and expands at the rocks, `GetTileHandle` expands in `LookupTile`, and
  the kept copy of 0xd53a0 comes from `Play.cpp` as in retail.
- `CPlay::OnKeyDown`: about 11 calls behind the last sound.
  `CPlay::ProcessGruntzCommand`: about 28 behind GAME_BADSELECT.
  `CGrunt::ApplyCombatHitEffects`: about 25 behind GAME_CONVERSIONHIT; then the
  kept copy of 0x5b7e0 comes from `GruntCombat.cpp` as in retail.
  `CBootyState::UpdateWarp`: one call too many behind GAME_FLAGRISE.
- `CGrunt::SetWingz`: `PtInRect` (56) has 54 left and is called, so our link has
  a jump to `PtInRect` that retail lacks; 100 more in front of the voice, or two
  inline calls fewer, expand it.
- `GameSerializationCallback`: the budget is 95 to 119 too high for the last four
  constructor calls.

## Helpers that are not there

- **`CSprite::SetAni` is no inline**: retail calls it in `SetFacing`, `MovingToy`,
  `UpdateArrival` and twelve times in `SetDeath`.
- **`IsAnimationAct` exists**: written out, `CheckExit` goes from 100 to 73 and
  `CCompConAI::Update` from 100 to 92.7.
- **`HideSprite(CSprite*&)`** is right in `CGrunt::ClearWingz` only. As a function
  at the other sites it breaks `SetDeath`, `SetFreeze`, `StepBehavior` and
  `BeginPickupAnimation`; the macro stays there.

## Not measured

- One `RecycleCoordArray(CPtrArray&)` beside `RecycleCoordList` (`level-map.md`).
- The order of the classes in `ImageSets.h` (`level-map.md`).
- `CLightFx::CLightFx` is 94.87 at best and 0.00 in the bank: the comparison gives
  no score although 105 of 119 instructions align. Retail expands `FindTemplate`
  once of three calls, ours twice.

## Done here, to be removed from the other files

- `cleanup-tiletriggers.md`: one set of inlines for the tile of a cell, the
  random number, sound cues.
- `commands-sound.md`: the command manager; `Restart`; the random number.
- `objects-b.md`: default constructors, `IsEasyMode`, `PlayCueInView` (it is
  `PlaySoundInView`), the tile snaps.
- `devices.md`: `UpdateButtonEdge`, the destructors of NetMgr's nodes,
  `g_validateProviders`. The destructors of the DinMgr2 devices stay in
  `DinMgr2.cpp`: in the classes they are kept by the three device files, and
  retail has them in one object.
- `gruntz-mgr.md`: `IsValid`, the accessor names, `ChangeTile`.
- `level-map.md`: the position accessors, `AxisProbe`, `GameLevelMove.cpp`,
  `GetTileHandle`.
- `cleanup-grunt.md`, `status-bar.md`, `play-state.md`: the eleven names.

## Ledgers

- `docs/todos/rule-exceptions.tsv`: the rows of 0x0fe910 and 0x052fb0 and the four
  of 0x0986b0 describe code that is gone.
- `docs/todos/state-drops.tsv`: 0x110c10 is exact again.
- `config/lithtech_lineage.tsv`, `nolf-global-point-in-rect`: the adopted form is
  `PtInRect(RECT*, int, int)`, one expression, as in the NOLF header.
- `config/exact/link-marks.tsv` needs `gruntz exact marks --write`.
