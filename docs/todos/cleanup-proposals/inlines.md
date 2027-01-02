# Proposals: the inline members of the headers

Bytes are those of the front end's stream of bodies. The names of helpers are ours (inferred) unless it says otherwise.

## First set: members that stood in headers of ours

| what | where now | evidence |
| :-- | :-- | :-- |
| 30 members of `CGrunt` (the sprites, the queued coordinates, the saved position, the chase targets, the blocked mask, the pending pickup) | in the class | each is expanded in several units; they stood in eight headers of ours, each read by some of the units |
| `CCompConAI`: `IsGruntIdle`, `ChooseOpponent`, `FindNearbyEnemy` | in the class | the same; `CGrunt` in front, as `DeletePathList` and `IsGruntIdle` are kept |
| `CMapMgr`: `CanStepBetween`, `SetClipRect`, `InSearchBounds`, and `IsCellPassable` behind the class | `Brickz.h` | `IsCellPassable` is kept between `CellFlagsAt` and `GetMapMgr`, so its body is in front of `CGruntzMgr` |
| `CGruntzMapMgr`: the occupants, `GetGridSize` | `GruntzMapMgr.h` | expanded in six units |
| `CGruntMgr`: the camera, `GivePickup` | in the class | `GivePickup` needs `CGrunt`, so `GruntMgr.h` reads `Grunt.h` |
| `CPlay`, `CSetList`, `CTileTriggerLogic`, `CGiantRockLogic`, `CMiniMap`, `CProjectile`, `CBattlezDlg`, `CSBI_StatzTabGruntBar` | in the class | inline members with the body elsewhere |
| `CGruntzMgr::PlayVoiceAt`; `CGrunt::PlayVoiceInView` and `PlayGruntVoiceInView` behind the class | `GruntzMgr.h` | the register of the manager is held through the body |

- **The order in `GruntMgr.h` is retail's**: `Grunt.h`, the map, then `CGruntMgr`. `FindDetourStep` is followed by
  `GetFinalDestination`, `CellFlagsAt`, `IsCellPassable`; in `gruntzmgr` the closure for
  `CGruntMgr`'s array of lists stands between `CMapMgr::IsCellClear` and `CGruntzMapMgr::Term`.
- **New**: `CMapMgr::SetCellFlags` (five places) and `ClearCellFlags` (four): the y index is computed first, as the
  arguments of a call are. `CSpotLight::Stop` is exact for the first time. `IsValidTile` at 15 places
  that wrote it out; two keep the two tests (`UpdateAllGruntz`, `UpdateDumbChaser`), where it changes the code.
- As members of `CGruntzMgr` the two voice helpers of `CGrunt` leave 48 places as they are and break `SetDeath`, whose
  budget wants the cheaper call and the dearer body.

## Second set: places, and members that callers wrote out

Five order rows went with the place of a body alone. Each place is read from what retail keeps side by side.

| row | what settles it |
| :-- | :-- |
| `compconai` `GetPos`, `GetNext` | `CGrunt::GetPos` stands in front of `IsAtSavedScreenPos`; more than 16,493 bytes are in front of `CGrunt` |
| `gruntmgr` `CPoint::CPoint(int, int)` | `GruntMgr.cpp` reads `GruntzMgr.h` first: 52,021 is between `CGrunt::GetFinalDestination` and `CMapMgr::CellFlagsAt` |
| `compconai` `zDArray<CString>::operator[]` | `CPlane::Align` is an inline member in the prelude. It is called one call down, through `CWorldMgr::Align`: 72 is left there for its cost of 107, so cl calls it. At the top of `TrySpawnGrunt` 1,652 is left and it would vanish |
| `serialobjectfactory` `CGrunt::CDirectionInfo` | the constructors of `CGrunt` are declared at the top of the class, in front of `~CGrunt`, so the implicit constructor is made before the destructor |

New members, 152 with the accessors (two more are on main by the lane of the declarations). Each has a caller outside its class (counted by reference, not by name):

| owner | members | places |
| :-- | :-- | --: |
| `CGruntzStatusBar` | `ShowTab`, `GrabChip` | 6 |
| `CLevelTimer` | `SetPosition`, `GetElapsedMs` (found by the lane of the declarations too, by the size of the class; its text stands) | 5 |
| `CPlay` | `DrawMiniMap` (`Play.cpp` and `Multi.cpp`) | 2 |
| `CState` | `IsFrontPageLost` | 6 |
| `CGruntzMgr` | `GetTitleNumber`, `FindGrunt` | 11 |
| `CInputDeviceGroup` | `Poll`, `IsPressed`, `ResetState` | 14 |
| `CMultiPlayer` | `IsActiveRemote`, `Disconnect` | 8 |
| `CGruntMgr` | `StartLevel`: nine members of the class set from `CPlay::StartGame` | 1 |
| `CDynamicMgr` | `GetObjectById`, `GetSpriteById` in place of two free helpers of ours that took its raw map. The class has two kept functions that search its list for the same | 31 |
| `CStatsMgr` | the counters `AddAvailable...`, `Record...Found`, `AddElapsedTime` | 16 |
| `CGrunt`, `CPlayerSlot`, `CMulti`, `CGruntzMgr`, `CGruntzStatusBar`, `CPlay`, `CGruntMgr`, `CMultiPlayer`, `CGruntzCommand`, `CState`, `CLogic`, `CDynamic`, `CWap`, `CGameMgr`, `CGameApp`, `CMidiMgr`, `CNetMgr` and the tile triggers | the rest of sets of which the class had some | about 600 |

All names are inferred. That the callers keep their code does not prove an accessor: cl gives most of them
the same bytes either way. It proves the places below, where it does not.

### Where retail reads the member itself

Each was compiled with the accessor and lost its code; they stay raw.

| function | members |
| :-- | :-- |
| `CPlay::OnUpdate` | everything of the manager, the status bar and the player it reads |
| `CPlay::EnterMode` | `m_soundEnabled`, `m_ambientSoundMgr` |
| `CGruntzMgr::OnCommand` | the two flags of `CPlay`, the status bar, the level index (0.01 each) |
| `CMulti::UpdateGameFrame`, `DrawGameFrame` | the managers; the dock and the tab |
| `CMultiStartDlg`: `DoDataExchange`, `OnLoadCustom`, `OnSelchangeMaplist`, `OnSelchangeNetlist`, `InitNetControls`, `OnOK`, `OnUpdate` | every write of a flag of `CMulti`. Reads are free |
| `CGrunt::GiveItem` | the statistics, the level timer |
| `CGruntMgr::MoveUnitTo`, `CheckExitLevel`, `GruntUsingItem`, `FindDetourStep` | `m_coordRetryCount`, `m_statsMgr`, `m_pendingTrigger`, the two masks |
| `CRollingBall`, `CObjectDropper` | `m_direction`, `m_rollingballWanted` |
| `CCompConAI::AdvanceToEnemyBase` | `m_routeBlockedMask` |
| `CMultiMgr::CalcSyncCRC` | settled: the manager and the flags go through their accessors, the tool is written out, `m_object` is a member access; exact with one count (`h3.md`) |

### Tried and refused

- **A `PostCommand` for the 41 places that post a command to the game's window.** As a member of `CGruntzMgr` it breaks
  four functions that go through `g_pGruntzMgr` (`CGruntzStatusBar::OnLButtonDown` 99.71 to 92.92, `CGrunt::Exit`, `Load_OnCommand`,
  `ShowHelpMessage`) and `CMulti::ProcessMessage`: retail pushes the arguments before it loads the manager. The other places in the
  states keep their code, but `State.h` is read in front of `CGruntzMgr`, so `CState` cannot hold it. Perhaps a macro.
- **`CVirtPage::Copy` is an inline member of the prelude**, and `CCreditsState::OnUpdate` holds `FlipFrontAndRestoreOverlay`
  written out: both follow from the last order row of `creditsstate`. With both, `Copy` (60) has 109 left and is expanded: `OnUpdate`
  falls from 100 to 94.42. Retail wants less than 60 there: 6 to 12 more inline calls behind the flip, or some 50
  more cost in the wrapper in front of `Copy`. Get Medieval has the same instructions, so it does not choose.
- `CGruntzMgr::SetReplayDelay` for the 32 sounds of `SetSoundDelays` (48.23), one call for the ambient position (`OnUpdate` 96.43,
  `DrawGameFrame` 92.71), `UseCustomLevel` and `UseBuiltInLevel` in `CMultiStartDlg` (58 to 97), `ToggleLinked` for the four switches of `StepOnTile` (95.71).

### Files of ours that are gone

Their members stand in the classes, and nothing was left in them: `AniAdvanceCursorInline.h`, `BattlezGruntInline.h`, `BattlezRouteInline.h`,
`GruntCellInline.h`, `GruntCombatClockInline.h`, `GruntCoordInline.h`, `GruntMgrCameraInline.h`, `GruntMgrPickupInline.h`,
`GruntRouteInline.h`, `MapCellInline.h`, `MapClipInline.h`, `MapTraversalInline.h`, `PlayDefeatCountdown.h`, `SerialRefLookup.h`, `SetListInline.h`,
`TileTriggerLogicInline.h` and `Wwd/AniInline.h`. Still ours, with one or two bodies each: `GruntToolInline.h` (`TileCenterPixel`), `GruntDirectionInline.h`,
`GruntVoiceInline.h`, `WorldMgrInline.h`, `PageMgrInline.h`. `PlayInline.h` and `GruntzStatusBarInline.h` hold members that need a class read later.

## The byte account

Offsets of the first function that retail wants behind a body of the prelude, and what was missing.

| unit | function | needs | before the lane | now |
| :-- | :-- | --: | --: | --: |
| `gruntzmgr` | `~CState` | 77,152 | 46,862 | 96,914 |
| `play` | `LoadTriggers` | 336,353 | 302,454 | 344,698 |
| `play` | `SetViewCenter` | 327,785 | 309,299 | 351,521 |
| `battlezdlg` | `DoDataExchange` | 138,982 | 102,313 | 145,671 |

- **42.2 to 43.4 KB more stand in front**, where at least 30.3 to 36.7 were missing. Most were ours already, in headers that these units did not read.
- **Two units say when it is too much**: `gruntbehavior` allows 11.8 KB more (`CAni::RecordAt` behind its last function), `grunt` 26.8.
  So no further body is wanted by a row of these headers.
- **Still missing**: 34 KB in front of `CGruntMgr::GetClosestEnemyGrunt` (`CPlane::SetValue`), more than `gruntbehavior` allows in the shared headers, so
  at least 22 of them are in `GruntMgr.cpp` or in headers that only it reads. `~CGameMgr` needs 78 KB in front of
  `CGruntzMgr::Term` even with `Wap32.h` directly behind MFC.

## For the refresh of the counts

Seven edited functions wait for their count (the state drops of this lane). Each was compiled and is exact at some count: one order of two
operands decides, and only the hash of a name decides that. `CGruntzMgr::Init` is not edited and dips to 99.75 on these headers; it was not
searched to the end.

## For `docs/todos/rule-exceptions.tsv`

Decided by the coordinator: `GruntMgr.cpp` reads `GruntzMgr.h` in front of its own header. `gruntz verify include-order` now keeps the own
header of a pinned file where it is written, if another project header stands in front of it; the groups are checked as before.

```
0x075a10	??0CPoint@@QAE@HH@Z	include-order: the own header of a unit is its first project header	src/Gruntz/GruntMgr.cpp includes <Gruntz/GruntzMgr.h> in front of <Gruntz/GruntMgr.h> (config/cleanliness/include-order-pinned.tsv)	retail has the constructor of CPoint, at 52,021 of the bodies of the prelude, between CGrunt::GetFinalDestination (0x0759e0) and CMapMgr::CellFlagsAt (0x075a40), so more than that is in front of the map and less in front of CGrunt. No score changes. A rule-clean form needs that many bytes of inline bodies in what GruntMgr.h reads in front of the map; it cannot read GruntzMgr.h, which includes it
```
