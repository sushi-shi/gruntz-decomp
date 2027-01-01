# Cleanup proposals: names retail's jump table gives back, the third list

Continues [jump-table-names.md](jump-table-names.md),
[jump-table-names-game.md](jump-table-names-game.md) and
[jump-table-names-families.md](jump-table-names-families.md), whose rules hold
here ([the jump table](../../vc5/thunk-order.md)). Every name those lists prove
bounds the slots now: the mean interval is six buckets of 4,041, so an
unrelated name fits a slot about once in 670.

- `chance`: how often an unrelated name fits the slot with those bounds.
- `tries`: names times signatures tried on the slot up to the one that is
  listed; for a family, the patterns tried on all its slots together.
- `proven`: several slots, or one slot and an independent fact. `likely`: one
  slot, a fitting meaning and few tries. `lead`: one slot only; do not rename
  for it alone.

Rename types and classes first. Check a row with
`gruntz verify thunk-order --candidates 'OURS=DECORATED'` and remove it when
the source has it.

## Classes

| ours | retail | evidence | slots |
| :-- | :-- | :-- | --: |
| `class CBattlezAiController` | `class CCompConAI` | constructor, destructor, `Init(CGruntzMgr*, int, int)`, `Term`, `Archive`, `Save`, `Load`, `Update`, `AddGruntz`; the only one of 4,000 million names that fits six of them | 9 |
| `class CGameStats` | `class CStatsMgr` | `Term`, `Reset`, `Archive`, `SetLevel(int)` and the members below. The five-byte function we have as the destructor is `Term()`; the destructor is inline and calls it | 21 |
| `class CLatencyList` | `class CConMgr` | destructor, `Term`, `Init(int)` and six private members | 9 |
| `struct CLatencyNode` | `class CConInfo` | destructor, `CString GetName()`, the result of `AddCon` | 3 |
| `class CResourceNameList` | `class CSetList` | destructor, `RemoveAll`, and three members that hold `SetInfo` in their names | 5 |
| `class CResourceNameEntry` | `class CSetInfo` | constructor `(CString, unsigned long)`, destructor, and the members of both classes | 6 |
| `class CLightFxMgr` | `class CLightMgr` | `Init(CGruntzMgr*, unsigned long)`, `Term`. The second parameter is a number, as in `CMiniMap::Init`; the caller passes 0 | 2 |
| `class CNetPlayerNode` | `class CPlayer`, *likely* | `SendVersionInfo`, `SendToPlayer`, `SendGameSettings`: the first of 1,581 class names of one word, and three functions follow | 3 |

## How the names are built

- A class of one thing is `C<Word>Info` or `C<Word>`, its owner `C<Word>Mgr` or
  `C<Word>List`, and `<Word>` is often short: `Con`, `Set`, `Stats`, `Light`,
  `CompCon`.
- Plurals the player sees end in `z` in code too: `GetToyzArea`, `ResetKillz`,
  `InitWarpstonez`. Other plurals do not: `AddIpxCons`, `GotAllWarpLetters`.
- A dialog procedure is named after its resource, `DEBUG_POSITION` giving
  `Debug_PositionDlg`, or after its owner: `SaveMgr_SaveDlg`, `Mgr_AdvancedDlg`.
- The free functions that register a logic's states are static members, each
  the `BuildStateMap()` of its class.
- Spans of time and control identifiers are `unsigned long` and `unsigned int`
  where we have `int`. Helpers of a class are often private.


## `CGameStats`, retail `CStatsMgr`

21 proven, 2 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `~CGameStats()` | `void Term()` | 0.07% | 1 | the nine common functions, proven |
| `Reset()` | `void Reset()` | 0.10% | 1 | common to the managers, proven |
| `SetLevelNumber(int)` | `void SetLevel(int)` | 0.15% | 4 | six slots of `CStatsMgr`, proven |
| `RecordKill(int, int)` | `void IncreaseKillz(int, int)` | 0.32% | 121 | with `ResetKillz` and `GetKillz`, likely |
| `ClearKills()` | `void ResetKillz()` | 0.27% | 200 | two functions, one wording, proven |
| `CountKillsForPlayer(int)` | `int GetKillz(int)` | 0.07% | 200 | two functions, one wording, proven |
| `IsCampaignPerfect()` | `int IsGamePerfect()` | 0.20% | 760 | two functions, one wording, proven |
| `IsCurrentLevelPerfect(int)` | `int IsLevelPerfect(int)` | 0.22% | 760 | two functions, one wording, proven |
| `CurrentAreaHasAllWarpLetters()` | `int GotAllWarpLetters()` | 0.17% | 3024 | two functions, one wording, proven |
| `CurrentAreaHasWarpLetter(int)` | `int GotWarpLetter(int)` | 0.05% | 3024 | two functions, one wording, proven |
| `SumToyzCollectedForCurrentArea()` | `int GetToyzArea()` | 0.22% | 1100 | 5 of 5, one pattern, proven |
| `SumToyzAvailableForCurrentArea()` | `int GetPossibleToyzArea()` | 0.07% | 300000 | 5 of 5, one pattern, proven |
| `SumToolzCollectedForCurrentArea()` | `int GetToolzArea()` | 0.34% | 1100 | 5 of 5, one pattern, proven |
| `SumToolzAvailableForCurrentArea()` | `int GetPossibleToolzArea()` | 0.20% | 300000 | 5 of 5, one pattern, proven |
| `SumPowerupzCollectedForCurrentArea()` | `int GetPowerupzArea()` | 0.05% | 1100 | 5 of 5, one pattern, proven |
| `SumPowerupzAvailableForCurrentArea()` | `int GetPossiblePowerupzArea()` | 0.17% | 300000 | 5 of 5, one pattern, proven |
| `SumSecretsFoundForCurrentArea()` | `int GetSecretzArea()` | 0.10% | 1100 | 5 of 5, one pattern, proven |
| `SumSecretsAvailableForCurrentArea()` | `int GetPossibleSecretzArea()` | 0.15% | 300000 | 5 of 5, one pattern, proven |
| `SumCoinsCollectedForCurrentArea()` | `int GetCoinzArea()` | 0.07% | 1100 | 5 of 5, one pattern, proven |
| `SumCoinsAvailableForCurrentArea()` | `int GetPossibleCoinzArea()` | 0.05% | 300000 | 5 of 5, one pattern, proven |
| `SumGruntzLostForCurrentArea()` | `int GetDeathzArea()` | 0.12% | 64 | the same pattern, proven |
| `UpdateLevelRecord(int, int)` | `void UpdateLevelStats(int, int)` | 0.22% | 1599 | the class is `CStatsMgr`, likely |
| `Serialize(CFileMemBase*, SerialMode, LogicTypeId, int)` | `int Archive(CArchiver*, int, unsigned int, long)` | 0.05% | 1 | common to the managers, proven |

## `CGruntzMgr`

14 proven, 7 likely, 4 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Run(CGameWnd*, char*)` | `virtual int Setup(CGameWnd*, char*)` | 0.17% | 5 | likely |
| `CommitSinglePlayerProgress()` | `void UpdateStats()` | 0.07% | 1377 | it writes `CStatsMgr` back, likely |
| `PerFrameTick()` | `virtual int OnUpdate()` | 0.12% | 61 | it drives `CState::OnUpdate`, proven |
| `LoadLevel(int, int, int)` | `int SetGameLevel(int, int, int)` | 0.20% | 295 | with the two below, proven |
| `GoToNextLevel()` | `int SetNextGameLevel()` | 0.39% | 325 | with `SetGameLevel`, proven |
| `GoToPrevLevel()` | `int SetPreviousGameLevel()` | 0.07% | 482 | with `SetGameLevel`, proven |
| `XorLiveObjectFlags(int)` | `void ToggleDrawFlags(unsigned long)` | 0.10% | 6432 | lead |
| `ApplySavedVideoMode()` | `int RestoreVideoResolution()` | 0.10% | 1254 | with the three others, proven |
| `SetVideoMode(int, int, int)` | `int SetVideoResolution(int, int, int)` | 0.07% | 196 | with the two below, proven |
| `TryNextResolution()` | `int IncVideoResolution()` | 0.07% | 500 | with `DecVideoResolution`, proven |
| `TryPreviousResolution()` | `int DecVideoResolution()` | 0.05% | 570 | with `IncVideoResolution`, proven |
| `GetRect(U2@*)` | `RECT GetViewRect()` | 0.17% | 624 | likely |
| `OnCheckpointReached()` | `void DoCheckpointDialog()` | 0.24% | 162 | the `Do` dialogs, proven |
| `DebugJumpLevel()` | `int DoJumpLevelDialog()` | 0.15% | 543 | the `Do` dialogs, lead |
| `ShowModalMessage(const char*)` | `void DisplayMessage(const char*)` | 0.02% | 792 | `CGruntzApp` has the same member, proven |
| `ToggleObjectLayer()` | `int ToggleTopPlane()` | 0.10% | 2679 | 3 of 3, one pattern, proven |
| `ToggleHeightLayer()` | `int ToggleMiddlePlane()` | 0.05% | 2679 | 3 of 3, one pattern, proven |
| `ToggleBaseLayer()` | `int ToggleBottomPlane()` | 0.10% | 2679 | 3 of 3, one pattern, proven |
| `ResetClockGlobals()` | `void ClearCheats()` | 0.17% | 252 | likely |
| `HandleAppActivation(int, int)` | `void OnActivateApp(int, unsigned long)` | 0.12% | 24 | the handler of the window, proven |
| `SetGameClock(int, int, int)` | `void SetTimes(unsigned long, unsigned long, unsigned long)` | 0.05% | 2135 | likely |
| `RestoreMusicVolumeIfActive(int)` | `void OnRestoreMusic(int)` | 0.22% | 600000 | lead |
| `CountActivePlayers(int)` | `int GetNumPlayersPlaying(int)` | 0.12% | 765 | lead |
| `IsBattlezMapFile(CString)` | `int IsCustomBattlezLevel(CString)` | 0.34% | 153 | likely |
| `ResolveLevelChecksum(int, int, int, int, CString)` | `unsigned long GetLevelCRC(int, int, int, int, CString)` | 0.10% | 2349 | likely |

## `CMinimap`, retail `CMiniMap`

11 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `FreeSurface()` | `private: void RemoveSurface()` | 0.10% | 8358 | with `CreateSurface`, private, proven |
| `AllocSurface()` | `private: int CreateSurface()` | 0.05% | 8358 | with `RemoveSurface`, private, proven |
| `SetAreaPalette(LevelArea)` | `int SetTileSetColors(int)` | 0.15% | 1000 | with the eight `SetTileSet` functions, proven |
| `BuildRockyRoadzPalette()` | `private: int SetTileSet1Colors()` | 0.05% | 570000 | 8 of 8, one pattern, private, proven |
| `FillSpan(unsigned int, unsigned int, unsigned short)` | `void SetTileColors(unsigned long, unsigned long, unsigned short)` | 0.15% | 9456 | the words of the eight `SetTileSet` functions, likely |
| `BuildGruntziclezPalette()` | `private: int SetTileSet2Colors()` | 0.24% | 570000 | 8 of 8, one pattern, private, proven |
| `BuildTropiczPalette()` | `private: int SetTileSet3Colors()` | 0.22% | 570000 | 8 of 8, one pattern, private, proven |
| `BuildHighOnSweetzPalette()` | `private: int SetTileSet4Colors()` | 0.12% | 570000 | 8 of 8, one pattern, private, proven |
| `BuildHighRollerzPalette()` | `private: int SetTileSet5Colors()` | 0.07% | 570000 | 8 of 8, one pattern, private, proven |
| `BuildHoneyPalette()` | `private: int SetTileSet6Colors()` | 0.10% | 570000 | 8 of 8, one pattern, private, proven |
| `BuildMiniatureMasterzPalette()` | `private: int SetTileSet7Colors()` | 0.29% | 570000 | 8 of 8, one pattern, private, proven |
| `BuildSpacePalette()` | `private: int SetTileSet8Colors()` | 0.27% | 570000 | 8 of 8, one pattern, private, proven |

## `CBootyState`

10 proven, 1 likely, 1 lead.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `BuildWarpStoneGlitterAnimation()` | `int InitWarpstonez()` | 0.02% | 67748 | the pair, the only one; `Init` and `Update` as in the other three, proven |
| `UpdateWarpStoneGlitterAnimation()` | `int UpdateWarpstonez()` | 0.10% | 67748 | the pair, the only one; `Init` and `Update` as in the other three, proven |
| `BuildGruntSprintAnimation()` | `int InitRunningGruntz()` | 0.51% | 30472 | the pair; `Init` and `Update` as in the other three, proven |
| `UpdateGruntSprintAnimation()` | `int UpdateRunningGruntz()` | 0.12% | 30472 | the pair; `Init` and `Update` as in the other three, proven |
| `PickGruntSprintStartPosition(GruntDirection, int*, int*)` | `GetRandomStartPoint(QAEXHPAH1@Z)` | 0.20% | 3108 | lead |
| `BuildStatRevealSprites()` | `int InitScores()` | 0.07% | 4394 | 6 of 6, one pattern, proven |
| `UpdateStatRevealAnimation()` | `int UpdateScores()` | 0.02% | 4394 | 6 of 6, one pattern, proven |
| `BuildWarpLetterRevealAnimation()` | `int InitWarp()` | 0.07% | 4394 | 6 of 6, one pattern, proven |
| `UpdateWarpLetterRevealAnimation()` | `int UpdateWarp()` | 0.07% | 4394 | 6 of 6, one pattern, proven |
| `BuildBootyPerfectAnimation()` | `int InitPerfect()` | 0.07% | 4394 | 6 of 6, one pattern, proven |
| `CheckPerfectBonus()` | `int UpdatePerfect()` | 0.07% | 4394 | 6 of 6, one pattern, proven |
| `DrawCompletionOverlay()` | `void UpdateText()` | 0.02% | 595 | likely |

## `CBattlezAiController`, retail `CCompConAI`

9 proven, 1 likely, 1 lead.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `CBattlezAiController()` | `CCompConAI()` | 0.15% | 1 | 6 of 6 common functions, proven |
| `~CBattlezAiController()` | `~CCompConAI()` | 0.10% | 1 | 6 of 6 common functions, proven |
| `LoadConfig(CGruntzMgr*, int, BattlezDifficulty)` | `int Init(CGruntzMgr*, int, int)` | 0.32% | 6 | common to the managers, proven |
| `SpawnInitialGrunts()` | `int AddGruntz()` | 0.10% | 2363 | `CPlay::AddGruntz` has the same name, proven |
| `FreeArrays()` | `void Term()` | 0.10% | 1 | 6 of 6 common functions, proven |
| `Update()` | `int Update()` | 0.22% | 134 | common to the managers, proven |
| `UpdateUnits()` | `int UpdateAllGruntz()` | 0.17% | 1573 | likely |
| `Serialize(CFileMemBase*)` | `int Save(CArchiver*)` | 0.02% | 1 | 6 of 6 common functions, proven |
| `Deserialize(CFileMemBase*)` | `int Load(CArchiver*)` | 0.05% | 1 | 6 of 6 common functions, proven |
| `SerializeState(CFileMemBase*, SerialMode, LogicTypeId, int)` | `int Archive(CArchiver*, int, unsigned int, long)` | 0.07% | 1 | 6 of 6 common functions, proven |
| `EnterDefenderMode(CGrunt*, PickupType)` | `int SetMode(CGrunt*, int)` | 0.29% |  | lead |

## `CLatencyList`, retail `CConMgr`

9 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `PopulateOptions(NetConnectionType)` | `int Init(int)` | 0.07% | 1 | 3 of 3 common functions, proven |
| `Clear()` | `void Term()` | 0.07% | 1 | 3 of 3 common functions, proven |
| `AddNode(const char*, int, int)` | `private: CConInfo* AddCon(const char*, unsigned long, unsigned long)` | 0.05% | 400 | private like its five siblings, proven |
| `PopulateIpxOptions()` | `private: int AddIpxCons()` | 0.32% | 11730 | 5 of 5, one pattern, private, proven |
| `PopulateTcpIpOptions()` | `private: int AddTcpIpCons()` | 0.07% | 11730 | 5 of 5, one pattern, private, proven |
| `PopulateModemOptions()` | `private: int AddModemCons()` | 0.05% | 11730 | 5 of 5, one pattern, private, proven |
| `PopulateSerialOptions()` | `private: int AddSerialCons()` | 0.10% | 11730 | 5 of 5, one pattern, private, proven |
| `PopulateGenericOptions()` | `private: int AddOtherCons()` | 0.12% | 11730 | 5 of 5, one pattern, private, proven |
| `FillCombo(HWND, int)` | `int FillComboBox(HWND, unsigned int)` | 0.10% | 112 | the control is a `UINT`, likely |
| `~CLatencyList()` | `~CConMgr()` | 0.15% | 1 | 3 of 3 common functions, proven |

## `CMulti`

1 proven, 7 likely, 3 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `BuiltInLevelName()` | `CString GetLevelName()` | 0.17% | 10 | with `GetCustomLevelName`, proven |
| `SendPlayerIdMessageTo(CNetPlayerNode*, NetMsgId, int)` | `int SendToPlayer(CPlayer*, unsigned long, unsigned long)` | 0.17% | 7400 | two overloads; `CPlayer`, likely |
| `SendPlayerIdMessageToId(int, NetMsgId, int)` | `int SendToPlayer(int, unsigned long, unsigned long)` | 0.02% | 14800 | two overloads, likely |
| `DispatchRecvMsg(int, char*, int)` | `int ProcessMessage(unsigned long, void*, unsigned long)` | 0.17% | 1554 | likely |
| `HandleSystemMessage(DPMSG_GENERIC*, int)` | `int HandleMessage(DPMSG_GENERIC*, unsigned int)` | 0.12% | 810 | lead |
| `OnPlayerLeft(int)` | `int RemovePlayer(unsigned long)` | 0.34% | 672 | lead |
| `AnnounceOptionsOpened()` | `int SendPause()` | 0.29% | 52 | likely |
| `CheckDropTimeout()` | `void DoDropPlayer()` | 0.22% | 600000 | it calls `DoDropPlayerDialog`; the first of 600,000 generated names, likely |
| `SendKeepAlive()` | `void SendKeepAliveMessage()` | 0.10% | 600000 | `SendChatMessage`; the first of 600,000 generated names, likely |
| `SendGameConfig(CNetPlayerNode*)` | `int SendGameSettings(CPlayer*)` | 0.34% | 300 | `SendGameData` fits as well, lead |
| `SendVersionCheck(CNetPlayerNode*)` | `void SendVersionInfo(CPlayer*)` | 0.22% | 300 | `CPlayer`, likely |

## `CStatusBarMgr`, retail `CGruntzStatusBar`

5 proven, 2 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `BuildStatusBarTabs()` | `int AddAllItems()` | 0.12% | 2256 | with `RemoveAllItems`, proven |
| `ResetWidgets(int)` | `void RemoveAllItems(int)` | 0.17% | 532 | with `AddAllItems`, proven |
| `BuildGameTabContent()` | `int AddGameTabItems()` | 0.07% | 48 | with `AddAllItems`, proven |
| `ClearUnitSample(int)` | `int HideSideTab(int)` | 0.15% | 328 | with `AddSideTab` and `ToggleSideTab`, likely |
| `StartResourceGrinderDrop(int, int, int)` | `int SetFallingItem(int, int, int)` | 0.10% | 448 | with `UpdateFallingItem`, proven |
| `UpdateResourceGrinderAnimation()` | `void UpdateFallingItem()` | 0.15% | 385 | with `SetFallingItem`; the attributes file has `FallingItemDelay`, proven |
| `DiscardSelectedResource(int)` | `void ShredItem(int)` | 0.29% | 418 | likely |

## `CResourceNameList`, retail `CSetList`

4 proven, 2 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `~CResourceNameList()` | `~CSetList()` | 0.15% | 2500000 | the pair `CSetInfo`, `CSetList`, 4 of 4, proven |
| `FindEntry(CString, int)` | `CSetInfo* GetSetInfo(CString, int)` | 0.05% | 432 | 3 of 3 with the class name in them, proven |
| `FindByName(const CString&)` | `CSetInfo* FindSetInfo(CString&)` | 0.15% | 2592 | the third member with `SetInfo`, likely |
| `ClearPresenceMarks()` | `void UnMarkSets()` | 0.05% | 1090 | likely |
| `DeleteAllEntries()` | `void RemoveAll()` | 0.10% | 2500000 | the pair `CSetInfo`, `CSetList`, 4 of 4, proven |
| `AddEntry(CString, int)` | `void AddSetInfo(CString, int)` | 0.07% | 432 | 3 of 3 with the class name in them, proven |

## `CPlay`

3 proven, 2 likely, 1 lead.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `DrawDebugStatsFull()` | `void DisplayDebugInfo()` | 0.05% | 1016 | lead |
| `ResolveSharedAssetDirectories()` | `virtual int SetRezDirs()` | 0.17% | 504 | the directories are `CRezDir`s, likely |
| `LoadCursorSprites(int, int)` | `int SetCursor(int, int)` | 0.07% | 189 | with `ResetCursor`, proven |
| `LoadMusicSequences(int)` | `protected: virtual int LoadMusic(int)` | 0.22% | 387 | with `LoadWorld`; protected virtual like it, proven |
| `LoadLevelWorld(int)` | `protected: virtual int LoadWorld(int)` | 0.05% | 2 | 2 of 2; protected like its siblings, proven |
| `ConfigureSoundReplayDelays()` | `protected: int SetSoundDelays()` | 0.10% | 1180 | likely |

## `CResourceNameEntry`, retail `CSetInfo`

4 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `GetName()` | `CString GetSetString()` | 0.20% | 354 | the two strings of `CSetInfo`, proven |
| `~CResourceNameEntry()` | `~CSetInfo()` | 0.29% | 2500000 | the pair `CSetInfo`, `CSetList`, 4 of 4, proven |
| `GetObjectResourceSuffix()` | `CString GetRezString()` | 0.07% | 14000 | the resource path of the set; with `GetSetString`, proven |
| `CResourceNameEntry(CString, int)` | `CSetInfo(CString, unsigned long)` | 0.07% | 2500000 | the pair `CSetInfo`, `CSetList`, 4 of 4, proven |

## `CState`

0 proven, 4 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `LoadTitlePage(const char*, int, int, int, int, int)` | `int LoadScreen(const char*, int, int, int, int, int)` | 0.27% | 1205 | with `DisplayScreen`, likely |
| `PresentTitlePage(const char*, int, int, int, int)` | `int DisplayScreen(const char*, int, int, int, int)` | 0.29% | 1205 | with `LoadScreen`, likely |
| `FadeLightToBlack(int, int, int, int)` | `int CircleFadeOut(int, int, unsigned long, unsigned long)` | 0.07% | 48316 | the pair, in and out, with one signature, likely |
| `FadeLightToBackBuffer(int, int, int, int)` | `int CircleFadeIn(int, int, unsigned long, unsigned long)` | 0.02% | 48316 | the pair, in and out, with one signature, likely |

## `CTileTriggerLogic`

4 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `PlayMovementSound(TileCollisionKind)` | `void PlaySoundA(int)` | 0.07% | 10 | `CSoundMgr` has the same member, proven |
| `Tick()` | `virtual int Toggle()` | 0.12% | 21 | 2 of 2, proven |
| `StartTimedSequence()` | `int Start()` | 0.05% | 60 | called by `StartTimedTrigger`, proven |
| `UpdateTimedSequence(int)` | `int Update(unsigned long)` | 0.17% | 4 | common to the managers, proven |

## `CWarlord`

4 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterWarlordActions()` | `static void BuildStateMap()` | 0.17% | 1 | 16 of 16; a static member, not a free function, proven |
| `NotifyFortUnderAttack()` | `int SetPanic()` | 0.07% | 6 | `Set` and the state, proven |
| `ResolveDeathAnimation()` | `int SetDeath()` | 0.10% | 6 | `Set` and the state, proven |
| `ResolveJoyAnimation()` | `int SetJoy()` | 0.17% | 6 | `Set` and the state, proven |

## `CTriggerMgr`, retail `CGruntMgr`

1 proven, 2 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `CheckWarpStoneExit(int, int, RECT*)` | `void CheckExit(int, int, RECT*)` | 0.27% | 770 | likely |
| `HandleToolAnimationCue(int, int, int, int, PickupType, AnimationEventCode)` | `int GruntUsingItem(int, int, int, int, int, int)` | 0.12% | 987 | `CGrunt::UsingItem`, likely |
| `UpdateTargetingCursor(long, long)` | `int OnMouseMove(int, int)` | 0.12% | 536 | the handler of the status bar, proven |

## `CGruntVoice`

3 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterGruntVoiceActions()` | `static void BuildStateMap()` | 0.15% | 1 | 16 of 16; a static member, not a free function, proven |
| `HideIndicator()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |
| `UpdateIndicator()` | `int Play()` | 0.12% | 151 | its two states, proven |

## `CLightFx`

2 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Activate(const char*, const char*, int, int)` | `void Init(const char*, const char*, int, int)` | 0.10% | 1 | common to the managers, proven |
| `RebindNode()` | `int SetIdle()` | 0.07% | 755 | `Set` and the state, likely |
| `AdvanceAnim()` | `int Idle()` | 0.34% | 1 | state "A", as the third list says, proven |

## `CNetSession`, retail `CMultiMgr`

2 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Poll(int)` | `int ReceiveMessages(unsigned long)` | 0.12% | 4 | `CMulti` has the same member, proven |
| `SendTick()` | `int SendMessages()` | 0.27% | 280 | with `ReceiveMessages(unsigned long)`, likely |
| `AdvanceTick()` | `int AdvanceFrame()` | 0.10% | 10 | a lead of the second list that fits the narrower slot, proven |

## `CSaveGame`, retail `CSaveMgr`

2 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetMaxLevel(QuestLevel)` | `void UpdateLastLevel(int)` | 0.22% | 128 | with `UpdateMaxLevel`, proven |
| `SetCurLevel(QuestLevel)` | `void UpdateMaxLevel(int)` | 0.10% | 176 | with `UpdateLastLevel`, proven |
| `SetMagic()` | `private: void SetGamePerfect()` | 0.07% | 744 | `CStatsMgr::IsGamePerfect`, likely |

## `CTileTriggerContainer`, retail `CTriggerMgr`

3 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AddSwitchLogic(TrigLogicId, int, int, int, RECT, RECT, RECT, RECT, RECT, RECT, int, int, int)` | `CTileTriggerSwitchLogic* AddTriggerSwitch(int, int, int, int, RECT, RECT, RECT, RECT, RECT, RECT, int, unsigned long, int)` | 0.05% | 432 | with `AddTrigger` and `RemoveTriggerSwitch`, proven |
| `AddLogicDefaults(TileCollisionKind, TrigLogicId, int, int, int, int, int, int, int)` | `CTileTriggerLogic* AddTrigger(int, int, int, int, int, int, unsigned long, unsigned long, unsigned long)` | 0.05% | 3584 | both overloads; the three spans are times, proven |
| `AddLogic(TileCollisionKind, TrigLogicId, int, int, int, RECT, RECT, RECT, RECT, RECT, RECT, int, int, int, int)` | `CTileTriggerLogic* AddTrigger(int, int, int, int, int, RECT, RECT, RECT, RECT, RECT, RECT, int, unsigned long, unsigned long, unsigned long)` | 0.07% | 648 | both overloads, proven |

## `CActionOptionsMenuBar`, retail `CActionOptions`

1 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `UpdateHoverState(int, int)` | `int OnMouseMove(int, int)` | 0.05% | 37 | `CGruntMgr` has the same member, proven |
| `HitTestButtons(int, int)` | `int GetAction(int, int)` | 0.17% | 600000 | `CGruntMgr::OnAction`, likely |

## `CLatencyNode`, retail `CConInfo`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `~CLatencyNode()` | `~CConInfo()` | 0.10% | 1 | 2 of 2, proven |
| `GetName()` | `CString GetName()` | 0.07% | 1 | 2 of 2, proven |

## `CCursorSnapSprite`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterCursorSnapActions()` | `static void BuildStateMap()` | 0.05% | 1 | 16 of 16; a static member, not a free function, proven |
| `AdvanceAnim()` | `int Idle()` | 0.07% | 1 | state "A", as the third list says, proven |

## `CExplosion`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterExplosionActions()` | `static void BuildStateMap()` | 0.20% | 1 | 16 of 16; a static member, not a free function, proven |
| `Update()` | `int Idle()` | 0.07% | 1 | state "A", as the third list says, proven |

## `CGruntPuddle`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterLogic()` | `static void BuildStateMap()` | 0.15% | 1 | 16 of 16; a static member, not a free function, proven |
| `Place(int, int, int, int)` | `int Init(int, int, int, int)` | 0.15% | 1 | common to the managers, proven |

## `CImage`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `IsLoaded()` | `virtual int IsValid()` | 0.15% | 4 | common to the managers, proven |
| `GetClassId()` | `virtual unsigned long GetType()` | 0.12% | 750 | with `IsValid`, proven |

## `CInGameIcon`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterIconActions()` | `static void BuildStateMap()` | 0.07% | 1 | 16 of 16; a static member, not a free function, proven |
| `UpdateAvailablePickup()` | `int Idle()` | 0.32% | 1 | state "A", as the third list says, proven |

## `CInGameText`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterTextLogic()` | `static void BuildStateMap()` | 0.15% | 1 | 16 of 16; a static member, not a free function, proven |
| `UpdateHelpBook()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CKitchenSlime`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterType()` | `static void BuildStateMap()` | 0.27% | 1 | the family, 2 more, proven |
| `Tick()` | `int Idle()` | 0.24% | 1 | state "A", as the third list says, proven |

## `CLightFxMgr`, retail `CLightMgr`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Init(CGruntzMgr*, CGruntzMgr*)` | `int Init(CGruntzMgr*, unsigned long)` | 0.07% | 60 | 2 of 2, proven |
| `Reset()` | `void Term()` | 0.02% | 60 | 2 of 2, proven |

## `CPathHazard`

1 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterPathHazardActions()` | `static void BuildStateMap()` | 0.10% | 1 | 16 of 16; a static member, not a free function, proven |
| `UpdateWaypointPause()` | `virtual int Pause()` | 0.05% | 302 | likely |

## `CProjectile`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterType()` | `static void BuildStateMap()` | 0.10% | 1 | the family, 2 more, proven |
| `AdvanceAnimationAndDeleteWhenComplete()` | `int Idle()` | 0.07% | 1 | state "A", as the third list says, proven |

## `CSpotLight`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterSpotLightActions()` | `static void BuildStateMap()` | 0.07% | 1 | 16 of 16; a static member, not a free function, proven |
| `UpdateSwinging()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CToyPeek`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterIconState()` | `static void BuildStateMap()` | 0.07% | 1 | 16 of 16; a static member, not a free function, proven |
| `Update()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CActionArea`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `UpdateLightPulse()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CBrickz`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Trigger()` | `int Idle()` | 0.22% | 1 | state "A", as the third list says, proven |

## `CGruntzCmdMgr`, retail `CCommandMgr`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RemoveScheduledCommand(unsigned char, unsigned char)` | `void RemoveCommand(unsigned char, unsigned char)` | 0.10% | 50 | with `AddCommand`, proven |

## `CDemo`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `LoadLevelWorld(int)` | `virtual int LoadWorld(int)` | 0.05% | 600000 | 2 of 2, the first of 600,000 generated names, proven |

## `CDroppedObjectShadow`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Advance()` | `int Idle()` | 0.15% | 1 | state "A", as the third list says, proven |

## `CExitTrigger`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.15% | 1 | state "A", as the third list says, proven |

## `CFortressFlag`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CGrunt`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterGruntActions()` | `static void BuildStateMap()` | 0.15% | 1 | 16 of 16; a static member, not a free function, proven |

## `CGruntCreationPoint`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.07% | 1 | state "A", as the third list says, proven |

## `CGruntHealthSprite`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `HealthUpdate()` | `int Idle()` | 0.12% | 1 | state "A", as the third list says, proven |

## `CGruntPowerupSprite`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Update()` | `int Idle()` | 0.15% | 1 | state "A", as the third list says, proven |

## `CGruntSelectedSprite`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Update()` | `int Idle()` | 0.07% | 1 | state "A", as the third list says, proven |

## `CGruntStartingPoint`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterGruntStartingPointActions()` | `static void BuildStateMap()` | 0.24% | 1 | 16 of 16; a static member, not a free function, proven |

## `CGruntToySprite`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Update()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CChatBox`, retail `CGruntzChatBox`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `UnusedQuery(int)` | `int Update(unsigned long)` | 0.02% | 4 | common to the managers, proven |

## `CGruntzMultiCommand`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Allocate()` | `static CGruntzMultiCommand* GetFreeCommand()` | 0.07% | 864000 | 2 of 2, beside `Free` and `FreeAll`, proven |

## `CGruntzSingleCommand`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Allocate()` | `static CGruntzSingleCommand* GetFreeCommand()` | 0.12% | 864000 | 2 of 2, beside `Free` and `FreeAll`, proven |

## `CMapMgr`

0 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Clip(const RECT*)` | `void SetClipRect(CRect*)` | 0.12% | 534 | likely |

## `CMenuSparkle`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterMenuSparkleActions()` | `static void BuildStateMap()` | 0.10% | 1 | 16 of 16; a static member, not a free function, proven |

## `CObjectDropper`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Update()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CParticlez`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Update()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `GruntzPlayer`, retail `CPlayerSlot`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `GetDefaultName(int)` | `CString GetDefaultPlayerName(int)` | 0.12% | 32 | the best of 600,000 names, proven |

## `CRollingBall`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Update()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CSimpleAnimation`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterSimpleAnimLogic()` | `static void BuildStateMap()` | 0.24% | 1 | 16 of 16; a static member, not a free function, proven |

## `CSingleAnimation`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.10% | 1 | state "A", as the third list says, proven |

## `CStaticHazard`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `UpdateIdleState()` | `int Idle()` | 0.32% | 1 | state "A", as the third list says, proven |

## `CStatusBarSprite`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.05% | 1 | state "A", as the third list says, proven |

## `CTeleporter`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `CTeleporter_RegisterActs()` | `static void BuildStateMap()` | 0.22% | 1 | 16 of 16; a static member, not a free function, proven |

## `CTileSecretTriggerLogic`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Tick()` | `virtual int Toggle()` | 0.10% | 21 | 2 of 2, proven |

## `CTileTrigger`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.12% | 1 | state "A", as the third list says, proven |

## `CTileTriggerSwitch`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.07% | 1 | state "A", as the third list says, proven |

## `CTileTriggerTransition`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `UpdateTransitionAnimation()` | `int Idle()` | 0.22% | 1 | state "A", as the third list says, proven |

## `CTimeBomb`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `UpdateCountdown()` | `int Idle()` | 0.12% | 1 | state "A", as the third list says, proven |

## `CToobSpikez`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.24% | 1 | state "A", as the third list says, proven |

## `CVoiceTrigger`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Tick()` | `int Idle()` | 0.07% | 1 | state "A", as the third list says, proven |

## `CWarpStonePad`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvanceAnim()` | `int Idle()` | 0.15% | 1 | state "A", as the third list says, proven |

## `CWormhole`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterWormholeLogic()` | `static void BuildStateMap()` | 0.05% | 1 | 16 of 16; a static member, not a free function, proven |

## Free functions

19 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `AdvancedOptionsDialogProc(HWND, unsigned int, unsigned int, long)` | `int Mgr_AdvancedDlg(HWND, unsigned int, unsigned int, long)` | 0.10% | 21638 | the resource `CONFIG_ADVANCED`; the prefix is the manager, as in `SaveMgr_`, proven |
| `VideoOptionsDlgProc(HWND, unsigned int, unsigned int, long)` | `int Config_DisplayDlg(HWND, unsigned int, unsigned int, long)` | 0.10% | 7 | named after the dialog resource, 12 of 12, proven |
| `CustomWorldDlgProc(HWND, unsigned int, unsigned int, long)` | `int Custom_WorldDlg(HWND, unsigned int, unsigned int, long)` | 0.12% | 7 | named after the dialog resource, 12 of 12, proven |
| `CustomWorldInfoDlgProc(HWND, unsigned int, unsigned int, long)` | `int Custom_WorldInfoDlg(HWND, unsigned int, unsigned int, long)` | 0.12% | 7 | named after the dialog resource, 12 of 12, proven |
| `EditAttribsDlgProc(HWND, unsigned int, unsigned int, long)` | `int Edit_AttribsDlg(HWND, unsigned int, unsigned int, long)` | 0.15% | 7 | named after the dialog resource, 12 of 12, proven |
| `EditRectsDlgProc(HWND, unsigned int, unsigned int, long)` | `int Edit_RectsDlg(HWND, unsigned int, unsigned int, long)` | 0.10% | 7 | named after the dialog resource, 12 of 12, proven |
| `WarpDialogProc(HWND, unsigned int, unsigned int, long)` | `int Debug_PositionDlg(HWND, unsigned int, unsigned int, long)` | 0.07% | 1332 | named after the dialog resource, 12 of 12, proven |
| `JumpLevelDialogProc(HWND, unsigned int, unsigned int, long)` | `int Debug_JumpLevelDlg(HWND, unsigned int, unsigned int, long)` | 0.10% | 1332 | named after the dialog resource, 12 of 12, proven |
| `SetSkillLevelDialogProc(HWND, unsigned int, unsigned int, long)` | `int Debug_SkillDlg(HWND, unsigned int, unsigned int, long)` | 0.10% | 1332 | named after the dialog resource, 12 of 12, proven |
| `PsycheDialogProc(HWND, unsigned int, unsigned int, long)` | `int PsycheDlg(HWND, unsigned int, unsigned int, long)` | 0.22% | 7 | named after the dialog resource, 12 of 12, proven |
| `DebugGruntTypeDialogProc(HWND, unsigned int, unsigned int, long)` | `int Debug_GruntTypeDlg(HWND, unsigned int, unsigned int, long)` | 0.12% | 1332 | named after the dialog resource, 12 of 12, proven |
| `GruntzLoadGameDlgProc(HWND, unsigned int, unsigned int, long)` | `int SaveMgr_LoadDlg(HWND, unsigned int, unsigned int, long)` | 0.12% | 21638 | 6 of 6, one pattern, proven |
| `NetSetupDlgProc(HWND, unsigned int, unsigned int, long)` | `int Multi_ServiceDlg(HWND, unsigned int, unsigned int, long)` | 0.29% | 7 | named after the dialog resource, 12 of 12, proven |
| `MultiJoinDlgProc(HWND, unsigned int, unsigned int, long)` | `int Multi_JoinDlg(HWND, unsigned int, unsigned int, long)` | 0.12% | 7 | named after the dialog resource, 12 of 12, proven |
| `RefreshSessionSelection(HWND, HWND)` | `void Multi_UpdateSelection(HWND, HWND)` | 0.12% | 198 | the prefix of its neighbours, likely |
| `SaveGameDialogProc(HWND, unsigned int, unsigned int, long)` | `int SaveMgr_SaveDlg(HWND, unsigned int, unsigned int, long)` | 0.24% | 21638 | 6 of 6, one pattern, proven |
| `LevelPreviewDlgProc(HWND, unsigned int, unsigned int, long)` | `int SaveMgr_InfoDlg(HWND, unsigned int, unsigned int, long)` | 0.20% | 21638 | 6 of 6, one pattern, proven |
| `DeleteSaveDialogProc(HWND, unsigned int, unsigned int, long)` | `int SaveMgr_DeleteDlg(HWND, unsigned int, unsigned int, long)` | 0.10% | 21638 | 6 of 6, one pattern, proven |
| `OverwriteSaveDialogProc(HWND, unsigned int, unsigned int, long)` | `int SaveMgr_OverwriteDlg(HWND, unsigned int, unsigned int, long)` | 0.07% | 21638 | 6 of 6, one pattern, proven |
| `OkCancelDialogProc(HWND, unsigned int, unsigned int, long)` | `int SaveMgr_MsgDlg(HWND, unsigned int, unsigned int, long)` | 0.12% | 21638 | 6 of 6, one pattern, proven |

## Already right

157 names that no list mentions fit their slots as they stand (two are expected by
chance), so they are settled and need no rename.

| class | functions |
| :-- | :-- |
| templates | `Serialize`, the constructor |
| templates | an operator, the constructor |
| templates | an operator |
| templates | the destructor |
| `CActionArea` | `Init` |
| `CAmbientPosSound` | `Update` |
| `CAmbientSound` | `Update` |
| `CAttract` | `OnPaint` |
| `CBattlezDlg` | `GetMessageMap`, the constructor |
| `CBattlezDlgColors` | `GetMessageMap`, the constructor |
| `CBattlezDlgCustom` | `GetMessageMap`, the constructor |
| `CBootyState` | `OnPaint` |
| `CButeMgr` | `Parse`, the destructor |
| `CCheckpointDlg` | the constructor, `GetMessageMap` |
| `CCheckpointTrigger` | `Set`, `Unset` |
| `CCheckpointTriggerSwitchLogic` | the constructor |
| `CCoveredPowerupLogic` | the constructor |
| `CDirectInputMgr` | the destructor |
| `CDroppedObject` | `Dropping` |
| `CFecMgr` | the constructor, the destructor |
| `CFlyingWarpStone` | the constructor |
| `CGameWnd` | `OnMouseMove`, `OnRButtonUp`, `OnRButtonDown`, `OnLButtonUp` |
| `CGiantRockLogic` | the constructor |
| `CGrunt` | `AttackGrunt` |
| `CGruntHealthSprite` | the constructor |
| `CGruntPuddle` | `Wait`, `Idle` |
| `CGruntStartingPoint` | `Idle` |
| `CGruntzApp` | the constructor |
| `CGruntzCommand` | `Init`, `Term` |
| `CGruntzMapMgr` | the destructor |
| `CGruntzMgr` | `ToggleColorDepth`, the constructor |
| `CGruntzMultiCommand` | `Init`, `Free`, `Term` |
| `CGruntzSingleCommand` | `Term`, `Init`, `Free` |
| `CGruntzWnd` | `OnMouseMove`, `OnRButtonDown`, `OnRButtonUp`, `OnPaint`, the constructor, `OnLButtonUp`, `OnActivateApp`, `OnClose` |
| `CMapMgr` | the destructor, the constructor |
| `CMenuState` | `OnPaint`, `OnMouseMove` |
| `CMidiMgr` | the destructor |
| `CMovingLogic` | the constructor |
| `CMultiBootyState` | `OnPaint` |
| `CMultiHelpDlg` | `GetMessageMap`, the constructor |
| `CMultiStartDlg` | `UpdatePlayers`, `DestroyWindow`, `OnSelchangeNetlist`, `UpdateMapControls`, `GetLocalSlot`, the constructor, `GetColourButton`, `GetMessageMap`, `UpdateButtonColours`, `AddChatMessage`, `OnTimer`, `UpdateNetControls`, `InitMapControls`, `InitNetControls` |
| `CPathHazard` | the constructor |
| `CPlay` | the constructor |
| `CProjectile` | the constructor |
| `CPtrList` | an operator |
| `CRandomAmbientSound` | `Update` |
| `CRegMgr` | the destructor |
| `CSBI_RectOnly` | the constructor |
| `CSecretLevelTrigger` | `Idle`, the constructor |
| `CSecretTeleporterTrigger` | `Idle` |
| `CSmackMgr` | the destructor |
| `CState` | `OnPaint`, the constructor, `OnMouseMove` |
| `CStatusBarItem` | the constructor |
| `CTeleporter` | `SetColor`, `Open`, `SetOpen`, `Idle` |
| `CTileExclusiveTriggerSwitchLogic` | the constructor |
| `CTileMultiTriggerSwitchLogic` | the constructor |
| `CTileSecretTriggerLogic` | the constructor |
| `CTileSecretTriggerSwitchLogic` | the constructor |
| `CTileTimeTriggerLogic` | the constructor |
| `CTileTimeTriggerSwitchLogic` | the constructor |
| `CTileTrigger` | the constructor |
| `CTileTriggerLogic` | the constructor |
| `CTileTriggerSwitchLogic` | the constructor |
| `CTileTriggerTransition` | `Init` |
| `CUserLogic` | the constructor |
| `CVoiceTrigger` | the constructor |
| `CWapX` | the destructor |
| `CWarlord` | `Moving`, `SetMoving`, `SetIdle`, `Death`, `BattleCry`, `SetBattleCry`, `Panic`, `Idle`, `Joy` |
| `CWormhole` | `Idle` |
| `_zdvec` | `get` |
| `zErrHandling` | `handle_inl` |
| `zPTree` | `clear` |
| free functions | `Multi_PauseDlg`, `Multi_PauseDlg_Init`, `Multi_MenuDlg_UpdateButtons`, `Multi_OptionzDlg_UpdateButtons`, `OutputHeapReturnValue`, `DissectTime`, `HeapStats`, `Multi_MenuDlg`, `Multi_DropInDlg`, `Multi_DropPlayerDlg_UpdateButtons`, `GetProcessModule`, `Sparam_Add`, `Multi_SyncDlg_UpdateButtons`, `Multi_Dlg_OnTimer`, `Multi_OptionzDlg_Init`, `Multi_OptionzDlg`, `Multi_Dlg_OnSend`, `Multi_MenuDlg_Init`, `ExistProcess`, `Sparam_Get`, `Multi_DropInDlg_UpdateButtons`, `CheckHeap`, `Multi_SyncDlg`, `Multi_DropPlayerDlg`, `Multi_DropPlayerDlg_Init`, `Multi_SyncDlg_Init`, `Multi_DropInDlg_Init`, `Multi_PauseDlg_UpdateButtons` |

## Rows of the earlier lists, tested again

The slots of the single-slot rows of
[the second list](jump-table-names-game.md) are a third narrower on average
than when it was written. Two of its 55 likely rows and six of its 26 leads no
longer fit, and one row marked proven is out of order. At that rate about one
in ten of the remaining likely rows is wrong, and half of the remaining leads:
the grades there stand.

Drop these rows:

| ours | refuted |
| :-- | :-- |
| `ResetWidgets` | `CGruntzStatusBar::ClearItemList`; it is `RemoveAllItems(int)` |
| `StartLevelPlay` | `CPlay::StartGame` |
| `CollectLevelWarpStone` | `CGruntMgr::GetWarpStoneLetter` |
| `FindAtPixel` | `CGruntMgr::GetGruntInTile` |
| `BeginLevelFinish` | `CGruntMgr::DoVictory` |
| `ReadMenuOptionsDialog` | `ReadMenuOptionsDialog` |
| `OnMusicMuteEnd` | `CGruntzMgr::OnMidiMute` |
| `AllPeerWindowsReached` | `CMultiMgr::ArePeerWindowsReached` |
| `ResetPlayerSlot` | `CGruntzMgr::RemovePlayer(int)` |

## How sure the lists are

The guess lists of 258 functions were put on each other's slots. Counting only
names a model of Monolith's method names finds ordinary, 104 functions had a
hit in their own slot and 51 in a wrong one; for the most ordinary names 60
and 18. A single hit is therefore right about half the time before its meaning
is looked at, and no row here is marked `proven` for a single hit alone.

The names marked proven here and in the three other lists, the names of ours
that fit and the names RTTI and the toolchain prove are 1,877 names in one
ascending order, with one exception (`RemovePlayer(int)`, above).

## Not found

What was tried, so that nobody repeats it. Word lists: the words of 222,000
identifiers of Monolith's sources, of MFC, of the level editor's help, of the
attributes file and an English dictionary, 110,000 together; 1,581 of them
appear in class names.

| what | tried |
| :-- | :-- |
| `CGruntDirectionData` | 6.3 million million names of up to four class words on constructor, destructor, `Save`, `Load`; 400 thousand million with one or two words of the whole list; structure names in capitals, with `tag`, `_`, `C` and none. Eleven fit by chance and none makes sense, so one of the four functions is not what we take it for |
| `CGruntPaletteTable`, `CGruntPalette` | 40 million names with `Term`, `Init` and eleven words for `Clear` |
| `CMenuTree` | 110 million names on the destructor and 18 forms of `InitializeMembers`. `BuildMainMenu(CMenuPageMgr*, int)` fits its slot, the destructor of that class does not |
| `CAniPlayer` | 2,200 million names behind `CSBI_`, public and protected, virtual and not, on `Init`, `Update`, `Draw` and `Archive` |
| `CImageSet`, `CGameLevel`, `CLevelPlane`, `CGameInfo` | the first on its three functions with 2.5 million names; the others have no function whose own name is known |
| `SaveSlot` | 2.5 million names as `class` and as `struct` in nine spellings, 41 million in capitals, on eight functions with four to seventeen names each |
| `BrickzNode`, `GruntRec` | the same way on seven and five functions |
| `Coord` | `CPoint` and `POINT` both give sensible names on single slots (`CPoint CCompConAI::GetRandomWaypoint(CGrunt*, int)`); five functions of `CGrunt`, `CUserLogic` and `CLevelPlane` with up to 20,000 names each decide nothing |
| `StepBehavior(char*)`, `FinalizeStep(char*)` | 130 thousand million names of three words on the three slots of the second, and 1,400 million of four words about states, logics and frames on both |
| `EncodePacket`, `DecodePacket` | 8.7 million names with 18 signatures, 6,000 with 224 |
| the message senders of `CMulti` without a player | 40,000 names with up to 54 signatures; no wording fits three of the five |
| the functions of the dialogs beside their procedures | `SaveMgr_SaveDlg_...`, `Mgr_AdvancedDlg_...` and four more prefixes with 580,000 endings; `Multi_PauseDlg_Init` has no sister outside `CMulti` |
| `BuildSmall` of the two switch logics | 620,000 names and signatures on both |
