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
