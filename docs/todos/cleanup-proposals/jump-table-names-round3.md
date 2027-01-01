# Cleanup proposals: names retail's jump table gives back, the fourth list

Continues [jump-table-names.md](jump-table-names.md),
[jump-table-names-game.md](jump-table-names-game.md),
[jump-table-names-families.md](jump-table-names-families.md) and
[jump-table-names-round2.md](jump-table-names-round2.md), whose rules hold
here ([the jump table](../../vc5/thunk-order.md)). The slots are bounded by our
own names in order as well
([narrow slots](../../tooling/image-diff.md#narrow-slots)).

- `narrow`, `wide`: how often, in percent, an unrelated name fits the slot, with
  those bounds and with the proven names alone.
- `tries`: how many decorated names, words times signatures, the search held that
  gave the name; `300000` is the generator of ordinary words, put on every slot.
  Empty: not recorded by the lane that proposed it.
- `by chance`: how many of those fit by accident, all slots of a pair or family
  together. Empty: not counted.
- `proven`: at most 0.2 by chance, over several slots or with an independent fact;
  or a family that holds on further slots after it was found. `likely`: an
  earlier lead that fits the narrow slot too, or a hit of a longer list with a
  fact outside the table. Everything else stands under Leads.

136 rows, 47 proven and 89 likely. All fit their narrow slots, and together they
stand in one ascending order. Check one with
`gruntz verify thunk-order --bounds fitting --candidates '0x08ddd0=DECORATED'`
and remove it when the source has it.

## Types and classes

| ours | retail | evidence |
| :-- | :-- | :-- |
| `struct Coord` | `class CPoint` | `Coord::Set(int, int)` returns `this`: it is the constructor `CPoint(int, int)`, the only name tried (0.22). `GetRandomWaypoint` returns it by value |
| `struct GruntDirectionCell` | `class CDirection` | `bool operator==(const CDirection&, const CDirection&)` and `operator!=`, free functions, the first spelling of the list for both (0.07 and 0.12). The tree has `CDirection` beside it |
| `struct BrickzNode` | `struct PATHNODE` | the seven members of `CMapMgr` that mention it fit with it and not without it |
| `class CLevelPlane` | `class CPlane` | `SetValue`, `GetValue` and `Align`, three narrow slots (0.10, 0.10, 0.02) |
| `class CGameLevel` | `class CWorldMgr` | `ActivateObjects` and `DeactivateObjects` (0.10 and 0.05) |

- `CPlane::Align` returns a `POINT`, the game's functions a `CPoint`: the engine
  does not use MFC's classes.
- **An array parameter is `int name[]`**, which the compiler writes `QAH`, not
  `PAH`. The linked switch keys of `Init` are one. Try it where a pointer to a
  table of a caller's locals does not fit.
- Spans of time are `unsigned long` once more: `FadeOutMusic`, `FadeInMusic`,
  `CLevelTimer::SetTime` and `AddTime`. `OnKeyDown` and `OnKeyUp` of the windows
  take `(int, long)`, as in the states.

## How the names are built

- **A free function carries its file in front**: `SF_` and `ScreenPos_` are
  proven, `Archive_` and `CD_` likely, as `Sparam_`, `Multi_`, `Audio_` and `Save_`
  were. Inside the file the verbs are the usual ones: `Init`, `Term`, `Reset`,
  `Update`, `Archive`, `Save`, `Load`, `Clear`.
- **The prefix names the file.** The link order is alphabetical and each of them
  stands in its place: `CmdScrollApply.cpp` and `MapLogic.cpp` are one file,
  `ScreenPos.cpp` (after `SBI_WarlordHead`), and `SoundFont.cpp` is `SF.cpp`
  (before `Sparam`). Likely: `SerialObjectFactory.cpp` is `Archive.cpp` (after
  `AmbientSoundMgr`, before `Attract`), `StartUpPrompt.cpp` and `WinAPICdRom.cpp`
  are `CD.cpp` (before `ChatBox`).
- `Exist` asks whether something is there: `ExistProcess`, `ExistFile`,
  `SF_ExistFile`, `SF_Exist`; likely `CD_ExistFile`, `CD_ExistGame` and
  `CSaveMgr::ExistSlot`.
- `CCompConAI` has a file for each tool, `Update<Tool>zGrunt(CGrunt*)`, beside
  `CGrunt::Update<Tool>z`.
- The manager of a thing returns it by key as `Get<Thing>`: `GetSound`,
  `GetAni`, `GetLogic`.
- What takes a brick, a rock or a cover away is `Destroy`, in three classes.

## `CGruntzMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x8ddd0 `EnsureStandardVideoMode` | `int DefVideoResolution(int)` | 0.02 | 0.27 | 1 |  | proven | beside `IsDefVideoResolution`; the slot is thirteen times narrower than when it was proposed |
| 0x8e3a0 `GetViewRect` | `RECT GetViewRect()` | 0.17 | 0.47 | 9 |  | proven | our name; two lanes measured that the rectangle is returned by value |
| 0x8e980 `FinishLevel` | `int Pause(int, int)` | 0.27 | 0.77 |  |  | likely | an earlier lead |
| 0x8eca0 `InitializeLobbyConnectionSettings` | `int IsLobbyLaunch()` | 0.05 | 0.40 |  |  | likely | an earlier lead in a slot eight times narrower |
| 0x8ee70 `ShowMessageBox` | `int ShowMessage(const char*, unsigned int)` | 0.17 | 0.37 | 3 |  | likely | an earlier lead |
| 0x8f120 `BrowseWeb` | `int BrowseWeb(const char*)` | 0.05 | 1.09 | 2 |  | likely | our name fits with a `const` text |
| 0x8f530 `DelayedQuit` | `void Exit()` | 0.30 | 1.16 |  |  | likely | an earlier lead |
| 0x8f620 `RefreshGameClock` | `void ResetGameTime()` | 0.20 | 0.59 |  |  | likely | an earlier lead |
| 0x8f9c0 `AppendChatMessage` | `int AddChatText(const char*)` | 0.10 | 0.42 | 9 |  | likely | an earlier lead |
| 0x8fa70 `GetGruntzDriveLetter` | `char GetCdRomDriveLetter()` | 0.37 | 0.45 | 17 |  | likely | an earlier lead |
| 0x90220 `Post` | `void StartLevel(int)` | 0.15 | 0.92 |  |  | likely | an earlier lead |
| 0x915d0 `FadeOutMusic` | `void FadeOutMusic(unsigned long)` | 0.12 | 1.01 | 5 |  | proven | a pair, `unsigned long` for both |
| 0x91620 `FadeInMusic` | `void FadeInMusic(unsigned long)` | 0.12 | 0.84 | 5 |  | proven | a pair, `unsigned long` for both |
| 0x91a40 `ReinitializeWorldForColorDepth` | `int SetDepth(int)` | 0.15 | 0.40 |  |  | likely | an earlier lead |
| 0x928c0 `GetWorldFileName` | `CString GetExternalWorld()` | 0.20 | 0.20 |  |  | likely | an earlier lead |
| 0x92e30 `CountActivePlayers` | `int GetNumPlayersPlaying(int)` | 0.12 | 0.30 | 765 |  | likely | an earlier lead |

## `CGruntMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x6da60 `EnqueueGuardBegin` | `void SetPlayerDefender(int, int)` | 0.32 | 0.45 | 27720 | 0.15 | proven | a pair, the only one; the attributes file has `PlayerDefenderRadius` |
| 0x6daa0 `EnqueueGuardEnd` | `void ClearPlayerDefender(int, int)` | 0.17 | 0.82 | 27720 | 0.15 | proven | a pair, the only one; the attributes file has `PlayerDefenderRadius` |
| 0x6e7e0 `FindAtPixel` | `CGrunt* GetClosestGrunt(int, int)` | 0.07 | 0.84 | 33696 | 75 | likely | beside `GetClosestEnemyGrunt` and `GetClosestFriendlyGrunt` |
| 0x79520 `HandleTargetSelection` | `int OnAction(int, int, int, int, int, int, int)` | 0.12 | 0.94 | 3 |  | likely | an earlier lead |
| 0x79b80 `CollectLevelWarpStone` | `void FoundWarpStone(int, int)` | 0.07 | 0.15 | 87 million | 860 | likely | a pair; 31 pairs of verbs in the list with the noun of `HasWarpStone` and `PlaceWarpStone` |
| 0x79d90 `LoseLevelWarpStone` | `void LostWarpStone()` | 0.15 | 0.40 | 87 million | 860 | likely | a pair; 31 pairs of verbs in the list with the noun of `HasWarpStone` and `PlaceWarpStone` |
| 0x7b330 `SpawnExplosion` | `int MakeExplosion(int, int, int, int)` | 0.10 | 0.17 | 10 |  | likely | an earlier lead |
| 0x7b440 `ApplyExplosion` | `int ExplodeBomb(int, int, int, int)` | 0.10 | 0.25 | 44 |  | likely | an earlier lead |
| 0x7be10 `CancelTargeting` | `void ResetActionCursor()` | 0.05 | 0.27 | 94 |  | likely | an earlier lead |
| 0x7be60 `ResurrectGruntsInArea` | `int RessurectGruntzInRadius(int, int, int)` | 0.05 | 0.12 | 1344 | 0.7 | likely | the attributes file spells `RessurectAIRadius` |
| 0x7c620 `SpawnPickup` | `int AddInGameIcon(int, int, int, unsigned long, int, int)` | 0.02 | 0.87 | 4 |  | likely | an earlier lead |
| 0x7cc60 `SaveSelectionGroup` | `int GroupSelectedGruntz(int)` | 0.05 | 0.17 | 132 |  | likely | an earlier lead |
| 0x7cf40 `CenterOnGroup` | `int CenterOnGruntz(int)` | 0.05 | 0.22 | 300 | 0.5 | likely | the selected gruntz are centred |

## `CPlay`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xcef50 `PrepareReturnToMenu` | `int DoGameOver()` | 0.15 | 0.52 |  |  | likely | an earlier lead |
| 0xcfef0 `DrawStateMessage` | `virtual int ShowPauseScreen()` | 0.17 | 0.79 |  |  | likely | an earlier lead |
| 0xd0a60 `AdvanceCursorAnimation` | `protected: int UpdateCursor(unsigned long)` | 0.07 | 1.26 | 8580 | 6.4 | likely | protected, as the two other functions of the cursor |
| 0xd0b30 `SaveUnderAndDrawCursor` | `protected: int DrawCursor(CVirtPage*)` | 0.20 | 0.87 | 4 |  | likely | an earlier lead; protected, as the two other functions of the cursor |
| 0xd0db0 `HandleDragMove` | `virtual int UpdateDrag(int, int, int)` | 0.27 | 0.54 | 20 |  | likely | an earlier lead |
| 0xd11e0 `RestoreCursorSaveUnder` | `protected: int RestoreCursorBackground()` | 0.10 | 0.12 | 5670 | 5.6 | likely | protected, as the two other functions of the cursor |
| 0xd1650 `DrawMessageFrame` | `void DisplayImageMessage(int, int)` | 0.05 | 1.19 | 3240 | 1.6 | likely | beside `DisplayTextMessage`, which fits its own slot |
| 0xd1890 `DrawMessageText` | `void DisplayTextMessage(int, int, int, int, int, int, int, RECT*)` | 0.17 | 1.34 |  |  | likely | an earlier lead, beside `DisplayImageMessage` |
| 0xd5f90 `FindStartPointAt` | `int CanCreateGrunt(int, int, int*, int*)` | 0.07 | 0.27 |  |  | likely | an earlier lead |
| 0xd8c60 `ResetViewport` | `int RestoreViewport()` | 0.15 | 0.89 | 10 |  | likely | an earlier lead |
| 0xd8d90 `StepViewportResize` | `int ChangeView()` | 0.10 | 0.62 |  |  | likely | an earlier lead |
| 0xd9160 `DiscardQueuedInput` | `int RemoveInputMessages()` | 0.10 | 0.69 |  |  | likely | an earlier lead |

## `CGruntzStatusBar`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xffcb0 `HitTestItems` | `CStatusBarItem* GetItemByPoint(int, int)` | 0.07 | 1.26 | 10 |  | likely | an earlier lead |
| 0x100b00 `ClearActiveTabContent` | `void RemoveSelectedTabItems()` | 0.07 | 1.09 |  |  | likely | an earlier lead; a pair, and `RemoveAllItems` |
| 0x102180 `BuildGameTabResumeButton` | `void Pause(int)` | 0.07 | 0.12 |  |  | likely | an earlier lead; a pair |
| 0x102200 `BuildGameTabPauseButton` | `void UnPause()` | 0.17 | 0.25 |  |  | likely | an earlier lead; a pair |
| 0x102250 `BuildActiveTabContent` | `int AddSelectedTabItems()` | 0.10 | 0.47 |  |  | likely | an earlier lead; a pair, and `AddAllItems` |
| 0x104d60 `TryActivate` | `int RestoreAllItems()` | 0.10 | 0.30 |  |  | likely | an earlier lead |
| 0x107920 `TryDiscardSelectedResourceAt` | `int ShredChip(int, int, int)` | 0.05 | 0.94 |  |  | likely | an earlier lead |
| 0x109a90 `ConsumeReadyGrunt` | `int TakeGrunt()` | 0.10 | 1.01 | 29 |  | likely | an earlier lead |
| 0x10b210 `CloseLevelOverlay` | `void RemoveDialog()` | 0.07 | 0.20 |  |  | likely | an earlier lead |
| 0x10b930 `SelectGruntOvenForPlacement` | `int GrabGrunt(int)` | 0.15 | 0.77 | 19 |  | likely | an earlier lead; the verb of `GrabToolChip` and its two sisters |

## `CGrunt`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x48400 `ReadConfigFromButeMgr` | `void SetAttributes()` | 0.07 | 0.67 | 61 |  | likely | an earlier lead |
| 0x4ac10 `SetFacing` | `void SetDirection(int, CDirection)` | 0.05 | 1.26 | 2160 | 2 | likely | the setter of the `CDirection` |
| 0x4d060 `SetEntrancePos` | `void StopGrunt(int, int)` | 0.27 | 0.49 | 20 |  | likely | an earlier lead |
| 0x511b0 `FaceTowardPixel` | `void TurnToFace(int, int)` | 0.05 | 0.15 | 21 |  | likely | an earlier lead |
| 0x514a0 `CanShowStamina` | `int CanUseItem()` | 0.10 | 0.10 | 105 |  | likely | an earlier lead |
| 0x62e10 `ResetIdleAnimation` | `int SetIdle(int, int, int)` | 0.07 | 1.19 | 28 |  | likely | an earlier lead |
| 0xf7d90 `StepToyerBehavior` | `int UpdateToyThief()` | 0.07 | 0.64 | 160 | 0.1 | proven | beside `UpdateToolThief`; the editor help calls the Toyer "a Toy thief" |

## `CCompConAI`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x2c0a0 `EnterDefenderMode` | `int SetMode(CGrunt*, int)` | 0.25 | 0.54 |  |  | likely | an earlier lead |
| 0x30f20 `PickAttackWaypoint` | `CPoint GetRandomWaypoint(CGrunt*, int)` | 0.05 | 0.52 | 1 |  | likely | an earlier lead, now that `Coord` is `CPoint` |
| 0x32ce0 `ScanRegion` | `int UpdateBrickzGrunt(CGrunt*)` | 0.05 | 0.47 | 129816 | 0 | proven | four of the files of one function each, one pattern: `Update<Tool>zGrunt` |
| 0x34c70 `CheckQueuedSpawnTile` | `int UpdateGauntletzGrunt(CGrunt*)` | 0.15 | 0.37 | 129816 | 0 | proven | four of the files of one function each, one pattern: `Update<Tool>zGrunt` |
| 0x35550 `ForcePlaceFromReserve` | `int UpdateShovelzGrunt(CGrunt*)` | 0.05 | 0.54 | 129816 | 0 | proven | four of the files of one function each, one pattern: `Update<Tool>zGrunt` |
| 0x358a0 `SendSpyToEnemyBase` | `int UpdateSpyzGrunt(CGrunt*)` | 0.12 | 0.20 | 129816 | 0 | proven | four of the files of one function each, one pattern: `Update<Tool>zGrunt` |

## `CCheatMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x22be0 `AddCheat` | `int SetCheat(const char*, unsigned int, unsigned long)` | 0.07 | 0.69 |  |  | likely | an earlier lead |
| 0x22c80 `RegisterCheats` | `void SetDefaultCheats()` | 0.20 | 0.62 |  |  | likely | an earlier lead |
| 0x23090 `CheckCode` | `int TryCheat(CString)` | 0.05 | 0.25 |  |  | likely | an earlier lead |

## `CPlane`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x311e0 `CLevelPlane::SnapToTileCenter` | `POINT Align(int, int)` | 0.02 | 1.01 | 380 | 0.1 | proven | with `SetValue` and `GetValue` |
| 0x77dc0 `CLevelPlane::SetCell` | `void SetValue(int, int, unsigned long)` | 0.10 | 0.20 | 1 |  | proven | with `GetValue` and `Align` |
| 0xd53a0 `CLevelPlane::GetTileHandle` | `unsigned long GetValue(int, int)` | 0.10 | 0.30 | 1 |  | proven | with `SetValue` and `Align` |

## `CState`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x8c6b0 `UnusedStateAction` | `virtual int UpdateMenu()` | 0.05 | 0.12 |  |  | likely | an earlier lead |
| 0xfa350 `LoadAndPresentTitlePage` | `int LoadAndDisplayScreen(const char*, int, int, int, int)` | 0.27 | 0.54 |  |  | likely | an earlier lead |
| 0xfa8f0 `FadeSineToBuffer` | `int DissolveFadeIn(int, unsigned long, unsigned long, int)` | 0.05 | 0.32 | 1 |  | likely | an earlier lead; the third of `DissolveFade`, `DissolveFadeOut`, `DissolveFadeIn` |

## `CStatsMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xfc9c0 `Init` | `int Init(STATS*)` | 0.10 | 0.10 |  |  | likely | an earlier lead |
| 0xfce00 `CurrentAreaCoinRatio` | `float GetAreaCoinPercentage()` | 0.02 | 0.30 | 384 | 0.1 | proven | the only name of its list; beside `GetCoinzArea` |
| 0xfd2e0 `SumElapsedTimeForCurrentArea` | `int GetCompletionTimeArea()` | 0.27 | 0.79 | 2548 | 7 | likely | the first name of its list, with the `Area` of its neighbours |

## `CChatMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x21c60 `AddMessage` | `int AddString(const char*, unsigned long, unsigned int)` | 0.15 | 0.94 |  |  | likely | an earlier lead |
| 0x22810 `DrawCenteredString` | `int DrawCenteredString(CString*, HDC__*, RECT*, int, int, int, int, int, int, int)` | 0.20 | 0.49 |  |  | likely | an earlier lead |

## `CCheckpointTriggerSwitchLogic`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x112a50 `BuildSmall` | `virtual int Init(CTriggerMgr*, int, int, int, int, int[], int, unsigned long, int)` | 0.12 | 0.57 | 594 | 0 | proven | both classes at once; the types of `AddTriggerSwitch`, the keys an array (`QAH`) |
| 0x112c70 `CTileTriggerSwitchLogic::AreCheckpointSwitchLinksActive` | `int IsEverySwitchDown()` | 0.10 | 0.52 | 16095 | 0.06 | proven | both classes at once; `SetDown` is the state it asks |

## `CCreditsState`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x396f0 `DrawScrollingCredits` | `private: int UpdateCredits()` | 0.15 | 0.27 |  |  | likely | a pair, both private; typed by hand, the number of tries was not recorded |
| 0x39c60 `StepVideo` | `private: int UpdateMovie()` | 0.07 | 1.19 |  |  | likely | a pair, both private; typed by hand, the number of tries was not recorded |

## `CLevelTimer`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x9c090 `SetTime` | `void SetTime(unsigned long, unsigned long)` | 0.10 | 1.26 | 9 |  | proven | a pair, `unsigned long` for both |
| 0x9c0e0 `AddTime` | `void AddTime(unsigned long, unsigned long)` | 0.10 | 0.64 | 9 |  | proven | a pair, `unsigned long` for both |

## `CMapMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x2b340 `Clip` | `void SetClipRect(CRect*)` | 0.12 | 0.35 | 534 |  | likely | an earlier lead |
| 0x9ea60 `AllocGrid` | `int Init(unsigned long, unsigned long, void (*)())` | 0.20 | 0.27 | 1 |  | proven | a pair with the derived class |

## `CMulti`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xb6b40 `AdvanceGameFrame` | `private: int UpdateGameFrame()` | 0.22 | 1.09 |  |  | likely | an earlier lead |
| 0xb78b0 `SelectNetworkProvider` | `private: CNetService* SelectNetworkService()` | 0.05 | 0.77 |  |  | likely | an earlier lead |

## `CSaveMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xe56b0 `SetCampaignComplete` | `private: void SetGamePerfect()` | 0.05 | 0.40 | 744 |  | likely | an earlier lead |
| 0xe56d0 `SlotFileExistsAt` | `int ExistSlot(int)` | 0.12 | 0.30 | 18144 | 22 | likely | the `Exist` of `ExistFile`; beside `SetSlot` |

## `CTileTriggerSwitchLogic`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x110460 `BuildSmall` | `virtual int Init(CTriggerMgr*, int, int, int, int, int[], int, unsigned long, int)` | 0.12 | 0.40 | 594 | 0 | proven | both classes at once; the types of `AddTriggerSwitch`, the keys an array (`QAH`) |
| 0x1104f0 `Setup` | `virtual int Init(CTriggerMgr*, int, int, int, int, int, unsigned long, int)` | 0.22 | 1.01 | 17280 | 38 | likely | the name of the two others, without the keys |

## `CVoiceMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x11c1a0 `BuildVoiceGroups` | `private: int AddSetLists()` | 0.07 | 0.92 | 1.8 million | 9 | likely | a pair, both private; the lists are `CSetList`, whose own member is `AddSetInfo` |
| 0x11c210 `BuildVoiceGroup` | `private: CSetList* AddSetList(int)` | 0.07 | 0.89 | 1.8 million | 9 | likely | a pair, both private; the lists are `CSetList`, whose own member is `AddSetInfo` |

## `CWorldMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xcedf0 `CGameLevel::ActivateVisibleObjectsOnMainPlane` | `int ActivateObjects()` | 0.10 | 0.25 | 1 |  | proven | a pair |
| 0xcee10 `CGameLevel::DeactivateDistantObjectsOnMainPlane` | `int DeactivateObjects()` | 0.05 | 0.54 | 1 |  | proven | a pair |

## `CActionOptions`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x9300 `RefreshIfActive` | `int Update(unsigned long)` | 0.12 | 0.27 | 300000 |  | likely | common to the managers |

## `CAniMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x6b2a0 `FindAnimation` | `CAni* GetAni(const char*)` | 0.15 | 0.20 | 300000 |  | proven | one pattern for two classes, `C<X>Mgr::Get<X>` of the proven `CSoundMgr::GetSound` |

## `CBrickzLogic`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x112ee0 `BreakTopBrick` | `int Destroy(CGrunt*)` | 0.07 | 0.45 | 300000 |  | proven | one word for the three classes that take something away |

## `CCoveredPowerupLogic`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x112590 `UncoverPickup` | `int Destroy(int)` | 0.17 | 0.37 | 300000 |  | proven | one word for the three classes that take something away |

## `CGameWnd`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x94c80 `OnKeyUp` | `virtual int OnKeyUp(int, long)` | 0.05 | 0.77 | 2 |  | proven | the handler of every window and state |

## `CGiantRockLogic`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x1122a0 `BreakRock` | `int Destroy()` | 0.07 | 0.45 | 300000 |  | proven | one word for the three classes that take something away |

## `CGruntVoice`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x11a870 `ResetPlayback` | `void Stop()` | 0.12 | 0.42 | 300000 |  | likely | with `Play` |

## `CGruntzMapMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x810f0 `BuildCellAttributes` | `int Init(unsigned long, unsigned long)` | 0.10 | 0.59 | 1 |  | proven | a pair with the base class |

## `CGruntzWnd`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x948e0 `OnKeyDown` | `virtual int OnKeyDown(int, long)` | 0.05 | 1.26 | 2 |  | proven | the handler of every window and state |

## `CLogicMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x9cab0 `FindTemplate` | `CLogic* GetLogic(const char*)` | 0.05 | 0.17 | 300000 |  | proven | one pattern for two classes, `C<X>Mgr::Get<X>` of the proven `CSoundMgr::GetSound` |

## `CMultiMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xc0070 `KeepEveryoneAlive` | `void SetEveryoneLagTime()` | 0.20 | 0.79 |  |  | likely | an earlier lead |

## `CMultiPlayer`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xc0c70 `ProcessPacket` | `int ProcessMsg(unsigned long, unsigned char*, unsigned long)` | 0.10 | 0.10 |  |  | likely | an earlier lead |

## `CMultiStartDlg`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xc4120 `EnableChatControls` | `int UpdateGameSettings()` | 0.07 | 0.52 |  |  | likely | an earlier lead; `CBattlezDlg` has the same member |

## `CPlayerSlot`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xdb2f0 `Deactivate` | `int DeactivateCompCon()` | 0.05 | 1.19 |  |  | likely | an earlier lead |

## `CPoint`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x75a10 `Coord::Set` | `CPoint::CPoint(int, int)` | 0.22 | 0.57 | 1 |  | proven | the body returns `this`: the constructor of MFC's `CPoint`, the only name tried |

## `CSpotLight`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xb1ee0 `UpdateHolding` | `int Stop()` | 0.02 | 0.10 | 300000 |  | likely | its second state; the attributes file has `SpotLightHazardStopTime` |

## `CTileMultiTriggerSwitchLogic`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x111f40 `CTileTriggerSwitchLogic::AreMultiSwitchLinksActive` | `int IsEverySwitchDown()` | 0.02 | 0.12 | 16095 | 0.06 | proven | both classes at once; `SetDown` is the state it asks |

## `CTriggerMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x1164a0 `AddLogicFromRecord` | `CTileTriggerLogic* AddTrigger(int, int, CDynamic*)` | 0.07 | 0.40 | 2800 | 2.1 | likely | the third overload; it returns what the other one returns |

## `CWapObj`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xd5da0 `IsReady` | `virtual int Init()` | 0.07 | 0.45 | 300000 |  | likely | the virtual between `IsValid` and the one that frees: `Init` and `Term` |

## Free functions

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xa3b0 `RegisterGameObjectLogicTypes` | `void AddLogics(CWap*)` | 0.10 | 0.35 | 31 |  | likely | an earlier lead |
| 0xd170 `SaveGame` | `int Archive_Save(CGruntzMgr*, const char*)` | 0.15 | 0.94 | 377156 | 5 | likely | a pair; the prefix is the file, which stands between `AniCycle` and the booty states |
| 0xd210 `RestoreGameFromFile` | `int Archive_Load(CGruntzMgr*, const char*)` | 0.22 | 0.59 | 377156 | 5 | likely | a pair; the prefix is the file, which stands between `AniCycle` and the booty states |
| 0x1fd50 `IsGruntzCDInAnyDrive` | `int CD_ExistGame()` | 0.02 | 0.20 | 37752 | 9 | likely | the file's prefix is `CD_`, with the `Exist` of `CD_ExistFile` and `SF_Exist` |
| 0x1fd70 `CdFileExists` | `int CD_ExistFile(const char*)` | 0.10 | 0.25 | 5000 | 5 | likely | `ExistFile` with a prefix, as `SF_ExistFile` |
| 0x1fde0 `CheckCdRomRegistry` | `char CD_GetDriveLetter()` | 0.10 | 0.77 | 9700 | 10 | likely | the prefix of `CD_ExistFile` |
| 0x3c7f0 `SameGruntDirection` | `bool operator==(const CDirection&, const CDirection&)` | 0.07 | 0.37 | 1 |  | proven | both operators in the plain spelling, the first of the list |
| 0x3c820 `DifferentGruntDirection` | `bool operator!=(const CDirection&, const CDirection&)` | 0.12 | 0.22 | 1 |  | proven | both operators in the plain spelling, the first of the list |
| 0x6b330 `CGameLevel::PointInBounds` | `int PtInRect(RECT*, int, int)` | 0.10 | 0.20 | 1 |  | proven | the declaration of NOLF's `Globals.h` |
| 0xebd30 `Cmd_ResetScroll` | `void ScreenPos_Reset()` | 0.12 | 0.59 | 12 million | 0.1 | proven | all four functions of the file share `ScreenPos_` |
| 0xebd70 `UpdateMgrScroll` | `void ScreenPos_Update(CGruntzMgr*, CGruntzStatusBar*, int)` | 0.05 | 1.09 | 12 million | 0.1 | proven | all four functions of the file share `ScreenPos_` |
| 0xec1c0 `StartScreenShake` | `void ScreenPos_Shake(unsigned long, int, int, int, int)` | 0.20 | 0.42 | 12 million | 0.1 | proven | all four functions of the file share `ScreenPos_`; `(int, int, int, unsigned long, unsigned long)` fits too |
| 0xec230 `SerializeScrollState` | `int ScreenPos_Archive(CArchiver*, int, unsigned int, long)` | 0.07 | 0.35 | 12 million | 0.1 | proven | all four functions of the file share `ScreenPos_` |
| 0xf8970 `SFManager_SelectBestDevice` | `int SF_Init()` | 0.17 | 0.17 | 30 | 0.05 | proven | all six functions of the file share `SF_` |
| 0xf8e20 `CloseSoundFontDevice` | `void SF_Term()` | 0.10 | 0.12 | 42 | 0.04 | proven | all six functions of the file share `SF_` |
| 0xf8ea0 `SoundFontDeviceReady` | `int SF_Exist()` | 0.35 | 1.06 | 66 | 0.2 | proven | all six functions of the file share `SF_` |
| 0xf8ec0 `SfDeviceInitKeys` | `int SF_Clear()` | 0.27 | 0.54 | 51 | 0.1 | proven | all six functions of the file share `SF_` |
| 0xf8f30 `BuildSoundFontPath` | `int SF_Load(char)` | 0.10 | 0.20 | 72 | 0.07 | proven | all six functions of the file share `SF_` |
| 0xf90f0 `SfFileExists` | `int SF_ExistFile(const char*)` | 0.12 | 0.59 | 72 | 0.09 | proven | all six functions of the file share `SF_`; `ExistFile` of `Utils.cpp` |
| 0x1189c0 `FileExists` | `int ExistFile(const char*)` | 0.15 | 0.69 | 9240 | 14 | proven | beside `ExistProcess`; found again in `SF_ExistFile` |
| 0x119320 `ButeParseErrorSink` | `void DisplayMessage(const char*)` | 0.07 | 0.07 | 300000 |  | likely | it only calls `CGruntzMgr::DisplayMessage` |

## Leads

Hits of lists that hold chance hits as well. Do not rename for these.

| ours | retail | narrow | wide | tries | by chance | remark |
| :-- | :-- | --: | --: | --: | --: | :-- |
| 0x13610 `SerializeSyncMarker` | `int Archive_Assert(CArchiver*, int, const char*, int)` | 0.35 | 0.45 | 1700 |  | the file prefix; its callers pass `__FILE__` and `__LINE__` |
| 0x183f0 `CBattlezDlgCustom::OnDblclkCustomMapList` | `protected: void OnDblClkListBox()` | 0.10 | 0.89 | 9282 | 9 |  |
| 0x1f9b0 `StartUpPrompt` | `int CD_VerifyGame(HWND)` | 0.10 | 0.42 | 103680 | 100 | beside `CD_ExistGame`, which it asks |
| 0x1ffe0 `GetGruntzDriveLetter` | a `CD_` function that looks for `GAME\GRUNTZ.EXE`; none plain | 0.15 | 0.35 | 39930 | 59 |  |
| 0x31c70 `CGrunt::GetTilePos` | `CPoint GetCurLocation()` | 0.05 | 0.27 | 8160 | 4 |  |
| 0x343f0 `CGrunt::RecycleCoords` | `void DeletePathList()` | 0.15 | 0.30 | 504 | 0.7 | the only hit |
| 0x39d00 `CCreditsState::FlashColor` | `private: unsigned long GetCurrentColor()` | 0.35 | 0.45 | 75264 | 260 | `UpdateCredits` draws with it |
| 0x39dc0 `CCreditsState::LoadCreditzAssets` | `void ToggleCheat()` | 0.17 | 0.89 | 12960 | 22 | it turns the flashing credits on and off |
| 0x3ad90 `RunCustomWorldDialog` | `CString Custom_GetWorldFile(HWND, CString*)` | 0.07 | 0.37 | 228000 | 170 | the prefix of the two dialog procedures of the file |
| 0x3b470 `WwdFile::ValidateMainBlock` | `int Custom_GetWorldLevel(CString)` | 0.05 | 0.67 | 238000 | 118 | the prefix of the two dialog procedures of the file; it returns the level number, so it is no member |
| 0x56f80 `CGrunt::EntranceTileOffset` | `POINT GetNextTile()` | 0.05 | 0.42 | 8160 | 4 |  |
| 0x6ea00 `CGruntMgr::CheckExit` | `void CheckExitLevel(int, int, const RECT*)` | 0.15 | 0.67 | 121500 | 180 |  |
| 0x759e0 `CGrunt::EntrancePx` | `CPoint GetFinalDestination()` | 0.12 | 0.20 | 8160 | 10 |  |
| 0x8f320 `CGruntzMgr::RejectWorldFileCommand` | `int DoExternalWorld()` | 0.10 | 0.35 | 3159 | 3 | beside `GetExternalWorld` |
| 0x901d0 `CGruntzMgr::IsMoviePathValid` | `int ExistMoviezRez()` or `ExistFecMoviez()` | 0.02 | 0.45 | 45045 | 11 | the verb of `ExistFile` |
| 0x919d0 `CGruntzMgr::SetSoundVolume` | `void SetMasterSoundVolume(int)` | 0.10 | 0.20 | 12000 million | 140000 | a pair; `CAmbientSoundMgr` has `SetMasterVolume` |
| 0x91a10 `CGruntzMgr::SetVoiceVolume` | `void SetMasterVoiceVolume(int)` | 0.10 | 0.20 | 12000 million | 140000 | a pair; `CAmbientSoundMgr` has `SetMasterVolume` |
| 0xc50f0 `CMultiStartDlg::CommitReadySelection` | `void HandleChangeReady(int)` | 0.10 | 0.12 | 8712 | 9 |  |
| 0xcf770 `CPlay::DrawDebugStats` | `void UpdateDebugStats()` | 0.10 | 0.30 | 2100 | 2 |  |
| 0xd0920 `CPlay::LoadCursorAnimation` | `protected: int SetCursorImages(const char*, int, int, unsigned long, int)` | 0.25 | 1.26 | 11016 | 27 |  |
| 0xd1ac0 `CPlay::UpdateCursorSnap` | `void ShowCursorSnapSprite()` | 0.20 | 0.87 | 25344 | 50 | the sprite is a `CCursorSnapSprite` |
| 0xd53d0 `CPlay::BuildRockAndCoveredPowerupLogics` | `int LoadTriggers()` | 0.10 | 1.01 | 8640 | 9 |  |
| 0xd5f00 `CPlay::SetCameraPosition` | `int SetViewCenter(int, int)` | 0.07 | 1.26 | 5040 | 4 |  |
| 0xd60b0 `CPlay::StartLevelPlay` | `protected: int StartGame()` | 0.10 | 0.42 | 10200 | 10 | protected, as the loaders beside it |
| 0xd9240 `CPlay::SetDefeatCountdown` | `int StartWarning(int, int)` | 0.12 | 0.49 | 25806 | 32 |  |
| 0xe81e0 `CSBI_MenuItem::ResolveFrame` | `int SetImage(const char*, int)` | 0.27 | 0.35 | 9360 | 26 | the first of its list |
| 0xe8480 `CSBI_MenuItem::ClearMatchingState` | `int UnsetState(int)` | 0.12 | 0.57 | 8736 | 11 | `Unset` as in `CCheckpointTrigger` |
| 0xea0f0 `CSBI_StatzTabArrow::SetUnsampledDirection` | `void SetIn(int, int)` | 0.20 | 0.52 | 1800 million | 17000 | a pair |
| 0xea170 `CSBI_StatzTabArrow::SetSampledDirection` | `void SetOut(int, int)` | 0.12 | 0.69 | 1800 million | 17000 | a pair |
| 0x11c730 `CVoiceMgr::StopVoice` | `void StopGruntTalking(int)` | 0.05 | 0.42 | 105600 | 52 |  |

## Names of ours that contradict their neighbours

The summary of `--bounds fitting` lists 26 on the tree of this pass. Each pair
or group holds one wrong name:

- **Settled by a row above, or by a lead**: `FadeOutMusic` and `FadeInMusic` (the type),
  `BrowseWeb` (the `const`), `CLevelTimer::SetTime` and `AddTime` (the types),
  `CGruntzWnd::OnKeyDown` (the type), `CCreditsState::StepVideo`,
  `CPlay::UpdateCursorSnap`, `CMultiMgr::KeepEveryoneAlive`.
- **Right, their neighbour was wrong**: `InitLevel26`,
  `CObjectDropper::GetUserClassType`, `CGrunt::ShowSelectedSprite`.
- **Wrong, without a better name**: `CMultiStartDlg::OnUpdate` and
  `HandleTypeSelchange`, `CGruntzMgr::DumpMemoryStats`, `ToggleUploading` and
  `OnMusicMuteBegin`, `CBootyState::ShowSecretz`,
  `CGruntPaletteTable::Init`, `CGruntzStatusBar::SetWellLevel` (beside the proven
  `SetWellGooLevel`), and `CCommandMgr::AddCommand(int, unsigned char, unsigned
  short, unsigned short, unsigned char)`, whose four overloads fit: 1,458 other
  mixtures of integer types do not. `CPlay::UpdateLogic` and
  `CGruntMgr::CheckExit` exclude each other.
- `CGameApp::ShowError` fits as `int ShowError()`; the override in `CGruntzApp`
  then does not, and no name of 3,200 fits both.
- `CMultiMgr::ProcessMessage` against `CCompConAI::AddGruntz` stays open. The
  second fits as a protected `void`, but it returns 1.

Ten functions whose names are reviewed as proven are out of place. Seven mention
`BrickzNode` and fit with `PATHNODE`. The other three, `Encode`, `Decode`
and `CActionOptions::Init`, are shared with overloads that fit: the overloads
with parameters have another name or type. 192 mixtures of `int` and `unsigned
long` do not help `CActionOptions::Init`, and the record `Encode(X*)` and
`Decode(X*)` take is the one of a save slot (below).

## Refuted

Names of the earlier lists and lane files that fitted the wide slot and do not
fit the narrow one. Drop them:

| ours | refuted |
| :-- | :-- |
| `CGruntzMgr::ShowToggleMessage` | `ShowToggleState`, with a `char*` and with a `const char*` |
| `CGruntzMgr::ToggleMonolithOverlay` | `DoMonolithMode` |
| `CGruntzMgr::GetRezPath` | `GetResFile` |
| `CGruntzMgr::FinalizeLevelAndShowResults` | `OnVictory` |
| `CGruntzMgr::RecomputeViewScale` | `UpdateActiveSize` |
| `CGruntzMgr::ShowMessageBox` | `MessageBox`; `ShowMessage` stays |
| `CPlay::CloseLevelOverlay` | `CloseGameMenu` |
| `CPlay::SetDefeatCountdown` | `DoCountdown` |
| `CPlay::CanQuickSave` | `IsGameRunning` |
| `CPlay::SetCameraPosition` | `SetView` |
| `CPlay::SetTinyViewportCurse` | `DoScreenShrink` |
| `CPlay::ForwardReady` | `EndChat` |
| `CPlay::LoadRequiredCharacterAssets` | `CheckGruntz` |
| `CPlay::StepViewportResize` | `StepView`; `ChangeView` stays |
| `CPlay::EnterMode` | `EnterGame(int)`, which does not fit the wide slot either |
| `CGruntzStatusBar::HitTestItems` | `GetItemUnderMouse`; `GetItemByPoint` stays |
| `CGruntzStatusBar::FinishResourcePlacement` | `OnPlacedItem`, `OnItemDrop` |
| `CVoiceMgr::BuildVoiceGroups` | a protected `BuildVoiceGroups`; `AddSetLists` is likely |
| `CMultiPlayer::GetNetFrameExtents` | `GetFirstAndLastNetFrame`, which excludes `MakeExplosion`; our name keeps fitting |

## How sure the list is

- **The earlier leads.** 76 of them fitted their wide slots. In slots that are
  0.29 as wide on average, bounded without any lead, 62 still fit. So about 20 of
  the 76 were wrong, and about 6 of the 62 that are left are: nine in ten of the
  rows marked `an earlier lead` are right.
- **Lists by hand.** 168 lists for 137 functions were put on eight other
  functions' slots each. A hit whose words a model of Monolith's names finds
  ordinary turned up for 61 functions in their own slot and for 52 in a wrong
  one, for the plainest names 19 and 12. A hit from a long list proves nothing,
  however well it reads.
- **Pairs.** 26 patterns for two functions, up to 90 million names each, were put
  on three wrong pairs of slots: 16 had an ordinary-looking hit in their own slots
  and 16 in the wrong ones. Pairs from long lists are therefore likely at most.

## Not found

What was tried, so that nobody repeats it. Counts are names, for a pair of functions both at once.

| what | tried |
| :-- | :-- |
| the record of a save slot (`SaveSlot`) | as `class` and `struct`, plain, in capitals, with `C` and with `tag`: 100,000 single words, 9 million pairs, and triples with the words about saves, on 13 functions: no name fits more than five |
| `CGruntDirectionData` | 60,000 words, 12 million pairs and 3,400 million triples on any three of its four functions |
| `CAniPlayer` | the same lists, with `C` and `CSBI_` |
| `CGruntPaletteTable` | 100,000 words, 16 million pairs and 730 million triples on five functions |
| `CPlay` and `CMulti`: `UnusedPlayQuery`, `UnloadLevel`, `UpdateGameplayInput` | 1,700 million for each pair |
| `HandleContinueInput` of both booty states | 1,700 million |
| the flag counters of `CStatsMgr` | 2.9 million nouns in 13 to 34 patterns on four functions |
| `ToggleToolTargeting` and `ToggleToyTargeting` | 5,200 million |
| the loop sounds of `CGrunt`, two pairs | 17,000 million each |
| the two combo boxes of `GruntzPlayer.cpp`, `GetColorName` and `GetDifficultyName` | 26,000 and 14,000 million |
| the setter and the test of a free colour in `GruntzPlayer.cpp` | 957 million |
| `RotateClockwise`, `RotateCounterclockwise` | 40,000 million |
| the two scans for objects; the two endings of a placement | 31,000 and 29,000 million |
| the two overloads that register a player; those that draw a border | 8 and 13 million |
| `PauseMusic` and `ResumeMusic` of `CGruntzMgr` | 81 million |
| `Encode` and `Decode` with a pointer | 32 million |
| `WaitForOtherPlayers`, `WaitForGameSettings`, `FrameSyncWait` | 14 million each, one at a time |
| `StepHitAndRunnerBehavior` | `Update` with 2.9 million endings. Its file stands between `Brickz` and `Defender`, so the name begins with `Br` to `De` |
| the files of `CCompConAI` for attack (three functions), defender, goo puddles and switches | 55,000 for each function; the pattern of the four sisters on defender and goo puddles |
| the screen shots and the text functions of `Tools.cpp` | 160,000 combinations, and 100,000 file prefixes on three of five |
| `SerializeTriggerLogic`, `SerializeSwitchLogic`, `FindLogic`, `FindSwitchLogic`, `FindBrickStackByCellKey`, `AddGiantRockLogic` of `CTriggerMgr` | 11 verbs for the pairs, 11,000 to 18,000 for the single ones |
| `CGameApp::InitDefault` and `CGruntzApp::Init` | 150 names with 432 signatures |
| the functions that take and return a net frame | ten verbs with the file prefixes |
| the struct of the two unproven `SendData...` overloads, `CMenuTree` | not searched with narrow slots |
