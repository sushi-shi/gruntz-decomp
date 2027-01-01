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

The rows that the tree has are gone from the tables. Those that are left fit their
narrow slots and wait for a fact outside the table. Check one with
`gruntz verify thunk-order --bounds fitting --candidates '0x08ddd0=DECORATED'`
and remove it when the source has it.

## Types and classes

| ours | retail | evidence |
| :-- | :-- | :-- |
| `struct Coord` | `class CPoint` | `Coord::Set(int, int)` returns `this`: it is the constructor `CPoint(int, int)`, the only name tried (0.22). `GetRandomWaypoint` returns it by value |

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
| 0x92e30 `CountActivePlayers` | `int GetNumPlayersPlaying(int)` | 0.12 | 0.30 | 765 |  | likely | an earlier lead |

## `CPlay`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xcfef0 `DrawStateMessage` | `virtual int ShowPauseScreen()` | 0.17 | 0.79 |  |  | likely | an earlier lead |

## `CCompConAI`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x2c0a0 `EnterDefenderMode` | `int SetMode(CGrunt*, int)` | 0.25 | 0.54 |  |  | likely | an earlier lead |
| 0x30f20 `PickAttackWaypoint` | `CPoint GetRandomWaypoint(CGrunt*, int)` | 0.05 | 0.52 | 1 |  | likely | an earlier lead, now that `Coord` is `CPoint` |

## `CState`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x8c6b0 `UnusedStateAction` | `virtual int UpdateMenu()` | 0.05 | 0.12 |  |  | likely | an earlier lead |

## `CStatsMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xfc9c0 `Init` | `int Init(STATS*)` | 0.10 | 0.10 |  |  | likely | an earlier lead |
| 0xfd2e0 `SumElapsedTimeForCurrentArea` | `int GetCompletionTimeArea()` | 0.27 | 0.79 | 2548 | 7 | likely | the first name of its list, with the `Area` of its neighbours |

## `CMapMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x2b340 `Clip` | `void SetClipRect(CRect*)` | 0.12 | 0.35 | 534 |  | likely | an earlier lead |

## `CSaveMgr`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xe56b0 `SetCampaignComplete` | `private: void SetGamePerfect()` | 0.05 | 0.40 | 744 |  | likely | an earlier lead |

## `CPlayerSlot`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xdb2f0 `Deactivate` | `int DeactivateCompCon()` | 0.05 | 1.19 |  |  | likely | an earlier lead |

## `CPoint`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0x75a10 `Coord::Set` | `CPoint::CPoint(int, int)` | 0.22 | 0.57 | 1 |  | proven | the body returns `this`: the constructor of MFC's `CPoint`, the only name tried |

## `CWapObj`

| ours | retail | narrow | wide | tries | by chance | grade | support |
| :-- | :-- | --: | --: | --: | --: | :-- | :-- |
| 0xd5da0 `IsReady` | `virtual int Init()` | 0.07 | 0.45 | 300000 |  | likely | the virtual between `IsValid` and the one that frees: `Init` and `Term` |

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
