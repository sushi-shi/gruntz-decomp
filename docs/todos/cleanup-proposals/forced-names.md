# forced-names: names and signatures from retail's jump table and `.bss` order

A name is adopted when it fits its narrow slot, agrees with what the code does
with its parameters, and reads as the other names of the game do. The names were
guessed function by function in order of plausibility, not taken from a
generator. All of them are `inferred` unless the clue says more than the slot.

**How many are wrong.** Expect some 10 to 25 of the 98 function names to be
wrong. Two measures say so. The same lists were put on 40 foreign slots each: of
the hits that come as early in their list as the ones taken here, one in five to
one in ten is there by chance. And the order inside the buckets (`gruntz verify
thunk-order --pairs`) went against seven of the 105 names tried, which are taken
back; it finds only about one wrong name in five (86 of 400 random names that
fit). None of the 98 is proven. In the review lists each is `inferred`, with its
slot and its clue. Take a second fact over the slot wherever one turns up.

## Adopted: functions

`slot` is the percentage of names that fit by chance.

| rva | was | now | type | slot | clue |
| :-- | :-- | :-- | :-- | --: | :-- |
| 0x008b50 | `CUserLogic::StepBehavior` | `CUserLogic::PreprocessState` | `UAEXPAD@Z` | 0.20 | pair with PostprocessState; five slots of three classes at once; the state functions are called between them |
| 0x008b90 | `CUserLogic::FinalizeStep` | `CUserLogic::PostprocessState` | `UAEXPAD@Z` | 0.07 | see PreprocessState |
| 0x0097f0 | `CActionOptions::Deactivate` | `CActionOptions::TurnOff` | `QAEXXZ` | 0.05 | beside ActionOptionsOff; closes the menu |
| 0x00a000 | `CPlane::WorldToViewport` | `CPlane::WorldToLocal` | `QAEXPAJ0@Z` | 0.29 | turns a point of the level into one of the plane |
| 0x013610 | `SerializeSyncMarker` | `Archive_Assert` | `YAHPAVCArchiver@@HPBDH@Z` | 0.27 | prefix of the file, as Archive_Save and Archive_Load; its last two parameters are a file and a line |
| 0x013c70 | `CMovingLogic::FinalizeStep` | `CMovingLogic::PostprocessState` | `UAEXPAD@Z` | 0.05 | see PreprocessState |
| 0x01f9b0 | `StartUpPrompt` | `CD_VerifyGame` | `YAHPAUHWND__@@@Z` | 0.10 | beside CD_ExistGame, which it asks |
| 0x020ef0 | `CChatMgr::GetInputText` | `CChatMgr::GetCurInput` | `QAE?AVCString@@XZ` | 0.07 | returns the line being typed |
| 0x022e60 | `CCheatMgr::LoadCheatConfig` | `CCheatMgr::AddButeCheatz` | `QAEXXZ` | 0.10 | reads the cheats from the attributes file |
| 0x030990 | `CCompConAI::TryResurrectGruntAt` | `CCompConAI::ResurrectGrunt` | `QAEHHH@Z` | 0.15 | puts a grunt back on a tile |
| 0x0343f0 | `CGrunt::RecycleCoords` | `CGrunt::DeletePathList` | `QAEXXZ` | 0.15 | the only hit of 504; empties the list of path points |
| 0x034460 | `CCompConAI::CanIssueAiOrders` | `CCompConAI::IsGruntIdle` | `QAEHPAVCGrunt@@@Z` | 0.15 | returns whether the grunt stands idle |
| 0x0350d0 | `CCompConAI::RouteToNearestGooPuddle` | `CCompConAI::UpdateGooberGrunt` | `QAEHPAVCGrunt@@@Z` | 0.12 | family Update<Tool>Grunt(CGrunt*) of CCompConAI |
| 0x038340 | `CControlMgr::ConfigureGameplayKeys` | `CControlMgr::SetDefaultKeys` | `QAEXXZ` | 0.07 | resets the key table |
| 0x039d00 | `CCreditsState::FlashColor` | `CCreditsState::GetCurrentColor` | `AAEKXZ` | 0.34 | UpdateCredits draws with the colour it returns |
| 0x039dc0 | `CCreditsState::LoadCreditzAssets` | `CCreditsState::ToggleCheat` | `QAEXXZ` | 0.17 | turns the flashing credits on and off |
| 0x03ad90 | `RunCustomWorldDialog` | `Custom_GetWorldFile` | `YA?AVCString@@PAUHWND__@@PAV1@@Z` | 0.07 | prefix of the two dialog procedures of its file |
| 0x03b470 | `WwdFile::ValidateMainBlock` | `Custom_GetWorldLevel` | `YAHVCString@@@Z` | 0.05 | same prefix; takes the file name and returns the level number, so it is no member of a file class |
| 0x04c170 | `CGrunt::StepGruntMovement` | `CGrunt::SetCurrentDestination` | `QAEHXZ` | 0.07 | family Set<X>Destination, four functions of CGrunt and two of the hazards |
| 0x050ca0 | `CGrunt::ApplyPickupAndClearPending` | `CGrunt::AcquireTool` | `QAEHH@Z` | 0.10 | family Acquire: tool, toy, item; sets the tool it is given |
| 0x050ce0 | `CGrunt::SetCarriedToy` | `CGrunt::AcquireToy` | `QAEHH@Z` | 0.22 | see AcquireTool |
| 0x051c00 | `CGrunt::StepToyMovement` | `CGrunt::SetRandomDestination` | `QAEHXZ` | 0.10 | see SetCurrentDestination; takes a random tile |
| 0x052c70 | `CGrunt::StepBombRun` | `CGrunt::SetBombDestination` | `QAEHXZ` | 0.12 | see SetCurrentDestination; the bomb run |
| 0x057100 | `CGrunt::CastSpell` | `CGrunt::CastRandomSpell` | `QAEHH@Z` | 0.07 | picks the spell at random |
| 0x057b70 | `CGrunt::EnsureVehicleLoopSound` | `CGrunt::StartLoopingToySound` | `IAEXPBD@Z` | 0.10 | two pairs Start/StopLooping<X>Sound, all four protected |
| 0x057c10 | `CGrunt::StopVehicleLoopSound` | `CGrunt::StopLoopingToySound` | `IAEXXZ` | 0.15 | see StartLoopingToySound |
| 0x057c40 | `CGrunt::EnsurePowerupLoopSound` | `CGrunt::StartLoopingPowerupSound` | `IAEXPBD@Z` | 0.15 | see StartLoopingToySound |
| 0x057ce0 | `CGrunt::StopPowerupLoopSound` | `CGrunt::StopLoopingPowerupSound` | `IAEXXZ` | 0.10 | see StartLoopingToySound |
| 0x057d80 | `CGrunt::StopLoopSounds` | `CGrunt::StopAllLoopingSounds` | `QAEXXZ` | 0.10 | stops both loops |
| 0x0588f0 | `CGrunt::PlaySelectionVoice` | `CGrunt::OnClicked` | `QAEXH@Z` | 0.07 | plays the voice of a grunt that is clicked |
| 0x0597a0 | `CGrunt::ApplyCombatHitEffects` | `CGrunt::OnStruck` | `QAEHHHHHHHHH@Z` | 0.10 | eight ints; the struck pose and the blow are its parameters |
| 0x05b570 | `CGrunt::BeginAttack` | `CGrunt::ThrowProjectile` | `QAEHHH@Z` | 0.12 | throws the object of the tool at a tile |
| 0x05d210 | `CGrunt::StepBehavior` | `CGrunt::PreprocessState` | `UAEXPAD@Z` | 0.22 | see PreprocessState |
| 0x05ecd0 | `CGrunt::FinalizeStep` | `CGrunt::PostprocessState` | `UAEXPAD@Z` | 0.12 | see PreprocessState |
| 0x062110 | `CGrunt::StartToyUseAnimation` | `CGrunt::SetUsingToy` | `QAEHHH@Z` | 0.10 | Set<X> starts the state <X>: UsingToy |
| 0x065e80 | `CGrunt::BeginPickupAnimation` | `CGrunt::SetAcquireItem` | `QAEHHHHKH@Z` | 0.07 | Set<X> starts the state <X>, as SetUsingToy and SetExit |
| 0x067850 | `CGrunt::UpdatePickupAnimation` | `CGrunt::AcquireItem` | `QAEHXZ` | 0.12 | the state function of SetAcquireItem |
| 0x078520 | `CGruntMgr::EnqueueSelectedMove` | `CGruntMgr::MoveSelectedGruntzToLocation` | `QAEXHHH@Z` | 0.10 | orders the selected gruntz to a tile |
| 0x078a30 | `CGruntMgr::CloseActionOptionsMenu` | `CGruntMgr::ActionOptionsOff` | `QAEXXZ` | 0.17 | closes the action options menu |
| 0x07b930 | `CGruntMgr::ApplyGruntAreaEffect` | `CGruntMgr::AffectGruntzInRadius` | `QAEHHHHHH@Z` | 0.12 | walks the gruntz within a radius and gives each the effect |
| 0x07d140 | `CGruntMgr::StartPlayerVictorySequence` | `CGruntMgr::ExitGruntz` | `QAEHH@Z` | 0.10 | calls SetExit on every grunt of a player |
| 0x07d330 | `CGruntMgr::StopLoopSounds` | `CGruntMgr::RestartLoopingSounds` | `QAEXXZ` | 0.02 | goes over the looping sounds of the gruntz and the objects |
| 0x082250 | `CMapMgr::LineIsClear` | `CGruntzMapMgr::IsDirectPath` | `QAEHHHHH@Z` | 0.10 | asks whether a straight line of cells is free; fits only as a member of the derived map class |
| 0x08c6b0 | `CState::UnusedStateAction` | `CState::UpdateMenu` | `UAEHXZ` | 0.05 | virtual of every state, called where the menu is stepped |
| 0x08f320 | `CGruntzMgr::RejectWorldFileCommand` | `CGruntzMgr::DoExternalWorld` | `QAEHXZ` | 0.10 | beside GetExternalWorld |
| 0x08f9f0 | `CGruntzMgr::ShowToggleMessage` | `CGruntzMgr::AddChatStateText` | `QAEHPADH@Z` | 0.07 | prints '%s is ON' to the chat |
| 0x0901d0 | `CGruntzMgr::IsMoviePathValid` | `CGruntzMgr::ExistFecMoviez` | `QAEHXZ` | 0.02 | asks for Gruntz.FEC; ExistMoviezRez fits as well |
| 0x0903f0 | `CGruntzMgr::RunMfcDialog` | `CGruntzMgr::DoDialogMFC` | `QAEHPAVCDialog@@H@Z` | 0.07 | runs an MFC dialog |
| 0x090a50 | `CGruntzMgr::ClearStateStack` | `CGruntzMgr::TermPrevStates` | `QAEXXZ` | 0.10 | terminates the states below the current one |
| 0x0919d0 | `CGruntzMgr::SetSoundVolume` | `CGruntzMgr::SetMasterSoundVolume` | `QAEXH@Z` | 0.10 | pair with SetMasterVoiceVolume; CAmbientSoundMgr has SetMasterVolume |
| 0x091a10 | `CGruntzMgr::SetVoiceVolume` | `CGruntzMgr::SetMasterVoiceVolume` | `QAEXH@Z` | 0.10 | see SetMasterSoundVolume |
| 0x0920b0 | `CGruntzMgr::UpdateGameplayInput` | `CGruntzMgr::UpdatePlayerControls` | `QAEHXZ` | 0.12 | what both UpdateUserInput call |
| 0x092e30 | `CGruntzMgr::CountActivePlayers` | `CGruntzMgr::GetNumPlayersPlaying` | `QAEHH@Z` | 0.10 | counts the players that play |
| 0x0a3a20 | `CMiniMap::DrawBorderRaw` | `CMiniMap::DrawRect` | `AAEXPAUtagRECT@@PAEG@Z` | 0.05 | draws a rectangle into a buffer of bytes |
| 0x0b3160 | `CKitchenSlime::StartNextTile` | `CKitchenSlime::SetNextDestination` | `QAEHXZ` | 0.07 | see SetCurrentDestination |
| 0x0b47e0 | `CPathHazard::StartWaypointMovement` | `CPathHazard::SetNextDestination` | `UAEHXZ` | 0.20 | the same virtual name in CPathHazard |
| 0x0b6310 | `CMulti::UnloadLevel` | `CMulti::TermLevel` | `EAEXXZ` | 0.12 | CPlay and CMulti together, public there and private here |
| 0x0b9180 | `CMulti::ArePlayersReady` | `CMulti::CheckForSessionStart` | `QAEHPAVCSession@@PAVCPlayer@@@Z` | 0.05 | polls the session until it starts |
| 0x0bb120 | `CMulti::AnnounceOptionsClosed` | `CMulti::SendExitOptionz` | `QAEHXZ` | 0.12 | the message says that the options are closed |
| 0x0bca50 | `CMulti::WaitForGameSettings` | `CMulti::GetGameSettingsFromHost` | `QAEHXZ` | 0.10 | waits for the host's settings |
| 0x0bd3c0 | `CMulti::UpdateGameplayInput` | `CMulti::UpdateUserInput` | `EAEXXZ` | 0.10 | CPlay and CMulti together, protected there and private here |
| 0x0c50f0 | `CMultiStartDlg::CommitReadySelection` | `CMultiStartDlg::HandleChangeReady` | `QAEXH@Z` | 0.10 | the player changes the ready box |
| 0x0c9cc0 | `CPlay::UpdateLogic` | `CPlay::UpdateLogic` | `UAEHXZ` | 0.24 | our name stays; the row was there because CheckExit contradicted it |
| 0x0cb400 | `CPlay::UnloadLevel` | `CPlay::TermLevel` | `UAEXXZ` | 0.12 | see CMulti::TermLevel |
| 0x0cfbb0 | `CPlay::UpdateGameplayInput` | `CPlay::UpdateUserInput` | `MAEXXZ` | 0.02 | see CMulti::UpdateUserInput |
| 0x0cfef0 | `CPlay::DrawStateMessage` | `CPlay::ShowPauseScreen` | `UAEHXZ` | 0.17 | draws the words of the pause |
| 0x0d0920 | `CPlay::LoadCursorAnimation` | `CPlay::SetCursorImages` | `IAEHPBDHHKH@Z` | 0.12 | protected, as the loaders beside it; loads the images of a cursor |
| 0x0d1ac0 | `CPlay::UpdateCursorSnap` | `CPlay::ShowCursorSnapSprite` | `QAEXXZ` | 0.20 | its sprite is a CCursorSnapSprite |
| 0x0d53d0 | `CPlay::BuildRockAndCoveredPowerupLogics` | `CPlay::LoadTriggers` | `QAEHXZ` | 0.10 | makes the triggers of a level |
| 0x0d5f00 | `CPlay::SetCameraPosition` | `CPlay::SetViewCenter` | `QAEHHH@Z` | 0.07 | centres the view |
| 0x0d60b0 | `CPlay::StartLevelPlay` | `CPlay::StartGame` | `IAEHXZ` | 0.10 | protected, as the loaders beside it |
| 0x0daa60 | `CPlayerSlot::ClearRoundState` | `CPlayerSlot::ActivatePlayer` | `IAEHXZ` | 0.10 | protected; gives the slot its start values |
| 0x0e81e0 | `CSBI_MenuItem::ResolveFrame` | `CSBI_MenuItem::SetImage` | `QAEHPBDH@Z` | 0.54 | finds the image of the item |
| 0x0e84f0 | `CSBI_MenuItem::ClearHighlight` | `CSBI_MenuItem::Unhighlight` | `QAEHXZ` | 0.15 | UnhighlightAllMenuItems calls it on every button |
| 0x0ea0f0 | `CSBI_StatzTabArrow::SetUnsampledDirection` | `CSBI_StatzTabArrow::SetIn` | `QAEXHH@Z` | 0.12 | the words of CSBI_ImageSetAni, which has SetIn and SetOut |
| 0x0ea170 | `CSBI_StatzTabArrow::SetSampledDirection` | `CSBI_StatzTabArrow::SetOut` | `QAEXHH@Z` | 0.12 | see SetIn |
| 0x0fc9c0 | `CStatsMgr::Init` | `CStatsMgr::Init` | `QAEHPAUSTATS@@@Z` | 0.10 | the type in capitals, as PATHNODE |
| 0x0fd2e0 | `CStatsMgr::SumElapsedTimeForCurrentArea` | `CStatsMgr::GetCompletionTimeArea` | `QAEHXZ` | 0.24 | the completion times of an area added up |
| 0x1005b0 | `CStatusBarItem::RequestRedraw` | `CStatusBarItem::RedrawItem` | `UAEXXZ` | 0.15 | marks the item for drawing |
| 0x101420 | `CGruntzStatusBar::ClearButtonHighlights` | `CGruntzStatusBar::UnhighlightAllMenuItems` | `QAEHH@Z` | 0.07 | takes the highlight off every item |
| 0x1057d0 | `CGruntzStatusBar::SetWellLevel` | `CGruntzStatusBar::ForceWellGooLevel` | `QAEXH@Z` | 0.17 | beside the proven SetWellGooLevel; sets the level and its target at once |
| 0x115810 | `InitializeFonts` | `Tools_Init` | `YAHXZ` | 0.20 | pair with Tools_Term; prefix of the file |
| 0x1158f0 | `FreeFontsMemory` | `Tools_Term` | `YAHXZ` | 0.05 | see Tools_Init |
| 0x116ee0 | `CTriggerMgr::FindSwitchLogic` | `CTriggerMgr::GetTriggerSwitchFromID` | `QAEPAVCTileTriggerSwitchLogic@@HH@Z` | 0.10 | three getters by the ID of a tile |
| 0x116f20 | `CTriggerMgr::FindLogic` | `CTriggerMgr::GetTriggerFromID` | `QAEPAVCTileTriggerLogic@@HH@Z` | 0.07 | see GetTriggerSwitchFromID |
| 0x1171d0 | `CTriggerMgr::FindBrickStackByCellKey` | `CTriggerMgr::GetBrickzFromID` | `QAEPAVCBrickzLogic@@H@Z` | 0.27 | see GetTriggerSwitchFromID |
| 0x118040 | `CGameInfo::SetNames` | `CUser::Init` | `QAEHPBD0K@Z` | 0.10 | class CUser: four members fit, and the file stands between TriggerMgr and Utils |
| 0x1181a0 | `CGameInfo::ClearTime` | `CUser::Reset` | `QAEXXZ` | 0.24 | see CUser::Init |
| 0x1182f0 | `CGameInfo::HasSupportedVersion` | `CUser::Validate` | `QAEHXZ` | 0.07 | see CUser::Init |
| 0x1192a0 | `TerminateString` | `TruncString` | `YAXPADH@Z` | 0.05 | cuts a string at a length |
| 0x1192d0 | `BlockScreenSaver` | `PreventScreenSaver` | `YAHPAUHWND__@@IIJ@Z` | 0.07 | keeps the screen saver off |
| 0x11c730 | `CVoiceMgr::StopVoice` | `CVoiceMgr::StopGruntTalking` | `QAEXH@Z` | 0.05 | its counterpart is the line a grunt speaks |

Seven more names are taken without a row of their own going away.
`CGruntMgr::CheckExitLevel(int, int, const RECT*)` (was `CheckExit`) fits, and it
frees the row of `CPlay::UpdateLogic`, which the old name contradicted. `GetPos`,
`GetCurLocation`, `GetNextTile`, `GetFinalDestination` and `SetFinalDestination`
fit with `CPoint` or `POINT` for `Coord`, and `CMapMgr::SetClipRect` with `CRect*`.

## Adopted: globals

| was | now | clue |
| :-- | :-- | :-- |
| `g_msgScratch`, `g_buteMgr`, `g_areaNames`, `g_screenShakeMinDelayMs`, `g_screenShakeMaxDelayMs` | `g_szMsg`, `g_ButeMgr`, `g_strAreaNames`, `g_nScreenShakeDelayMin`, `g_nScreenShakeDelayMax` | the five stand in this order inside one window: 4 chances in 100,000, some 100 combinations tried |
| `g_screenShakeAmplitudeX`, `...Y` | `g_nScreenShakeXMax`, `g_nScreenShakeYMax` | both fit, 0.13% for the pair; the form of the delays |
| four `g_debugGruntMove...` | `RECT g_rcGMove` | 2.0%; the dialog's group is `Move Rect`; the storage is aligned to 8, as one aggregate is and four ints are not |

## What helped

- **The order inside a bucket.** Names of one bucket stand in the reverse of the
  order in which the linker met them. So wherever a jump follows one the linker
  met earlier, the bucket has grown between the two, whatever the names are, and
  the jumps between two names say how far apart their buckets are at least.
  `--candidates` does not look at it. It contradicts seven names that fitted
  their slots; they are under the leads below. Of the 98 names that stay, two are
  in a pair that stands the wrong way round, and the other name of the pair is
  wrong: `CGruntPaletteTable::Init` (against six names) and
  `CMultiStartDlg::HandleTypeSelchange` (against three).
- **An override can have another access than its base.** `CMulti` overrides
  `TermLevel` and `UpdateUserInput` of `CPlay` as private. Trying each class with
  its own access solved pairs that 1,700 million names had not.
- **No parameter of a game function has an enum type.** 0 of the names with a
  `W4...` fit; with `int` they do. `GZ_ENUM_PARAM(Domain, i32)` says it, but the
  enum-domains gate refuses it for a domain stored in a byte (`PickupType`),
  since it takes a parameter for a field. Those are plain `i32` here.
- **The link order is alphabetical**, so a class has a range for its name.
- **The other six builds do not add a bound.** All are incremental links with a
  jump table of nearly the same size and the same hash.

## Not adopted

### `Coord` is `CPoint`

0 of 16 functions with a `UCoord@@` in their name fit; with MFC's `CPoint` (or
`POINT`) they do, and `Coord::Set(int, int)` is the constructor `CPoint(int,
int)`. The branch `lane/forced-names-cpoint` has the whole tree converted; it
compiles. It settles 0x75a10, 0x30f20, 0x759e0 and 0x31c70 by itself and, with
work on the bodies, 0x29a50 `CPoint CGrunt::GetPos()`, 0x56f80
`POINT CGrunt::GetNextTile()`, 0x4b370 `SetFinalDestination(POINT, int, int, int,
int)` and 0x2ab80 `CGrunt* FindClosestGrunt(CPoint, int, int)`.
Not applied because retail calls `GetPos` in functions where ours then expands
it: 0x32ce0 (85.95), 0x302c0 (94.82), 0x2edb0 (97.93), 0x31610 (94.70); 0x168340
(93.85) stores in another order. It is a job for a matching lane, on bodies.

### Names the order contradicts

Each fits its slot and reads well, and stands on the wrong side of another name.

| rva | fits | against |
| :-- | :-- | :-- |
| 0x2c0a0 `CCompConAI::QueueForTool` | `int SetMode(CGrunt*, int)` | the constructor of `zDArray` at 0x8710 |
| 0xe8480 `CSBI_MenuItem::ClearMatchingState` | `int UnsetState(int)` | `CEyeCandyAni::BuildStateMap` |
| 0xd6fa0 `CPlay::EnterMode` | `private: int ReEnterPlay(int)` | `CGruntzStatusBar::Archive` |
| 0xbd030 `CMulti::GetMaxAckLatency` | `private: unsigned long GetPlayerLagTime()` | `CGrunt::ShowToyTimeSprite`, which is proven |
| 0x1181d0 `CUser::UpdateBestScore` | `int AddScore(int, int, int)` | four names, one of them from RTTI |
| 0xd9240 `CPlay::SetDefeatCountdown` | `int StartWarning(int, int)` | `CCommandMgr::ProcessAllCommands(int)`, itself inferred: one of the two is wrong |
| 0xdb2f0 `CPlayerSlot::Deactivate` | `int DeactivateCompCon()` | `CGruntzMgr::IsCustomBattlezLevel(CString)`, itself inferred: one of the two is wrong |

### Single functions

| rva | fits | why not |
| :-- | :-- | :-- |
| 0x2b340 `CMapMgr::SetClipRect` | `(CRect*)` for `(const RECT*)` | 0x2e3a0 then calls the constructor of `CRect` that retail expands (99.95 to 97.00) |
| 0xe56b0 `CSaveMgr::SetCampaignComplete` | `private: void SetGamePerfect()` | `CGruntzMgr::OnCommand` calls it; possible with a friend |
| 0xbac90 `CMulti::DeactivatePlayer` | `RemoveCompCon` | it runs for human players as well |
| 0xda030 `ClearPlacedObjects` | `CheckAllWarpStones` | 3 in 100; but it returns the player whose placed warpstones are all in, so our name is wrong |
| 0xcf770 `CPlay::DrawDebugStats` | `UpdateDebugStats` | 3 in 100 |
| 0x106820 `FinishResourcePlacement` | `private: void OnPlacedItem(int, int)` | 3 in 100 |
| 0x183f0 `OnDblclkCustomMapList` | `protected: void OnDblClkListBox()` | the message map names it after its control |
| 0xb8cf0 `CMulti`, joins the chosen session | `JoinSessionFromDlg` | no better than five others |
| 0x57db0 `CGrunt::FindDetour`, 0x5b6f0 `TryAttackRememberedTarget` | `FindAltPath`, `AutoAttack` | read well, but came late in their lists: 5 in 100 or more |

### Globals

Fit, but in wide windows and without a second fact: `g_nTileDeath` for
`g_areaPitDeath` (23%), `g_fp` for `g_logFile` (5%), `g_nAttractScreens` for
`g_attractStateCount` (2.3%, the 46th of its list), `g_sDropIn` (7%),
`s_szError` (29%), `s_bColorFree` (29%),
`g_nLastColours` for `g_lastColours` (7%; `g_nLastDiffs` does not stay in its
window beside it). `g_coordPool` and `g_cfgWord` have
windows of 2%; 435 and 264 names give nothing that reads well.

## What is left and what it would take

Rows of `config/exact/link-marks.tsv`, before and after this pass: 472 and 382
`thunk`, 125 and 115 `bss`, 156 and 157 `order`, 3 and 3 `mention`.

| group | rows | what would settle it |
| :-- | --: | :-- |
| members with plain types | 230 | the method's name; 37 of `CMulti`, 28 of `CGruntzMgr`, 28 of `CPlay`, 32 of `CCompConAI` in all groups together |
| free functions | 44 | the prefix of the file and the name; the screen shots and text functions of `Tools.cpp` (`Tools_Init` and `Tools_Term` fit, none of the other `Tools_` names tried does) |
| one of two fits | 24 | the name of either; 0x011730 and 0x0b6580 need no name: their buckets are 4034 and above, our link has 4034 buckets and retail 4041 or 4042, so our objects mention some 22 external symbols too few |
| a parameter of an enum type | 27 | the name, with `int` for the enum |
| a parameter or result of type `Coord` | 18 | `CPoint`, above; then ten names |
| a class whose name is ours | 19 | `CGruntPaletteTable`, `CGruntPalette`, `CAniPlayer`, `CGruntDirectionData`, `CDirection`: one class name settles all of its functions |
| the record of a save slot | 15 | its type name; `Encode(X*)` and `Decode(X*)` are the two functions to test it on |
| the net frame | 5 | its type name |
| `bss`, a global's name | 48 | 10 in `SF.cpp`, 5 in `GruntzMgr.cpp`, 3 each in `Tools.cpp`, `CompConAI.cpp`, `ScreenPos.cpp` and `FileImage.cpp`; 8 are the direction letters, which only stand wrong beside a guard |
| `bss`, a guard byte | 25 | the number of declarations in front: the count of the unit, no name |
| `bss`, room behind a variable | 42 | the unused statics of the original; nothing in the image names them |

**Out of reach without the original text.** The 42 rooms: the image has the
length of the unused storage and nothing else. The guards follow from the count
in front of the unit, which a source has only with the original headers. For a
function's name the slot is one test of about one in 1,000, and any list long
enough to be sure to hold the name holds many names that fit: a name nobody can
guess early needs a second source, such as a debug build of this game, a symbol
file or a map.

## Tried without a result

Lists by hand for every function of `CMulti`, `CMultiMgr`, `CCompConAI`,
`CGruntzStatusBar`, `CPlay`, `CGruntzMgr`, `CMapMgr`, `CSaveMgr`, `Tools.cpp`,
`PlayerSlot.cpp` and the join and start dialogs, 20 to 200 names each, with each
access and with `int`, `unsigned int` and `unsigned long`; the type of the net
frame under ten names; `SaveSlot` and the palette table in pairs with class
names; the palette static of the six functions in `FileImage.cpp`, 968 names
(none puts all six in order).
