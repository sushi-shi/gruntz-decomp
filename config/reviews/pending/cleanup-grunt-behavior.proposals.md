# Proposals: grunt behaviour and combat

Changes that `GruntBehavior.cpp` and `GruntCombat.cpp` need in other files.
Each bullet is one change, its place, and its evidence. Line numbers are leads;
search for the name.

## With a measured effect

- **Tally methods on `CGameStats`** (`include/Gruntz/GameStats.h`, beside
  `RecordSecretFound`): add inline `RecordToolPickup`, `RecordToyPickup`,
  `RecordTimedPowerupPickup` and `RecordCursePickup(i32 playerIndex,
  PickupType type)`, each incrementing its `m_*PickupsByPlayer` cell. Call them
  at the six tally sites of `CGrunt::BeginPickupAnimation`. Retail loads the
  stats object before the player index, as an inlined method does; the
  function goes from 98.36 to 100.
- **`CGrunt::ResetIdleAnimation` returns `i32`** (`Grunt.h`): retail clears
  `eax` before its only return. Return 0 on both paths. 97.69 to 98.29.
  Changes the mangled name, so every caller's unit is relabelled.
- **`CGrunt::SelectCombatHitCue` returns `SoundCue*`** (`Grunt.h`) instead of
  filling a `SoundCue*&`. `ApplyCombatHitEffects` compiles to the same code.
- **`SETDIR` stores x before y** (`GruntMovementMacros.h`, one user,
  `ApplyCombatHitEffects`): every arm of retail loads `m_lastTilePx.m_x` first.
  Costs 86.17 to 86.01. Drop its `this->` as well.

## Renames

- `CGrunt::m_arrivalFlags` to `m_blockedMask`, with `GetArrivalFlags` to
  `GetBlockedMask` and `ResetArrivalFlags` to `ResetBlockedMask` (`Grunt.h`).
  Every reader passes it as `blockedMask` (`MoveTo`, `MoveToTile`,
  `CanStepBetween`, `CanEnterCell`); its partners are `m_passableMask` and
  `m_routeBlockedMask`. In `ArrivalFlagsPreset.h` with it:
  `ARRIVAL_FLAGS_*` to `BLOCKED_MASK_*`, `ARRIVAL_FLAGS_PLAYER_SINGLE` to
  `BLOCKED_MASK_PLAYER_QUESTZ`, `MarkQuestzArrival` to `BlockQuestzExitArea`,
  and the file to `BlockedMaskPreset.h`.
- `CGrunt::UpdateArrival` to `StartToyUseAnimation` (`Grunt.h`): it starts acts
  G, L and P, whose updaters are `UpdateToyUseAnimation`,
  `UpdateVehicleUseAnimation` and `UpdateScrollUseAnimation`. Partner of
  `StartToolUseAnimation`.
- `CGrunt::RectSegProbe` to `SegmentCrossesRect` (`Grunt.h`, users in
  `Grunt.cpp`): tells whether a segment crosses an edge of a rectangle.
- `CGrunt::m_struckPose` to `m_attackPose` (`Grunt.h`):
  `StartTargetedAttackAnimation` stores the drawn `GruntAttackPose` in it.
- `CMotionState::m_reservedc0` to `m_reservedVector` (`MotionState.h`, users in
  `MovingLogicSerial.cpp`): the name holds an offset.
- `SORTKEY_ROLLING_BALL_BASE` to `SORTKEY_SCREEN_Y_BASE` (`SortKeyLayer.h`):
  the base of every key sorted by screen y. Then use it for the bare 100000 in
  `GruntBehavior.cpp`, `Grunt.cpp`, `HazardLogic.cpp`, `TileLogicPump.cpp`,
  `FortressLogic.cpp` and `GruntActionInline.h`. `GruntBehavior.cpp` also uses
  100033 (an attacker) and 800000 (a toy in use) as such bases.
- `CELL_FLAG_SPECIAL` to `CELL_FLAG_DEATH` (`MapCellFlags.h`):
  `BrickzCell::SetTileAttributes` sets it only for `TILEKIND_DEATH`, the two
  death bridges, an uncovered hole and the invisible tile.
- `ANIM_EVENT_COMPLETE` to `ANIM_EVENT_KEY_FRAME` (`WwdAniDrawValue.h`): the
  demo's `.INA` files carry event 1 on the last frame of idle, walk and toy
  loops, but in the middle of grunt `DEATH` and `ENTRANCEZ` animations.
- `CWarlord::m_ownerTag` to `m_deathVoiceGroup` (`FortressLogic`): it holds the
  warlord's death voice group and goes to `PlayVoice`.

## Retypes

- `CGrunt::m_colorIndex` to `ColorTint`, with `GetColorIndex` and
  `SetColorIndex`: `StepBehavior` draws `TINT_ORANGE` to `TINT_CYAN` and falls
  back to `TINT_WHITE`. `SetColorIndex` and `Place` bound it with
  `PICKUP_TIMEBOMB` and `PICKUP_MOVEICON_END`, which equal `TINT_COUNT`.
- `CGrunt::m_scrollSpell`, `m_activeSpell` and `m_wandSpellOverride` to
  `SpellId`.
- `b32` in `Grunt.h` where the definitions already say so: results of
  `ApplyCombatHitEffects`, `AttackGrunt`, `BeginAttack`,
  `BeginPickupAnimation`, `FinishActiveAction`, `GruntInRadius`,
  `HandleCombatContact`, `RectSegProbe`, `SetWingzEnabled`,
  `StartDeathMovement`, `UpdatePickupAnimation`; parameters of
  `ResetIdleAnimation` (all), `UpdateArrival` (both), `BeginPickupAnimation`
  (`forced`, `countStats`), `fromProjectile`, `requireTargetAtTile`.
- `b32` in `MapMgr.h` (`CanStepBetween`), `GameLevel.h` (`PointInBounds`) and
  `UserLogic.h` (`ApplyAnimation`'s `advanceImmediately`), for the same reason.
- `b32` for the 0/1 results of `CGrunt::MoveTo`, `IsWithinReach`,
  `IsInToyUseRange`, `ClaimSwitchTile`, `StepCompassMove`, `StepGruntMovement`
  and `CProjectile::LaunchProjectile`.
- `ClockInterval::Serialize` (`ClockInterval.h`, body in `SerialRecords.h`,
  included almost everywhere) and `CUserLogic::RecordFrameTick` with its
  overrides return `b32` `true`.

## New names needed

- Cell flags in `MapCellFlags.h`:

  | bit | set by | suggested name |
  | :-- | :-- | :-- |
  | `0x100000` to `0x800000` | `Play.cpp`, guard points of player 0 to 3 | `CELL_FLAG_GUARDPOINT_PLAYER0` to `3` |
  | `0x2000000` | `Play.cpp`, ToobSpikez | `CELL_FLAG_TOOBSPIKEZ` |
  | `0x8000000` | `StaticHazard.cpp`, an active hazard | `CELL_FLAG_STATIC_HAZARD` |
  | `0x10000000` | `HazardLogic.cpp`, a rolling ball's next cell | `CELL_FLAG_ROLLINGBALL` |

  Users: `StepBehavior` and `FinishToobMoveAnimation`, the `0x18000000` in
  `ArrivalFlagsPreset.h`, and `keep` in `Brickz.h`.
- A result enum for `CTriggerMgr::UseToyAt` and `UseEquippedToolAt`
  (`TriggerMgr.h`): -1 not in reach yet, 0 refused, 1 used. Readers:
  `AdvanceMotion`, `HandleCombatContact`, `Play.cpp`.
- A "no player" enumerator for -1 (`PlayerSlot.h`): the killer argument of
  `StartUnitDeath`, `StartDeath` and `SpawnExplosion`.
- A name for sort key -1 (`SortKeyLayer.h`): a grunt falling into a pit is
  drawn behind everything (`StartDeath`).
- `Grunt.cpp`, two toy moves: `m_passableMask | 0x18000482` is
  `m_passableMask | PASSABLE_FLAGS_INVOLUNTARY` (`ArrivalFlagsPreset.h`).
- `Grunt.cpp`, `CastSpell`: the spell counts 3 and 6 are `SPELL_COUNT_QUESTZ`
  and `SPELL_COUNT_BATTLEZ` (`SpellId.h`).

## Deletions

- `GruntScratchTeardown`: declared in `Grunt.h`, `GruntEntranceMove.h` and
  `GruntEntranceArrival.h`, defined and called nowhere. The last two headers
  hold nothing else.
- `GruntIdleVariant` (`Grunt.h`): no user; `GRUNT_IDLE2` and `GRUNT_IDLE3` are
  the same pose indices.
- `WarlordBattleTag` (`FortressLogic.cpp`): its values are the voice groups
  `VOICE_DEATHZKING` to `VOICE_DEATHZVIKING`.
- `HEALTH_EMPTY` (`HealthPct.h`) and `STAMINA_EMPTY` (`StaminaPct.h`): no user.
  Removing `HEALTH_EMPTY` moves `CGrunt::Place` through compiler state.

## Moves to class headers

These bodies sit at the end of the `GruntBehavior` and `GruntCombat` objects in
retail, where the compiler leaves copies of inline functions it could not
expand. Their place is the class header. This is placement evidence only: with
`FindAnimation` inline at every site, `StartDeath` and `StartExitAnimation`
fall to about 89, because our compile expands calls retail keeps.

- `CGameLevel::PointInBounds` (`0x06b330`) to `GameLevel.h`. The macro pairs
  `PLAY_*_IF_VISIBLE` and `PLAY_*_IN_VIEW` (`GruntSpriteMacros.h`) differ only
  in calling it or expanding it, so they are probably one pair.
- `AnimationRegistry::FindAnimation` (`0x06b2a0`) to `AnimationRegistry.h`. The
  `MapFind<CAnimationSequence>(...->m_animations, ...)` sites are its likely
  expansions.
- `CWapX::ApplyAnimation` (`0x06b2e0`) to `UserLogic.h`: the same operation as
  `SwitchAnimationAndMaybeAdvance`.
- `CAnimationSequence::AtChecked` (`0x06b270`) to `AniElement.h`;
  `WwdFactoryObject.cpp` calls it too.
- `SoundCueRegistry::Lookup` (`0x05b7e0`) to `SoundCueRegistry.h`: most likely
  `FindCue` itself behind `PlayCue`.
- `FindRegisteredObject` (file static in `GruntBehavior.cpp`, two users) to
  `CDDrawChildGroup`: both users have the same lookup-or-null shape in retail.

## Ledger

- `docs/todos/rule-exceptions.tsv`: drop the `0x0692f0` `BeginFreezeAnimation`
  row "sort-key compatibility macro retains its direct comparison". The
  function calls `SetSortKey`. Its second row still holds.

## Voice ids elsewhere

`include/Gruntz/VoiceGroupId.h` names both number spaces of `CVoiceManager`.
Replace the numbers below; the group names take the prefix `VOICE_`.

| value | name | users |
| :-- | :-- | :-- |
| `0x320` | `VOICE_ACKNOWLEDGE_SELECTGRUNT1` | `Grunt.cpp:4170` |
| `0x321` | `VOICE_ACKNOWLEDGE_SELECTGRUNT2` | `Grunt.cpp:4174` |
| `0x322` | `VOICE_ACKNOWLEDGE_SELECTGRUNT3` | `Grunt.cpp:4178` |
| `0x323` | `VOICE_ACKNOWLEDGE_GOODCOMMAND` | `Play.cpp:4153`, `4234`, `4240`, `4347`, `4353` |
| `0x324` | `VOICE_ACKNOWLEDGE_BADCOMMAND` | `Play.cpp:2691`, `4146`, `4219`, `4228`, `4269`, `4278`, `4332`, `4341`, `4382`, `4391`; `TriggerMgr.cpp:818` |
| `0x325` | `VOICE_ACKNOWLEDGE_ATTACKCOMMAND` | `Play.cpp:4286`, `4294`, `4399`, `4407` |
| `0x334` | `VOICE_CHECKPOINT_GOOD` | `TileLogicPump.cpp:417` |
| `0x335` | `VOICE_CHECKPOINT_BAD` | `TriggerMgrGrid.cpp:834` |
| `0x33e` | `VOICE_CURSOR_SCARED` | `Play.cpp:481`, `3404` |
| `0x340` | `VOICE_CURSOR_BAD` | `Play.cpp:2531` |
| `0x366` | `VOICE_ENEMYDETECT` | `BattlezMapConfig.cpp:2456`; `GruntArrivalScan.cpp:59`; `GruntArrivalUpdate.cpp:118`, `199`; `GruntBrickLayerStep.cpp:112`; `GruntChargeStep.cpp:120`; `GruntDefenseAlt.cpp:201`; `GruntDefenseLean.cpp:73`, `83`; `GruntDefenseStep.cpp:85`, `158`; `GruntDiggerStep.cpp:101`; `GruntGooSuckerStep.cpp:138`; `GruntPeerTracking.cpp:74`; `GruntPhaseStep.cpp:183`; `GruntReticleScan.cpp:132`; `GruntScanTarget.cpp:204`; `GruntSeekTarget.cpp:158`, `205`; `GruntWanderStep.cpp:102` |
| `0x370` | `VOICE_ENEMYSELECT` | `Grunt.cpp:4161` |
| `0x371` | `VOICE_ENEMYSELECT2` | `Grunt.cpp:4164` |
| `0x38e` | `VOICE_GIVETOY` | `TriggerMgrGrid.cpp:1320` |
| `0x3bf` | `VOICE_PICKUPZ_GENERIC` | `BootyStateActivate.cpp:1224` |
| `0x3f2` | `VOICE_SECRETSWITCH` | `TriggerMgrGrid.cpp:569`, `572` |
| `0x3fc` | `VOICE_SECRETSPOT` | `FortressLogic.cpp:1117` |
| `idx + 0x42e`, idx 0 to 2 | `VOICE_WARLORDZSINGLEPLAYER_BATTLECRY1` to `3` | `FortressLogic.cpp:1645` |
| `idx + 0x431`, idx 1 to 3 | `VOICE_WARLORDZSINGLEPLAYER_IDLE2` to `4` | `FortressLogic.cpp:1623` |
| `0x435` | `VOICE_WARLORDZSINGLEPLAYER_JOY` | `FortressLogic.cpp:1604` |
| `0x436` | `VOICE_WARLORDZSINGLEPLAYER_PANIC` | `FortressLogic.cpp:1432`, `1518` |
| `idx + 0x438`, idx 0 to 2 | `VOICE_WARLORDZMULTIPLAYER_BATTLECRY1` to `3` | `FortressLogic.cpp:1645` |
| `idx + 0x43b`, idx 1 to 3 | `VOICE_WARLORDZMULTIPLAYER_IDLE2` to `4` | `FortressLogic.cpp:1623` |
| `0x43f` | `VOICE_WARLORDZMULTIPLAYER_JOY` | `FortressLogic.cpp:1604` |
| `0x440` | `VOICE_WARLORDZMULTIPLAYER_PANIC` | `FortressLogic.cpp:1524` |
| `0x441` | `VOICE_BOOTY_SOUNDZ` | `BootyStateActivate.cpp:1238` |
| `0x442` | `VOICE_DEATHZKING` | `FortressLogic.cpp:1126` |
| `0x443` | `VOICE_DEATHNAPOLEAN` | `FortressLogic.cpp:1127` |
| `0x444` | `VOICE_DEATHZPATTON` | `FortressLogic.cpp:1128` |
| `0x445` | `VOICE_DEATHZVIKING` | `FortressLogic.cpp:1129` |
| cue `8` | `GRUNT_VOICE_ITEM` | `Grunt.cpp:1189` |
| cue `0xe` | `GRUNT_VOICE_LOSEITEM` | `Grunt.cpp:3884` |

- `CVoiceTrigger::Tick` (`GruntVoice.cpp:173`) takes its voice group from the
  level object's Smarts field; there is no number to replace.
- `CVoiceManager::ResolveGruntVoiceGroup` (`VoiceManager.cpp`) returns
  `VOICE_CUES_PER_BAND * n + cueId`. Sections SG12 to SG712 of the attributes
  file name the grunt of each band `n`.
- `PlayGruntVoiceCue`'s `cueId` and `PlayVoice`'s `voiceGroup`
  (`VoiceManager.h`) can take the enum types once every caller uses the names.

## Attributes file

The demo's attributes file is Monolith's own text and names many constants.

- Kept, decrypted, as `notes/gruntz-demo-DEMOBUTEZ.txt` in the
  `monolith-binaries` archive ([oracles](../../oracles/README.md)). It is
  `GAME/DEMOBUTEZ.TXT` of `GRUNTDEM.REZ`, Blowfish with the first four bytes of
  retail's key literal. `tools/gruntz-oracle/src/bin/butez.rs` reads such files.
- `[GruntPriority]` and `[GruntPercent]` name the 14 grunt voice cues.
- `[SG12]` to `[SG712]` name one voice section per grunt and cue; `[SG800]` to
  `[SG1093]` name the general voice groups. SG948 is absent, so
  `VOICE_MEGAPHONEZ_WARPSTONE` is inferred from its user.
- `[Wormhole]` lists light colours in comments: `LMCT_LIGHT` 0, `LMCT_RED` 1,
  `LMCT_GREEN` 2, `LMCT_BLUE` 3, `LMCT_YELLOW` 4, `LMCT_BLACK` 5,
  `LMCT_LTBLUE` 6. They are leads for `CreateLightFx`'s `shadeTableIndex`,
  which also takes higher values the comment does not list.
- `[Grunt]` calls `RessurectAIType` 4 "Defender".
- The other sections hold the shipped value of each `g_buteMgr` key: `General`,
  `Optionz`, `Cheatz`, `BootyCheatz`, `World`, `Font`, `Menu`, `BackPlane`,
  `StatusBar`, `WarpStone`, one per tool, toy and special grunt, `Projectile`,
  `Hazardz`, `Warlordz`, `Powerupz`, `Spellz`, `Brickz`, `Multiplayer`,
  `Battlez`.
- `StepBehavior` asks for `GruntGhostTransparencyOn`; the file spells the key
  `GhostTransparencyOn`. Retail's string is as written in the source: keep it.
- Compare with retail's own file (`GAME_ATTRIBUTEZ` in `GRUNTZ.REZ`) when a
  copy turns up. None was found, so the names rest on the demo.

## Tool

- Add a `gruntz walls` verb that shows every difference of one function between
  the candidate and the target object, with relocation names and jump targets
  masked. `walls diagnose` stops at the first difference. A working script is
  `notes/whole-function-diff.py` in the `monolith-binaries` archive; from a
  worktree root it takes a unit, a function name and a context line count.
