# Proposals: the class declarations (lane decls)

Bytes are those of the front end's arena in `SerialObjectFactory.cpp`. Names are ours unless it says otherwise.

## What retail's sizes say of the headers

| reading | evidence |
| :-- | :-- |
| **One header for each logic `.cpp`**, 16 in place of 62: its classes in the factory's order, and the procedures (`i32 AniCycle(CDynamic*)`) in it, without a name for the parameter | the 14 classes that come last in their `.cpp` are the ones behind which retail has more: 15 procedures are 928 bytes (`CSingleAnimation` +944), 10 are 636 (`CFortressFlag` +716), `CLevelTimer` is 3 KB (`CLevelTime` +3,328). `SerialObjectFactory.cpp` lists the classes `.cpp` by `.cpp`. The count of names in other units is no proof either way: with this step alone 14 functions reached 100 and 8 left it, with the whole lane 19 and 14 |
| the procedures stand behind the classes in `VisualAndMarkerLogic.h` and `FortressLogic.h`, behind `CCheckpointTrigger` in `TileTrigger.h`, in front of the classes in `InGameIcon.h` and `GruntIndicatorLogic.h` | with any other place the two neighbours are out by the size of the group, in opposite directions |
| **The type id of a logic is a `#define` in front of its class** | every class lacks 28 to 44 bytes, also one that has two constructors and `GetUserClassType` and nothing else; the define takes 12 and its name. **Inferred**: the bytes fit as well if each class had a header of its own without an include guard, and a declared copy constructor also takes 40. For the define speak the procedures, which would then stand in the header of the last class alone, and the framework's `Wap.h`, which had to read the ids of one game |
| `Archive` names its four parameters in every class but `CObjectDropper` | 192 each |
| `CreateParticlez` stands behind `CExplosion` | 140 too many in one row and too few in the next |
| The accessors `GetSmarts`, `GetPoints`, `GetScore`, `SetScore` are `CUserLogic`'s, not `CInGameIcon`'s | 276 too many in `CInGameIcon`, whose four took 268; without accessors `GruntUsingItem` falls from 99.99 to 99.35 |
| `CLevelTimer::SetPosition`, `GetElapsedMs` | 400 too few; `CPlay::OnStatusBarMove` placed the timer raw three times, two managers read its stamp. The lane of the inline members found the same two on its own |
| `MeterFrame` is a member of `CGruntHealthSprite`, its two constants are defines in front of it | inferred: 224 too few, and only the class and the three derived from it use them. As an enumeration in the class they were 220 too many |
| the constants of the hazards, of `CInGameIcon`, the sort keys: not in the class headers | no room; the enumeration of a teleporter's kinds does have room, and stays |

`SortKeyLayer.h` is read by `UserLogic.h`. Retail says only that it is read in front of the logics or not at all.

## The measure, before and after

Three runs of the fit for each, same seeds and time, one criterion (the 80% range is more than 40 away from the
common shift, or the median 150):

| | header for each class | now |
| :-- | --: | --: |
| stretches that differ, of 61 | 29 | 3 |
| sum of the medians' distances | 15,244 | 2,844 |
| wrong pairs of 13,237 with the sizes held and nine free numbers for each build | 1,074 | 552 |

The places of the procedures, the unnamed `Archive` of `CObjectDropper` and the kinds of the teleporter were chosen by
the fit that now agrees with them, and the fit leans on the sizes it starts from. The last row does not lean on
either; there, sizes moved by 20 to 60 bytes at random give 627 to 653, so that is all it resolves.

## For the landing

- The review lists name files that are gone. `include/Gruntz/X.h` is now in:

| header | had its own before |
| :-- | :-- |
| `VisualAndMarkerLogic.h` | `AniCycle`, `SingleFrameMessage`, `DoNothing`, `DoNothingNormal`, `SimpleAnimation`, `FrontCandy`, `BehindCandy`, `EyeCandy`, `FrontCandyAni`, `EyeCandyAni`, `BehindCandyAni`, `MenuSparkle`, `WayPoint`, `GuardPoint`, `SingleAnimation` |
| `FortressLogic.h` | `GruntStartingPoint`, `GruntCreationPoint`, `Warlord`, `ExitTrigger`, `Wormhole`, `SecretTeleporterTrigger`, `SecretLevelTrigger`, `GruntPuddle`, `Teleporter`, `FortressFlag` |
| `TileTrigger.h` | `WarpStonePad`, `TileTriggerSwitch`, `CBrickz`, `CheckpointTrigger`, `TileSecretTrigger`, `GiantRock`, `CoveredPowerup`, `TileTriggerTransition` |
| `LevelTimer.h` | `LevelTime` |
| `InGameIcon.h` | `ToyPeek`, `InGameText` |
| `GruntIndicatorLogic.h` | `GruntSelectedSprite`, `GruntHealthSprite`, `GruntStaminaSprite`, `GruntToyTimeSprite`, `GruntWingzTimeSprite`, `GruntToySprite`, `GruntPowerupSprite` |
| `ObjectDropper.h` | `DroppedObject`, `DroppedObjectShadow` |
| `Projectile.h` | `Boomerang`, `TimeBomb` |
| `EffectLogic.h` | `Particlez`, `Explosion` |
| `HazardLogic.h` | `RollingBall`, `SpotLight`, `KitchenSlime`, `PathHazard`, `RainCloud`, `Ufo` |
| gone, they held only includes | `ObjTypeRegistrars`, `GruntIndicatorSprite`, `LogicFnTable` |
| new, constants that one unit reads | `HazardConstants`, `InGameIconConstants` |

- A lane that edits one of these classes meets a deleted file in the rebase: its edit goes into the unit's header,
  the class text is the same.

## Leads

- **`GruntzMgr.h` may lack some 30 polymorphic classes.** The array of the vtable walk takes 740 bytes once the 147th class
  is passed, and retail has that room behind `CTileTriggerSwitch` (or `CCheckpointTrigger`) and nowhere else
  (492 short there, so the 740 do not fit exactly). Read so, 121 (or 118) classes with an inline constructor or destructor stand in front of `CAniCycle`; ours are 89, 74 of them in the
  prelude. The missing 25 to 34 KB of inline bodies in front of `State.h` may be the same thing seen from the other side.
  Of the classes that ours does not read there and that have such members: the 12 status bar items, the four of
  `NetMgr.h`, the states.
- `GruntVoice.cpp` has two headers, `GruntVoice.h` and `VoiceTrigger.h`. By the rule of the other 15 they were one. Nothing
  measures it: `CVoiceTrigger` is the last class of the factory.
- `GruntIdentity` and `CPoint` are the same two integers: `Init` takes the identity as a `CPoint` by value, which seven callers
  prove (two scalars lose all seven), and the members are saved as eight bytes.
- `m_placed` and `m_pending` of `CGruntPuddle` are written raw in `GruntUsingItem`: two setters, or one for both, take the
  budget that expands `CPlane::GetValue`.
- The instrument is in `notes/c1xx-trace` of the archive. This lane's additions are not there; they lie in its worktree,
  `build/scratch/fe/`, and go with it: `stretch.py` (our bytes by class and line), `fitrun.py` and `final.py` (from our text
  to the fit of the seven builds), `pool.cpp`, `beam.cpp` and `control.py` (the test with the sizes held), `table.py`, `doc.py`.
