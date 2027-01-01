# Cleanup proposals: names retail's jump table gives back, the big classes

The second list of names read from the order of retail's incremental jumps
([the jump table](../../vc5/thunk-order.md)), for the game's big classes. The
first list, for the families of overrides, is
[jump-table-names.md](jump-table-names.md); its rules hold here too.

Most members here have one slot. What makes them testable is the first
section: **the class and type names were wrong, so every member missed.** With
them right, short plain names fit slot after slot, often the first name tried.

How to read the tables:

- `chance`: how often an unrelated name fits the slot, with the names that are
  proven by RTTI or the toolchain's libraries as bounds. The names settled
  since leave most slots a third of that; a proposal fits the narrow slot too.
- `tries`: how many names and signatures were at least as plausible as this
  one when the slot was searched (ours reworded by a fixed thesaurus, then
  short hand-written lists). Tries times chance is the number of false hits to
  expect before the proposal is reached.
- `proven`: several slots, or one slot and an independent fact. `likely`: one
  slot, a fitting meaning, and tries times chance below 0.03. `lead`: one slot
  and more tries, or two names that fit equally; do not rename for it alone.

A control run put the same lists on the slots of other functions. Where tries
times chance was at most 0.01, 132 of 690 functions had a hit in their own slot
and 7 in a wrong one; at most 0.03, 200 and 26; at most 0.05, 229 and 39. So a
`likely` row is wrong about once in eight, a row without support beyond 0.03
about once in two.

Check a row with `gruntz verify thunk-order --candidates 'OURS=DECORATED'`. A
row only fits after the class and type renames it mentions. Remove a row when
the source has it.

## Types

Rename these first. Each makes many slots fit at once. They were found by
putting `Init`, `Term`, `Update`, the window handlers and the constructor or
destructor under millions of class names made from the words of the game and of
Monolith's sources; the names below are the only sensible ones left.

| ours | retail | evidence |
| :-- | :-- | :-- |
| `CAreaMgr` | `CInitLevel` | 48 of 48 slots: constructor, destructor, `InitLevel1()` to `InitLevel40()`, `Init(int)`, `IsSameArea(int)`, and `LoadObjectResources`, `LoadObjectImages`, `LoadObjectSounds`, `LoadObjectAnis` with `(CWap*, CRezDir*)` |
| `CGameWorld` | `CWap` | 16 slots: the four loaders of `CInitLevel`, `CGruntzStatusBar::Init(CWap*)`, `CGruntMgr::Init(CWap*)`, and the ten status-bar item `Init` below |
| `CRenderBuffer` | `CVirtPage` | 3 of 3: `Draw` of `CGruntzChatBox`, `CLevelTimer` and `CMiniMap`; Claw's RTTI names a `CVirtPage` and a `CPage` |
| `CGameObject` | `CDynamic` | proven before; both overloads of `CGruntMgr::AddGruntPuddle` agree |
| `RECT` passed by value | `CRect` | the ten status-bar item `Init` and `CGruntMgr::SelectGruntzInRect(CRect, int)`. `CTriggerMgr::AddBrickz` does take a `RECT` |
| `CStatusBarMgr` | `CGruntzStatusBar` | 40 members below, the destructor, and the ten `Init` that take it |
| `CTriggerMgr` | `CGruntMgr` | destructor, 25 members below, and `CGrunt::Init(CGruntMgr*, ...)` |
| `CTileTriggerContainer` | `CTriggerMgr` | destructor and 8 members |
| `CBrickStack` | `CBrickzLogic` | constructor, `SetTile(int)`, `AddBrick(int, int)`, and the manager's `RemoveBrickz(CBrickzLogic*)` and two `AddBrickz` |
| `CMinimap` | `CMiniMap` | 8 slots: `Term`, `Update(int, int)`, `Draw`, and five mouse handlers |
| `CChatBox` | `CGruntzChatBox` | `Init(CWap*, CChatMgr*)`, `Term`, `OnChar(int, long)`, `Draw`, `SetPos(int)` |
| `CNetSession` | `CMultiMgr` | destructor, `Init(CGruntzMgr*, CMulti*, CNetMgr*)`, `Term`, `Reset` |
| `CNetCmdSlot` | `CMultiPlayer` | constructor, destructor, `Init`, `Term`, `GetName` |
| `GruntzPlayer` | `CPlayerSlot` | constructor, destructor, `Init(int)`, `Term`, `GetName`; best of 658 million names |
| `CGruntzCmdMgr` | `CCommandMgr` | destructor, `Init(CGruntzMgr*)`, `Term`, `AddCommand` |
| `CSaveGame` | `CSaveMgr` | destructor, `Init(const char*)`, `Term`, `Save`, and four private members |
| `CVoiceManager` | `CVoiceMgr` | destructor, `Init(CGruntzMgr*)`, `Term`, `Reset` and five more |
| `CWorldSoundSet` | `CAmbientSoundMgr` | destructor, `Term`, `RemoveAll`, `StopAll` |
| `CGameText` | `CChatMgr` | destructor, `Term`, `RemoveAll`, `Update(unsigned long)`, `OnChar(int, long)`; the only one of 17 million names with the first four |
| `CActionOptionsMenuBar` | `CActionOptions` | constructor, `Init`, `Term`, `Draw`, and `CGruntMgr::DrawActionOptions` |
| `CWarpStoneFly` | `CFlyingWarpStone` | constructor, `Init`, `Update(unsigned long)`, `Draw`, and `CGruntzStatusBar::AddFlyingWarpStone` |
| `CInputState` | `CControlMgr` | `Init(CDirectInputMgr*, int)`, `Update`, `Reset` |
| `CMotionState` | `CMotionMgr` | constructor, destructor, `Init` with its doubles |
| `CBrickzNodePool` | `CPathList` | constructor, destructor, `Term` |
| `CBrickzCellNodePool` | `CClosedList` | constructor, destructor, `Term` |
| `CFecFile` | `CFecMgr` | constructor, destructor |
| `MidiManager`, `CMoviePlayer`, `DirectInputMgr2` | `CMidiMgr`, `CSmackMgr`, `CDirectInputMgr` | likely: one destructor each, and the pattern of every other manager |
| every enum in a signature | `int` | no fitting name of these classes spells an enum |

Facts about the design that come with them:

- `CPreviewState` keeps its name and is a state like the others: its members
  are the overrides of `CState`, 8 of 8, and public virtual.
- `CGrunt`'s handlers are named after the state they serve (`Idle`, `Moving`,
  `AttackIdle`, `Struck`), and what enters a state is `Set` and its name.
- The manager and the status bar pass input on under the handler's own name:
  `OnKeyDown(int, long)`, `OnLButtonDown(unsigned short, int, int)`.
- What opens a dialog is `Do...`: `DoSaveDialog`, `DoPauseDialog`. The curses
  are `Do...(int)` as well.
- `CCheatMgr`, `CLevelTimer`, `CRegMgr` and `CButeMgr` are right as they are.
- `CSaveMgr`'s `Clear`, `Load`, `Encode` and `Decode` are private.

## Not found

| ours | what was tried |
| :-- | :-- |
| `CFileMemBase` (140 signatures) | 38 names such as `Serialize`, `SaveLoad`, `Save` with 510,000 class names on nine slots of the 61 `SerializeDispatch`; `Save` and `Load`, `Write` and `Read` and six more pairs with 590 million class names on the three classes that have both as virtuals, by pointer and by reference. No sensible name fits a pair. With this type the 61 and some 40 `Save` and `Load` can be read |
| `CBattlezAiController` (48 members) | constructor and destructor leave 4,000 of 990 million names; none has a second sensible member |
| `CGameStats` (31) | destructor, and one pattern over its ten sums |
| `SaveSlot`, `Coord`, `GruntIdentity`, `GruntRec`, `CNetPlayerNode`, `BrickzNode`, `GruntDirectionCell`, `QuestLevelStats` | up to 2.4 million names each, in `CName`, `tagNAME` and `NAMEINFOSTRUCT` style, over every function that mentions them |
| `CResourceNameList`, `CResourceNameEntry`, `CGruntDirectionData`, `CMenuTree`, `CLatencyList`, `CLightFxMgr`, `CGruntPaletteTable`, `CKeyedList` | one to three slots, no name stands out |
| the dialog procedures | no common ending (`DlgProc`, `DialogProc` and 22 more) fits three of 20 |
| the message senders of `CMulti` | `Send`, `SendMessage` (`SendMessageA`), `Broadcast` with 346,000 names over five slots |

## `CGruntzMgr`

32 proven, 9 likely, 5 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Rand()` | `int GetRandomNumber()` | 1.26% | 1 | both overloads, proven |
| `RandRange(int, int)` | `int GetRandomNumber(int, int)` | 0.25% | 1 | both overloads, proven |
| `CheatMgr()` | `CCheatMgr* GetCheatMgr()` | 0.47% | 8 | with `GetMapMgr`, proven |
| `GetTileGrid()` | `CGruntzMapMgr* GetMapMgr()` | 0.52% | 2 | with `GetCheatMgr`, proven |
| `Close()` | `virtual void Term()` | 0.59% | 4 | the family `Term`, proven |
| `TransitionState(GameStateId, int, int, int)` | `int SetGameState(int, int, int, int)` | 0.67% | 2 | likely |
| `ForwardCharToState(int, int)` | `int OnChar(int, long)` | 0.35% | 1 | 10 of 10, proven |
| `ForwardKeyDownToState(int, int)` | `int OnKeyDown(int, long)` | 0.62% | 1 | 10 of 10, proven |
| `ForwardKeyUpToState(int, int)` | `int OnKeyUp(int, long)` | 0.69% | 1 | 10 of 10, proven |
| `ForwardLButtonDownToState(int, int, int)` | `int OnLButtonDown(unsigned short, int, int)` | 0.84% | 1 | 10 of 10, proven |
| `ForwardLButtonUpToState(int, int, int)` | `int OnLButtonUp(unsigned short, int, int)` | 0.10% | 1 | 10 of 10, proven |
| `ForwardLButtonDblClkToState(int, int, int)` | `int OnLButtonDblClick(unsigned short, int, int)` | 0.59% | 1 | 10 of 10, proven |
| `ForwardRButtonDownToState(int, int, int)` | `int OnRButtonDown(unsigned short, int, int)` | 0.10% | 1 | 10 of 10, proven |
| `ForwardRButtonUpToState(int, int, int)` | `int OnRButtonUp(unsigned short, int, int)` | 0.12% | 1 | 10 of 10, proven |
| `ForwardRButtonDblClkToState(int, int, int)` | `int OnRButtonDblClick(unsigned short, int, int)` | 0.67% | 1 | 10 of 10, proven |
| `ForwardMouseMoveToState(int, int, int)` | `int OnMouseMove(unsigned short, int, int)` | 1.26% | 1 | 10 of 10, proven |
| `CheckPlayState()` | `int IsPlayState()` | 0.12% | 3 | likely |
| `ShowMessageBox(const char*, unsigned int)` | `int ShowMessage(const char*, unsigned int)` | 0.37% | 3 | `MessageBox` (`MessageBoxA`) fits as well, lead |
| `StopAudioPlayback()` | `void StopAudio()` | 0.74% | 4 | likely |
| `AppendChatMessage(const char*)` | `int AddChatText(const char*)` | 0.42% | 9 | lead |
| `GetGruntzDriveLetter()` | `char GetCdRomDriveLetter()` | 0.45% | 17 | lead |
| `PlayMovieEntry(int)` | `int PlayMovie(int)` | 0.20% | 2 | with `PlayLogoMovie`, proven |
| `PlayLogoMovie()` | `int PlayLogoMovie()` | 0.47% | 1 | our own name, with `PlayMovie`, proven |
| `RunModalDialog(const char*, int (CALLBACK*)(HWND, unsigned int, unsigned int, long), int)` | `int DoDialog(const char*, int (CALLBACK*)(HWND, unsigned int, unsigned int, long), int)` | 0.59% | 1 | the `Do` dialogs, proven |
| `LaunchProcessInDir(char*, char*)` | `int LaunchApp(const char*, const char*)` | 0.05% | 4 | likely |
| `TopState()` | `CState* GetPrevState()` | 1.16% | 11 | with `AddPrevState` and `RemovePrevState`, proven |
| `PushState(CState*)` | `void AddPrevState(CState*)` | 0.12% | 11 | with `RemovePrevState` and `GetPrevState`, proven |
| `PopTopIfMatches(CState*)` | `int RemovePrevState(CState*)` | 1.14% | 11 | with `AddPrevState` and `GetPrevState`, proven |
| `PaintCurrentState()` | `int OnPaint()` | 0.62% | 27 | it forwards to `CState::OnPaint`, proven |
| `OnMusicMuteEnd()` | `void OnMidiMute()` | 0.99% | 11 | lead |
| `ToggleColorDepth()` | `int ToggleColorDepth()` | 0.27% | 1 | likely |
| `SetSoundEnabled(int)` | `void SetSound(int)` | 0.30% | 4 | with `SetMusic`, proven |
| `SetMusicEnabled(int)` | `void SetMusic(int)` | 0.77% | 4 | with `SetSound`, proven |
| `RunSaveGameDialog()` | `int DoSaveDialog()` | 0.57% | 3 | four `Do` names fit their slots, proven |
| `RunLoadGameDialog()` | `int DoLoadDialog()` | 0.55% | 3 | four `Do` names fit their slots, proven |
| `Quicksave()` | `int DoQuickSave()` | 0.25% | 1 | four `Do` names fit their slots, proven |
| `Quickload()` | `int DoQuickLoad()` | 0.25% | 1 | four `Do` names fit their slots, proven |
| `FindStateById(GameStateId)` | `CState* FindState(int)` | 0.35% | 8 | likely |
| `PickPlayOrPausedState()` | `CPlay* FindPlayState()` | 1.02% | 10 | with `FindState`, likely |
| `PickPausedThenPlayState()` | `CState* GetCurState()` | 0.69% | 17 | with `GetPrevState`, likely |
| `ResetPlayerSlot(int)` | `int RemovePlayer(int)` | 0.67% | 1 | with `RemoveAllPlayers`, proven |
| `ResetAllPlayerSlots()` | `void RemoveAllPlayers()` | 0.47% | 7 | with `RemovePlayer`, proven |
| `DeactivateAllPlayers()` | `void ResetPlayers()` | 0.30% | 1 | likely |
| `InitializeBattlezPlayers()` | `int SetupBattlez()` | 1.26% | 1 | with `UpdateBattlez`, proven |
| `AdvanceComputerPlayerTurns()` | `int UpdateBattlez()` | 0.57% | 10 | with `SetupBattlez`, proven |
| `SetTileHandle(int, int, int)` | `void ChangeTile(int, int, int)` | 0.20% | 21 | lead |

## `CGrunt`

56 proven, 5 likely, 4 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `ReadConfigFromButeMgr()` | `void SetAttributes()` | 0.67% | 49 | lead |
| `BuildImageSetNames(int, int)` | `void SetImages(int, int)` | 0.47% | 1 | with `SetAnis`, proven |
| `LoadAnimationSet(int, int)` | `void SetAnis(int, int)` | 0.10% | 1 | with `SetImages`, proven |
| `Select()` | `int Select()` | 0.32% | 1 | our own name, with `Deselect`, proven |
| `Deselect()` | `void Deselect()` | 0.52% | 1 | our own name, with `Select`, proven |
| `CreateHealthSprite()` | `int ShowHealthSprite()` | 0.62% | 16 | 6 of 6 sprites, proven |
| `CreateToySprite()` | `int ShowToySprite()` | 0.69% | 16 | 6 of 6 sprites, proven |
| `CreateStaminaSprite()` | `int ShowStaminaSprite()` | 0.40% | 16 | 6 of 6 sprites, proven |
| `CreateToyTimeSprite()` | `int ShowToyTimeSprite()` | 0.55% | 16 | 6 of 6 sprites, proven |
| `CreateWingzTimeSprite()` | `int ShowWingzTimeSprite()` | 0.02% | 16 | 6 of 6 sprites, proven |
| `CreateSelectedSprite()` | `int ShowSelectedSprite()` | 0.57% | 16 | 6 of 6 sprites, proven |
| `Place(CTriggerMgr*, int, int, PickupType, PickupType, int, EnemyAiType, int, int, int, RECT*, GruntEntranceMode)` | `int Init(CGruntMgr*, int, int, int, int, int, int, int, int, int, RECT*, int)` | 0.15% | 7 | common to the managers, proven |
| `ApplyPickup(PickupType, int, int, int)` | `int GiveItem(int, int, int, int)` | 0.69% | 21 | with `LoseItem`, proven |
| `CanShowStamina()` | `int CanUseItem()` | 0.10% | 105 | lead |
| `TryTeleportToCell(int, int, int, int)` | `int Teleport(int, int, int, int)` | 0.30% | 1 | likely |
| `SetColorIndex(int)` | `void SetColor(int)` | 0.47% | 2 | likely |
| `LoseMovementTool()` | `int LoseItem()` | 0.22% | 23 | with `GiveItem`, proven |
| `TryDropToolAtCurrentTile()` | `int DropTool()` | 0.55% | 1 | likely |
| `ReapplyLoopSoundParams()` | `void RestartLoopingSounds()` | 0.69% | 26 | lead |
| `AttackGrunt(int, int, int, int)` | `int AttackGrunt(int, int, int, int)` | 0.94% | 1 | likely |
| `StartDeath(GruntDeathType, int)` | `int SetDeath(int, int)` | 0.27% | 6 | `Set` and the state, proven |
| `UpdateDeathAnimation()` | `int Death()` | 0.45% | 1 | 18 states of the state map fit by their plain names, proven |
| `UpdateDecayFade()` | `int Decay()` | 0.45% | 1 | 18 states of the state map fit by their plain names, proven |
| `StartAttackIdleAnimation()` | `int SetAttackIdle()` | 0.77% | 9 | `Set` and the state, proven |
| `UpdateAttackIdleAnimation()` | `int AttackIdle()` | 0.77% | 1 | 18 states of the state map fit by their plain names, proven |
| `StartTargetedAttackAnimation(int, int)` | `int SetAttack(int, int)` | 0.25% | 8 | `Set` and the state, proven |
| `StepAttackFire()` | `virtual int Attack()` | 0.22% | 1 | 18 states of the state map fit by their plain names, proven |
| `UpdateToyUseAnimation()` | `int UsingToy()` | 0.69% | 4 | 18 states of the state map fit by their plain names, proven |
| `RecordFrameTick()` | `virtual int UpdateFrame()` | 0.30% | 7 | likely |
| `ResetIdleAnimation(int, int, int)` | `int SetIdle(int, int, int)` | 1.19% | 28 | `Set` and the state, but with an `int` result, lead |
| `UpdateIdleAnimation()` | `int Idle()` | 0.15% | 1 | state "A" of 40 classes, proven |
| `StartWalkAnimation()` | `int SetMoving()` | 0.22% | 12 | `Set` and the state, proven |
| `UpdateWalkAnimation()` | `int Moving()` | 0.50% | 4 | 18 states of the state map fit by their plain names, proven |
| `UpdateVehicleUseAnimation()` | `int MovingToy()` | 0.37% | 9 | 18 states of the state map fit by their plain names, proven |
| `StartExitAnimation()` | `int SetExit()` | 1.26% | 11 | `Set` and the state, proven |
| `UpdateExitAnimation()` | `int Exit()` | 1.19% | 1 | 18 states of the state map fit by their plain names, proven |
| `StepCombatReaction(PickupType, int, int, int, int, int, int, PickupType)` | `int SetStruck(int, int, int, int, int, int, int, int)` | 0.45% | 168 | `Set` and the state, proven |
| `FinishStruckAnimation()` | `int Struck()` | 0.20% | 1 | 18 states of the state map fit by their plain names, proven |
| `FinishKnockbackAnimation()` | `int MovingStruck()` | 0.79% | 19 | 18 states of the state map fit by their plain names, proven |
| `StartToolUseAnimation(int, int)` | `int SetUsingItem(int, int)` | 0.37% | 51 | `Set` and the state, proven |
| `UpdateToolUseAnimation()` | `int UsingItem()` | 0.45% | 11 | 18 states of the state map fit by their plain names, proven |
| `StartEntranceAnimation(GruntEntranceMode)` | `int SetEnter(int)` | 0.37% | 9 | `Set` and the state, proven |
| `UpdateEntranceAnimation()` | `int Enter()` | 0.57% | 1 | 18 states of the state map fit by their plain names, proven |
| `UpdateBombRunAnimation()` | `int UsingBomb()` | 0.57% | 14 | 18 states of the state map fit by their plain names, proven |
| `SetWingzEnabled(int)` | `int SetWingz(int)` | 0.79% | 4 | `Set` and the state, proven |
| `UpdateScrollUseAnimation()` | `int UsingScroll()` | 0.40% | 15 | 18 states of the state map fit by their plain names, proven |
| `BeginFreezeAnimation()` | `int SetFreeze()` | 0.25% | 6 | `Set` and the state, proven |
| `UpdateFreezeAnimation()` | `int Freeze()` | 0.22% | 1 | 18 states of the state map fit by their plain names, proven |
| `UpdateMovingDeathAnimation()` | `int MovingDeath()` | 0.62% | 1 | 18 states of the state map fit by their plain names, proven |
| `StartDeathMovement()` | `int SetMovingDeath()` | 0.97% | 22 | `Set` and the state, proven |
| `StepAttackAction()` | `int Attack2()` | 0.40% | 30 | with `Attack`, proven |
| `StepBomberBehavior()` | `int UpdateBombz()` | 0.15% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepBrickLayerBehavior()` | `int UpdateBrickz()` | 0.50% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepDefenderBehavior()` | `int UpdateDefender()` | 0.30% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepDumbChaserBehavior()` | `int UpdateDumbChaser()` | 0.79% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepGauntletGruntBehavior()` | `int UpdateGauntletz()` | 0.20% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepGooSuckerBehavior()` | `int UpdateGooberz()` | 0.84% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepObjectGuardBehavior()` | `int UpdateObjectGuard()` | 0.25% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepPostGuardBehavior()` | `int UpdatePostGuard()` | 1.26% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepScrollGruntBehavior()` | `int UpdateScrollz()` | 0.30% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepDiggerBehavior()` | `int UpdateShovelz()` | 0.97% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepSmartChaserBehavior()` | `int UpdateSmartChaser()` | 0.57% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepTimeBomberBehavior()` | `int UpdateTimeBombz()` | 0.27% | 2 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepToolThiefBehavior()` | `int UpdateToolThief()` | 0.59% | 1 | 14 of 16: the AI type, or the tool it uses, proven |
| `StepMagicWandGruntBehavior()` | `int UpdateWandz()` | 0.12% | 1 | 14 of 16: the AI type, or the tool it uses, proven |

## `CPlay`

20 proven, 3 likely, 7 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `GetNetworkCommandTick()` | `virtual int GetGameFrameNumber()` | 0.17% | 1 | 2 of 2 (`CMulti` too), best of 370,000, proven |
| `UpdateWorldFixedSteps()` | `virtual int UpdateLogic()` | 0.67% | 10 | lead |
| `SaveUnderAndDrawCursor(CRenderBuffer*)` | `protected: int DrawCursor(CVirtPage*)` | 0.87% | 4 | lead |
| `HandleDragMove(int, int, int)` | `virtual int UpdateDrag(int, int, int)` | 0.55% | 20 | lead |
| `ExecuteCommand(unsigned char, char, char, short, short, char, unsigned char)` | `int ProcessPlayerCommand(unsigned char, char, char, short, short, char, unsigned char)` | 0.52% | 17 | `UpdateCommand` fits as well, lead |
| `PlaceStartGruntz()` | `int AddGruntz()` | 1.14% | 9 | with `CGruntMgr::AddGrunt`, proven |
| `AddLevelGruntz()` | `int AddEnemyGruntz()` | 0.35% | 29 | lead |
| `OnStatusBarDockChanged(StatusBarDock, StatusBarDock)` | `int OnStatusBarMove(int, int)` | 1.16% | 5 | lead |
| `StartLevelPlay()` | `int StartGame()` | 0.42% | 3 | likely |
| `AdvanceLoadingBar(int)` | `int UpdateProgressBar(int)` | 0.50% | 5 | with `InitProgressBar`, proven |
| `LoadLoadingBarSprite()` | `int InitProgressBar()` | 0.32% | 21 | with `UpdateProgressBar`, proven |
| `PlayCurseMusic()` | `void StartCurseMidi()` | 0.05% | 9 | with `StopCurseMidi`, proven |
| `RestoreMusicAfterCurses()` | `void StopCurseMidi()` | 0.22% | 29 | with `StartCurseMidi`, proven |
| `SetDarknessCurse(int)` | `int DoBlackScreen(int)` | 0.30% | 34 | with `DoRandomColors`, proven |
| `SetMonitorCurse(int)` | `int DoScreenShake(int)` | 0.12% | 40 | with the two other curses, proven |
| `SetRandomColorsCurse(int)` | `int DoRandomColors(int)` | 0.45% | 15 | with `DoBlackScreen`, proven |
| `ResetViewport()` | `int RestoreViewport()` | 0.89% | 10 | lead |
| `ShrinkViewport(int)` | `int ShrinkView(int)` | 0.50% | 3 | with `EnlargeView`, proven |
| `ExpandViewport(int)` | `int EnlargeView(int)` | 0.15% | 39 | with `ShrinkView`, proven |
| `GetMusicVariant()` | `int GetMidi()` | 0.10% | 6 | likely |
| `CancelCursorAction()` | `int ResetCursor()` | 0.67% | 1 | the first name tried, proven |
| `LoadActionTileSprites(int)` | `protected: int LoadLevelTiles(int)` | 1.26% | 24 | protected like its siblings, proven |
| `LoadLevelAnims(int)` | `protected: int LoadLevelAnis(int)` | 0.82% | 4 | protected like its six siblings, proven |
| `LoadGameAnims(int)` | `protected: int LoadGameAnis(int)` | 0.50% | 4 | protected like its six siblings, proven |
| `SetGruntTypeAssetsLoaded(PickupType, int, int, CMulti*)` | `int LoadGrunt(int, int, int, CMulti*)` | 0.67% | 2 | likely |
| `LoadGruntAssetNamespaces(CMulti*)` | `int LoadGruntz(CMulti*)` | 0.62% | 1 | with `UnloadGruntz`, proven |
| `UnloadGruntAndWarlordAssets(CMulti*)` | `int UnloadGruntz(CMulti*)` | 0.30% | 14 | with `LoadGruntz`, proven |
| `LoadGruntImageNamespaces(CMulti*)` | `protected: int LoadGruntzImages(CMulti*)` | 0.12% | 8 | 3 of 3 protected, proven |
| `LoadGruntSoundNamespaces(CMulti*)` | `protected: int LoadGruntzSounds(CMulti*)` | 0.20% | 8 | 3 of 3 protected, proven |
| `LoadGruntAnimationNamespaces(CMulti*)` | `protected: int LoadGruntzAnis(CMulti*)` | 0.22% | 8 | 3 of 3 protected, proven |

## `CMulti`

10 proven, 4 likely, 1 lead.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `GetNetworkCommandTick()` | `virtual int GetGameFrameNumber()` | 0.25% | 1 | 2 of 2 (`CPlay` too), best of 370,000, proven |
| `CustomLevelName()` | `CString GetCustomLevelName()` | 1.07% | 10 | `Get` as in `GetSessionName`, likely |
| `RenderGameFrame()` | `void DrawGameFrame()` | 0.40% | 1 | likely |
| `SetGameName(CString)` | `void SetSessionName(CString)` | 0.55% | 2 | with `GetSessionName`, proven |
| `SetPlayerName(CString)` | `void SetPlayerName(CString)` | 0.37% | 1 | our own name, with `GetPlayerName`, proven |
| `GameName()` | `CString GetSessionName()` | 0.94% | 2 | with `SetSessionName`, proven |
| `PlayerName()` | `CString GetPlayerName()` | 1.26% | 9 | with `SetPlayerName`, proven |
| `JoinSession()` | `private: int JoinSession()` | 0.50% | 4 | our own name, private, likely |
| `PollSession()` | `int ReceiveMessages()` | 0.82% | 30 | `CMultiMgr` has the same member, lead |
| `ShowMultiplayerPauseDialog()` | `void DoPauseDialog()` | 0.52% | 2 | the `Do` dialogs, proven |
| `OnOutOfSync()` | `void DoOutOfSyncDialog()` | 0.27% | 29 | the `Do` dialogs, proven |
| `BroadcastChatLine(char*, int, int, HWND)` | `int SendChatMessage(char*, int, int, HWND)` | 0.30% | 2 | likely |
| `ShowDropPlayerDialog()` | `void DoDropPlayerDialog()` | 0.74% | 3 | the `Do` dialogs, proven |
| `GetCommandDelay()` | `int GetCmdDelay()` | 0.45% | 4 | with `GetResendDelay`, proven |
| `GetResendDelay()` | `int GetResendDelay()` | 0.20% | 1 | our own name, with `GetCmdDelay`, proven |

## `CStatusBarMgr`, retail `CGruntzStatusBar`

40 proven, 1 likely, 5 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Initialize(CGameWorld*)` | `int Init(CWap*)` | 0.40% | 1 | common to the managers, proven |
| `Teardown()` | `void Term()` | 0.50% | 1 | common to the managers, proven |
| `SetDockState(StatusBarDock)` | `private: int SetPos(int)` | 0.25% | 20 | with `CGruntzChatBox::SetPos`; private, proven |
| `DockStatusBarLeft()` | `int GoLeft()` | 0.84% | 41 | with `GoRight`, proven |
| `DockStatusBarRight()` | `int GoRight()` | 0.57% | 41 | with `GoLeft`, proven |
| `HideStatusBar()` | `int Minimize()` | 0.89% | 5 | with `Restore`, proven |
| `RestoreStatusBar()` | `int Restore()` | 0.92% | 13 | with `Minimize`, proven |
| `Render()` | `int Draw()` | 0.52% | 1 | common to the managers, proven |
| `SetCollapsedSpritePosition(int, int)` | `int SetSpritePos(int, int)` | 0.07% | 5 | likely |
| `HandleClick(int, int, int)` | `int OnLButtonDown(unsigned short, int, int)` | 0.69% | 1 | 4 of 4 handlers, proven |
| `HandleDoubleClick(int, int, int)` | `int OnLButtonDblClick(unsigned short, int, int)` | 0.25% | 1 | 4 of 4 handlers, proven |
| `OnPointerRelease(int, int, int)` | `int OnLButtonUp(unsigned short, int, int)` | 0.15% | 1 | 4 of 4 handlers, proven |
| `HandlePointerDrag(int, int, int)` | `int OnMouseMove(unsigned short, int, int)` | 0.57% | 1 | 4 of 4 handlers, proven |
| `UpdateStatusBar(int)` | `int Update(unsigned long)` | 0.15% | 151 | common to the managers, proven |
| `HitTestItems(int, int)` | `CStatusBarItem* GetItemByPoint(int, int)` | 1.26% | 10 | `GetItemUnderMouse` fits as well, lead |
| `ResetWidgets(int)` | `void ClearItemList(int)` | 0.67% | 20 | lead |
| `RequestRedraw()` | `int Redraw()` | 0.92% | 1 | common to the managers, proven |
| `SetButtonState(SbiCommandId, SbiMenuItemState)` | `int SetMenuItemState(int, int)` | 1.14% | 3 | the item is a `CSBI_MenuItem`, proven |
| `BuildGameTabContent()` | `int AddGameTabItems()` | 0.27% | 48 | lead |
| `CreateCollapsedSprite()` | `int AddStatusBarSprite()` | 0.84% | 57 | the logic is RTTI's `CStatusBarSprite`, proven |
| `SetUnitSampleMode(int, StatusSampleMode)` | `int AddSideTab(int, int)` | 0.59% | 25 | with `ToggleSideTab`, proven |
| `UpdateGruntOvens()` | `void UpdateOvens()` | 0.40% | 2 | with `ResetOvens`, `StartOven`, proven |
| `TickGruntWell()` | `void UpdateWell()` | 0.30% | 2 | with `UpdateOvens`, proven |
| `ResetGruntOvens()` | `void ResetOvens()` | 0.12% | 4 | with `UpdateOvens`, `StartOven`, proven |
| `EmptyGruntOven(int)` | `void ResetOven(int)` | 0.74% | 5 | with `ResetOvens`, proven |
| `StartGruntOven(int)` | `int StartOven(int)` | 0.64% | 3 | with `UpdateOvens`, `ResetOvens`, proven |
| `StartAvailableGruntOven()` | `int StartNextOven()` | 0.45% | 1 | with `StartOven`, proven |
| `AdvanceGruntWell(int)` | `void AddWellGoo(int)` | 0.69% | 5 | with `SubtractWellGoo`, proven |
| `DrainGruntWell(int)` | `void SubtractWellGoo(int)` | 0.32% | 104 | with `AddWellGoo`, proven |
| `SetGruntWellTarget(int)` | `void SetWellGooLevel(int)` | 0.27% | 19 | with `AddWellGoo` and `SubtractWellGoo`, proven |
| `UpdateConveyorAnimations()` | `void UpdateConveyorBelts()` | 0.82% | 2 | with `ResetConveyorBelts`, proven |
| `UpdateResourceMachineAnimation()` | `void UpdateGruntMachine()` | 0.27% | 8 | with `ResetGruntMachine`; the item is a `CSBI_GruntMachine`, proven |
| `ResetConveyorBelts()` | `void ResetConveyorBelts()` | 0.37% | 1 | our own name, with `UpdateConveyorBelts`, proven |
| `ResetResourceMachine()` | `void ResetGruntMachine()` | 0.74% | 7 | with `UpdateGruntMachine`, proven |
| `SetLeftMachineAnimation(int, SbiMachineState, int)` | `void SetLeftMachine(int, int, unsigned long)` | 0.87% | 4 | the same signature fits `SetRightMachine`, proven |
| `SetRightMachineAnimation(int, SbiMachineState, int)` | `void SetRightMachine(int, int, unsigned long)` | 0.30% | 4 | the same signature fits `SetLeftMachine`, proven |
| `FinishResourcePlacement(int, int)` | `void OnPlacedItem(int, int)` | 0.59% | 4 | `OnItemDrop` fits as well, lead |
| `UpdateResourceDeliveryAnimation()` | `void UpdateNextItem()` | 0.32% | 11 | with `GetNextItem` and `SetNextItem`, proven |
| `RequestResourceDelivery()` | `int StartGruntMachine()` | 0.59% | 125 | with `UpdateGruntMachine` and `ResetGruntMachine`, proven |
| `ToggleUnitSample(int)` | `void ToggleSideTab(int)` | 0.20% | 8 | with `AddSideTab`, proven |
| `PrepareNextResource()` | `int SetNextItem()` | 0.97% | 9 | with `GetNextItem` and `UpdateNextItem`, proven |
| `ConsumeReadyGrunt()` | `int TakeGrunt()` | 1.02% | 29 | lead |
| `StartWarpStoneFly(int, int, WarpStoneFragment)` | `int AddFlyingWarpStone(int, int, int)` | 0.12% | 29 | the class is `CFlyingWarpStone`, proven |
| `UpdateDestructWarningAnimation()` | `void UpdateDestructButton()` | 1.09% | 2 | with `LockDestructButton`, proven |
| `LockDestructButton(int)` | `void LockDestructButton(int)` | 0.57% | 1 | our own name, with `UpdateDestructButton`, proven |
| `GetNextResourcePickup()` | `int GetNextItem()` | 0.32% | 7 | with `SetNextItem` and `UpdateNextItem`, proven |

## `CTriggerMgr`, retail `CGruntMgr`

25 proven, 4 likely, 9 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetWorld(CGameWorld*)` | `int Init(CWap*)` | 0.45% | 35 | common to the managers, proven |
| `Cleanup()` | `void Term()` | 0.30% | 1 | common to the managers, proven |
| `SpawnGrunt(int, int, int, int, GruntEntranceMode, int, int, int, int, int, int, int, RECT*)` | `int AddGrunt(int, int, int, int, int, int, int, int, int, int, int, int, RECT*)` | 0.20% | 2 | likely |
| `StartUnitDeathForObject(CGrunt*, int, GruntDeathType, int)` | `int RemoveGrunt(CGrunt*, int, int, int)` | 0.79% | 7 | both overloads, proven |
| `StartUnitDeath(int, int, GruntDeathType, int)` | `int RemoveGrunt(int, int, int, int)` | 0.20% | 7 | both overloads, proven |
| `RemovePlayerUnitsImmediately(int)` | `int RemoveAllGruntz(int)` | 0.45% | 3 | with `RemoveGrunt`, proven |
| `SelectUnit(int, int, int, int)` | `int SelectGrunt(int, int, int, int)` | 0.55% | 1 | with `IsGruntSelected`, `DeselectGrunt`, proven |
| `UseEquippedToolAt(int, int, int, int)` | `int UseTool(int, int, int, int)` | 0.57% | 3 | with `UseToy`, proven |
| `UseToyAt(int, int, int, int)` | `int UseToy(int, int, int, int)` | 0.94% | 1 | with `UseTool`, proven |
| `FindAtPixel(int, int)` | `CGrunt* GetGruntInTile(int, int)` | 0.84% | 13 | lead |
| `UpdateFrame(int)` | `int Update(unsigned long)` | 0.94% | 31 | found independently in the tile-trigger lane, proven |
| `FindNearestEnemy(T*)` | `CGrunt* GetClosestEnemyGrunt(T*)` | 0.20% | 9 | with `GetClosestFriendlyGrunt`, proven |
| `FindNearestUnitForPlayer(T*)` | `CGrunt* GetClosestFriendlyGrunt(T*)` | 0.45% | 15 | with `GetClosestEnemyGrunt`, proven |
| `SelectUnitsInRect(RECT, int)` | `void SelectGruntzInRect(CRect, int)` | 0.27% | 2 | with `SelectGrunt`, proven |
| `RemoveUnitFromSelection(int, int, int)` | `int DeselectGrunt(int, int, int)` | 0.22% | 19 | with `SelectGrunt` and `DeselectAllGruntz`, proven |
| `ClearSelection()` | `void DeselectAllGruntz()` | 0.62% | 27 | with `SelectGrunt` and `DeselectGrunt`, proven |
| `IsUnitSelected(int, int)` | `int IsGruntSelected(int, int)` | 0.69% | 1 | with `SelectGrunt`, proven |
| `LoadCameraSprite()` | `int AddCameraSprite()` | 0.59% | 2 | likely |
| `HandleTargetSelection(int, int, int, int, int, TargetSelectionKind, int)` | `int OnAction(int, int, int, int, int, int, int)` | 0.94% | 3 | lead |
| `RenderActionOptionsMenu()` | `int DrawActionOptions()` | 0.84% | 3 | the class is CActionOptions, proven |
| `HasWarpStoneFragment(WarpStoneFragment)` | `int HasWarpStone(int)` | 0.52% | 3 | likely |
| `CollectLevelWarpStone(int, int)` | `void GetWarpStoneLetter(int, int)` | 0.15% | 78 | lead |
| `DropBattlezWarpStone(int, int, int)` | `int PlaceWarpStone(int, int, int)` | 0.74% | 8 | with `HasWarpStone`, proven |
| `SpawnPuddle(int, int, int, int, int, int)` | `int AddGruntPuddle(int, int, int, int, int, int)` | 0.94% | 4 | both overloads, proven |
| `PlacePuddle(CGameObject*, int)` | `int AddGruntPuddle(CDynamic*, int)` | 0.27% | 4 | both overloads, proven |
| `HandleActionOptionsPointer(int, int)` | `int CheckActionOptions(int, int)` | 1.34% | 8 | with `DrawActionOptions`, proven |
| `SpawnExplosion(int, int, int, int)` | `int MakeExplosion(int, int, int, int)` | 0.17% | 10 | lead |
| `ApplyExplosion(int, int, int, int)` | `int ExplodeBomb(int, int, int, int)` | 0.25% | 44 | lead |
| `CancelTargeting()` | `void ResetActionCursor()` | 0.27% | 94 | lead |
| `ConvertGrunt(int, int, int, int)` | `int ConvertGrunt(int, int, int, int)` | 0.30% | 1 | our own name; found independently in the tile-trigger lane, proven |
| `SetRandomGruntColors(int, int)` | `int DoRandomColors(int, int)` | 0.10% | 11 | `CPlay::DoRandomColors(int)` calls it, proven |
| `BeginLevelFinish(FinishLevelReason)` | `void DoVictory(int)` | 0.79% | 17 | lead |
| `SpawnPickup(PickupType, int, int, int, int, int)` | `int AddInGameIcon(int, int, int, unsigned long, int, int)` | 0.87% | 4 | all six as `int` no longer fits, lead |
| `SaveSelectionGroup(int)` | `int GroupSelectedGruntz(int)` | 0.17% | 132 | lead |
| `RecallSelectionGroup(int)` | `int SelectGroup(int)` | 0.99% | 1 | with `GetGroup` and `RemoveAllGroups`, proven |
| `ClearSelectionGroups()` | `void RemoveAllGroups()` | 0.20% | 27 | with `SelectGroup` and `GetGroup`, proven |
| `GetUnitSelectionGroupMarker(int, int)` | `int GetGroup(int, int)` | 0.92% | 1 | with `SelectGroup` and `RemoveAllGroups`, proven |
| `EnqueueSelectedStop()` | `int StopSelectedGruntz()` | 0.57% | 3 | likely |

## `CAreaMgr`, retail `CInitLevel`

46 proven, 0 likely, 1 lead.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `InitializeArea1Stage1()` to `InitializeArea8Stage4()`, `InitializeReservedLevel33()` to `36()`, `InitializeTrainingStage1()` to `4()` | `int InitLevel1()` to `int InitLevel40()` | | 1 | 40 of 40 slots, proven |
| `InitializeLevel(int)` | `int Init(int)` | 0.57% | 1 | common to the managers, proven |
| `Reset()` | `private: void Clear()` | 0.30% | 17 | lead |
| `LoadObjectResources(CGameWorld*, CRezDir*)` | `int LoadObjectResources(CWap*, CRezDir*)` | 0.52% | 1 | 4 of 4 loaders, our own name, proven |
| `LoadObjectImageResources(CGameWorld*, CRezDir*)` | `int LoadObjectImages(CWap*, CRezDir*)` | 0.55% | 29 | 4 of 4 loaders, proven |
| `LoadObjectSoundResources(CGameWorld*, CRezDir*)` | `int LoadObjectSounds(CWap*, CRezDir*)` | 0.57% | 1 | 4 of 4 loaders, proven |
| `LoadObjectAnimResources(CGameWorld*, CRezDir*)` | `int LoadObjectAnis(CWap*, CRezDir*)` | 0.10% | 1 | 4 of 4 loaders, proven |
| `IsSameWorld(int)` | `int IsSameArea(int)` | 0.30% | 1 | one name of 21, proven |

## `CTileTriggerContainer`, retail `CTriggerMgr`

8 proven, 3 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Initialize()` | `int Init()` | 0.37% | 1 | common to the managers, proven |
| `Shutdown()` | `void Term()` | 0.40% | 1 | common to the managers, proven |
| `RemoveSwitchLogic(int, TrigLogicId)` | `int RemoveTriggerSwitch(int, int)` | 0.97% | 3 | likely |
| `AddBrickStack(BrickTileId, int, int, int, RECT)` | `CBrickzLogic* AddBrickz(int, int, int, int, RECT)` | 1.02% | 11 | both overloads, and it takes a `RECT`, not a `CRect`, proven |
| `AddPlayerBrickStack(BrickTileId, int, int, int, int)` | `CBrickzLogic* AddBrickz(int, int, int, int, int)` | 0.52% | 11 | both overloads, proven |
| `RemoveIdleLogic(CTileTriggerLogic*)` | `int RemoveTrigger(CTileTriggerLogic*)` | 0.35% | 10 | found independently in the tile-trigger lane, proven |
| `RemoveAll()` | `void RemoveAll()` | 1.14% | 1 | common to the managers, proven |
| `UpdateTimedLogics(int)` | `int Update(unsigned long)` | 0.47% | 118 | found independently in the tile-trigger lane, proven |
| `ActivateTimedLogic(CTileTriggerLogic*)` | `int StartTimedTrigger(CTileTriggerLogic*)` | 0.25% | 1 | likely |
| `RemoveBrickStack(CBrickStack*)` | `int RemoveBrickz(CBrickzLogic*)` | 0.62% | 4 | found independently in the tile-trigger lane, proven |
| `FindNearbyGiantRock(int, int)` | `CGiantRockLogic* GetGiantRock(int, int)` | 0.55% | 1 | likely |

## `GruntzPlayer`, retail `CPlayerSlot`

3 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `GetName()` | `CString GetName()` | 0.12% | 1 | common to the managers, proven |
| `SeedForSlot(int)` | `int Init(int)` | 0.77% | 2 | common to the managers, proven |
| `Clear()` | `void Term()` | 0.64% | 6 | common to the managers, proven |
| `TrySetColor(ColorTint)` | `int ChangeColor(int)` | 0.20% | 7 | likely |

## `CNetCmdSlot`, retail `CMultiPlayer`

3 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `GetPlayerName()` | `CString GetName()` | 0.15% | 2 | common to the managers, proven |
| `Initialize(CMulti*, GruntzPlayer*, NetSlotState)` | `int Init(CMulti*, CPlayerSlot*, int)` | 0.87% | 1 | common to the managers, proven |
| `ResetSlot()` | `void Term()` | 0.15% | 15 | common to the managers, proven |
| `BeginDrain()` | `void Drop()` | 0.55% | 4 | likely |

## `CNetSession`, retail `CMultiMgr`

3 proven, 1 likely, 3 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Initialize(CGruntzMgr*, CMulti*, CNetMgr*)` | `int Init(CGruntzMgr*, CMulti*, CNetMgr*)` | 0.27% | 1 | common to the managers, proven |
| `Shutdown()` | `void Term()` | 0.84% | 1 | common to the managers, proven |
| `ResetRound()` | `void Reset()` | 0.45% | 1 | common to the managers, proven |
| `Poll(int)` | `int ReceiveMessages(unsigned long)` | 0.20% | 4 | `CMulti` has the same member, lead |
| `ReconcileDrainingSlots()` | `void CheckDroppedPlayers()` | 0.55% | 1 | likely |
| `AdvanceTick()` | `int AdvanceFrame()` | 0.97% | 10 | lead |
| `AllPeerWindowsReached(int)` | `int ArePeerWindowsReached(int)` | 0.64% | 2 | lead |

## `CGruntzCmdMgr`, retail `CCommandMgr`

3 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetManager(CGruntzMgr*)` | `int Init(CGruntzMgr*)` | 0.30% | 24 | common to the managers, proven |
| `Shutdown()` | `void Term()` | 0.30% | 1 | common to the managers, proven |
| `ExecuteScheduledCommands(int)` | `int ProcessAllCommands(int)` | 0.50% | 3 | likely |
| `EnqueueCommand(int, CGruntzCommand*)` | `void AddCommand(int, CGruntzCommand*)` | 0.55% | 1 | the class is `CCommandMgr`, proven |

## `CSaveGame`, retail `CSaveMgr`

7 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `InitializeSaveDirectory(const char*)` | `int Init(const char*)` | 0.10% | 18 | common to the managers, proven |
| `Reset()` | `void Term()` | 0.35% | 5 | common to the managers, proven |
| `Init()` | `private: void Clear()` | 0.99% | 4 | 4 of 4 private, proven |
| `Load()` | `private: int Load()` | 0.47% | 4 | 4 of 4 private, proven |
| `Save(char*, int)` | `int Save(char*, int)` | 1.26% | 1 | common to the managers, proven |
| `EncodeSlots()` | `private: int Encode()` | 0.40% | 8 | 4 of 4 private, proven |
| `DecodeSlots()` | `private: int Decode()` | 0.87% | 8 | 4 of 4 private, proven |
| `InitializeNamedSlotAt(int, const char*, CGruntzMgr*)` | `int SetSlot(int, const char*, CGruntzMgr*)` | 0.52% | 1 | likely |

## `CVoiceManager`, retail `CVoiceMgr`

7 proven, 2 likely, 1 lead.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Init(CGruntzMgr*)` | `int Init(CGruntzMgr*)` | 0.45% | 1 | common to the managers, proven |
| `Clear()` | `void Term()` | 0.40% | 6 | common to the managers, proven |
| `CreateVoiceIndicators()` | `int AddVoiceSprites()` | 0.17% | 2 | with `ClearVoiceSprites`, proven |
| `ClearVoiceIndicatorSlots()` | `void ClearVoiceSprites()` | 0.62% | 14 | with `AddVoiceSprites`, proven |
| `PlayGruntVoiceCue(CGrunt*, int, int, int, int)` | `int PlayGruntVoice(CGrunt*, int, int, int, int)` | 0.20% | 1 | likely |
| `PlayVoice(int, int, int, int, int)` | `int PlayWarlordVoice(int, int, unsigned int, int, int)` | 0.69% | 16 | lead |
| `IsAnyVoicePlaying()` | `int IsAnyVoicePlaying()` | 0.17% | 1 | our own name, with `IsVoicePlaying`, proven |
| `IsVoiceSlotPlaying(int)` | `int IsVoicePlaying(int)` | 0.67% | 2 | with `IsAnyVoicePlaying`, proven |
| `PauseAllVoices()` | `void StopAll()` | 0.27% | 8 | likely |
| `ResetVoiceSelections()` | `void Reset()` | 0.52% | 1 | common to the managers, proven |

## `CWorldSoundSet`, retail `CAmbientSoundMgr`

3 proven, 1 likely, 2 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Deactivate()` | `void Term()` | 0.25% | 6 | common to the managers, proven |
| `Teardown()` | `void RemoveAll()` | 0.30% | 10 | common to the managers, proven |
| `CreateAmbientFromKey(const char*, int, RECT*, int, int)` | `CAmbientSound* Add(const char*, int, RECT*, int, int)` | 0.25% | 1 | lead |
| `Stop()` | `void StopAll()` | 0.55% | 4 | common to the managers, proven |
| `Resume()` | `void Restart()` | 0.99% | 4 | lead |
| `SetListenerPosition(int, int)` | `void SetPosition(int, int)` | 0.42% | 1 | likely |

## `CGameText`, retail `CChatMgr`

4 proven, 2 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Reset()` | `void Term()` | 0.74% | 5 | common to the managers, proven |
| `ClearMessages()` | `void RemoveAll()` | 0.15% | 26 | common to the managers, proven |
| `AdvanceMessageTimer(int)` | `void Update(unsigned long)` | 0.25% | 261 | common to the managers, proven |
| `HandleInputChar(int, int)` | `int OnChar(int, long)` | 0.35% | 4 | the handler of every state, proven |
| `DrawInputCaret(HDC, RECT*)` | `int DrawCursor(HDC, RECT*)` | 0.35% | 2 | likely |
| `DrawWithFont(const char*, HDC, RECT*, unsigned int)` | `int DrawString(const char*, HDC, RECT*, unsigned int)` | 0.40% | 2 | likely |

## `CActionOptionsMenuBar`, retail `CActionOptions`

3 proven, 1 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `LoadAssets()` | `int Init()` | 0.37% | 9 | common to the managers, proven |
| `Clear()` | `void Term()` | 0.12% | 6 | common to the managers, proven |
| `Render()` | `int Draw()` | 0.30% | 1 | common to the managers, proven |
| `UpdateHoverState(int, int)` | `int OnMouseMove(int, int)` | 0.42% | 37 | the handlers of the status bar, likely |

## `CCheatMgr`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Init(HWND)` | `int Init(HWND)` | 0.35% | 1 | common to the managers, proven |

## Free functions

4 proven, 1 likely, 2 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `RegisterGameObjectLogicTypes(CGameWorld*)` | `void AddLogics(CWap*)` | 0.35% | 31 | lead |
| `GetResolutionCode()` | `int GetResolution()` | 0.55% | 3 | likely |
| `ReadMenuOptionsDialog(HWND)` | `void ReadMenuOptionsDialog(HWND)` | 0.35% | 1 | our own name, lead |
| `OpenDebugLog()` | `void BeginLog()` | 0.84% | 11 | with `EndLog`, proven |
| `CloseDebugLog()` | `void EndLog()` | 0.12% | 11 | with `BeginLog`, proven |
| `InitializeLevelArea(int)` | `int InitLevel(int)` | 1.26% | 2 | calls `CInitLevel::Init`, proven |
| `TimeToString(unsigned long)` | `CString TimeToString(unsigned long)` | 0.15% | 2 | our own name, from the surviving library, proven |

## `CAmbientSound`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `ApplyMasterVolume(int)` | `void SetMasterVolume(int)` | 0.67% | 4 | the manager has the same member, proven |

## `CBrickStack`, retail `CBrickzLogic`

2 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetBrickTile(BrickTileId)` | `int SetTile(int)` | 0.30% | 3 | found independently in the tile-trigger lane, proven |
| `AddTopBrick(PickupType, PlayerSlot)` | `int AddBrick(int, int)` | 0.50% | 4 | found independently in the tile-trigger lane, proven |

## `CBrickzCellNodePool`, retail `CClosedList`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Free()` | `void Term()` | 0.52% | 3 | common to the managers, proven |

## `CBrickzNodePool`, retail `CPathList`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Free()` | `void Term()` | 0.12% | 3 | common to the managers, proven |

## `CChatBox`, retail `CGruntzChatBox`

5 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Attach(CGameWorld*, CGameText*)` | `int Init(CWap*, CChatMgr*)` | 0.79% | 1 | 3 slots of `CGruntzChatBox`, proven |
| `Deactivate()` | `void Term()` | 0.45% | 6 | 3 slots of `CGruntzChatBox`, proven |
| `Configure(ChatBoxLayout)` | `void SetPos(int)` | 1.02% | 2 | with `CGruntzStatusBar::SetPos`, proven |
| `HandleTextInputKey(int, int)` | `void OnChar(int, long)` | 0.30% | 3886 | 3 slots of `CGruntzChatBox`, proven |
| `Draw(CRenderBuffer*)` | `int Draw(CVirtPage*)` | 0.82% | 1 | 3 slots of `CVirtPage`, proven |

## `CInputState`, retail `CControlMgr`

3 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Init(DirectInputMgr2*, InputDeviceSel)` | `int Init(CDirectInputMgr*, int)` | 0.37% | 1 | common to the managers, proven |
| `Update()` | `int Update()` | 0.42% | 1 | common to the managers, proven |
| `ResetInputState()` | `int Reset()` | 0.30% | 10 | common to the managers, proven |

## `CLevelTimer`

4 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `LoadTimerSprite(int, int)` | `int Init(int, int)` | 0.07% | 32 | common to the managers, proven |
| `Reset()` | `void Term()` | 0.57% | 5 | common to the managers, proven |
| `Tick(int)` | `int Update(unsigned long)` | 0.62% | 12 | common to the managers, proven |
| `Draw(CRenderBuffer*, int)` | `int Draw(CVirtPage*, int)` | 0.20% | 1 | 3 slots of `CVirtPage`, proven |

## `CMinimap`, retail `CMiniMap`

8 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Reset()` | `void Term()` | 0.40% | 5 | 7 slots of `CMiniMap`, proven |
| `Refresh(int, int)` | `int Update(int, int)` | 0.10% | 1 | 7 slots of `CMiniMap`, proven |
| `Draw(CRenderBuffer*, RECT*)` | `int Draw(CVirtPage*, RECT*)` | 0.57% | 1 | 3 slots of `CVirtPage`, proven |
| `BeginMinimapPan(int, int, int)` | `int OnLButtonDown(unsigned short, int, int)` | 0.12% | 1 | 5 of 5 handlers, proven |
| `EndMinimapPan(int, int, int)` | `int OnLButtonUp(unsigned short, int, int)` | 0.50% | 1 | 5 of 5 handlers, proven |
| `IgnoreMinimapEvent(int, int, int)` | `int OnRButtonDown(unsigned short, int, int)` | 0.52% | 1 | 5 of 5 handlers, proven |
| `IssueMinimapCommand(int, int, int)` | `int OnRButtonUp(unsigned short, int, int)` | 0.20% | 1 | 5 of 5 handlers, proven |
| `ContinueMinimapPan(int, int, int)` | `int OnMouseMove(unsigned short, int, int)` | 0.79% | 1 | 5 of 5 handlers, proven |

## `CMotionState`, retail `CMotionMgr`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetKinematics(double, double, double, double, double, double, double, double, double, double, double)` | `int Init(double, double, double, double, double, double, double, double, double, double, double)` | 0.47% | 20 | common to the managers, proven |

## `CPreviewState`

8 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `LoadPreviewAssets(CGruntzMgr*, int, int)` | `virtual int Init(CGruntzMgr*, int, int)` | 0.30% | 1 | 8 of 8 overrides of `CState`, proven |
| `ReleasePreviewAssets()` | `virtual void Term()` | 0.40% | 1 | 8 of 8 overrides of `CState`, proven |
| `BeginPreview(int)` | `virtual int OnEnter(int)` | 0.57% | 1 | 8 of 8 overrides of `CState`, proven |
| `AcceptPreviewCommand(int)` | `virtual int OnExit(int)` | 1.34% | 1 | 8 of 8 overrides of `CState`, proven |
| `UpdatePreview()` | `virtual int OnUpdate()` | 0.79% | 1 | 8 of 8 overrides of `CState`, proven |
| `RestorePreviewGraphics()` | `virtual int OnRestore()` | 0.40% | 1 | 8 of 8 overrides of `CState`, proven |
| `HandlePreviewKey(int, int)` | `virtual int OnKeyDown(int, long)` | 1.34% | 1 | 8 of 8 overrides of `CState`, proven |
| `OnLButtonDown(int, int, int)` | `virtual int OnLButtonDown(unsigned short, int, int)` | 0.37% | 1 | 8 of 8 overrides of `CState`, proven |

## `CSBI_GruntMachine`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Initialize(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int, int)` | `int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int, int)` | 0.92% | 1 | common to the managers, proven |

## `CSBI_Image`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetupImage(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int, int)` | `virtual int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int, unsigned long)` | 0.74% | 309 | 7 of 7, proven |

## `CSBI_ImageSet`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetupImage(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int, int)` | `virtual int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int, unsigned long)` | 0.77% | 309 | 7 of 7, proven |

## `CSBI_MenuItem`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetupImage(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int, int)` | `virtual int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int, unsigned long)` | 0.50% | 309 | 7 of 7, proven |

## `CSBI_RectOnly`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Setup(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int)` | `virtual int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int)` | 0.37% | 2 | 7 of 7, proven |

## `CSBI_SideTab`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Initialize(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int, int, StatusSampleMode, int)` | `int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int, int, int, int)` | 0.69% | 1 | common to the managers, proven |

## `CSBI_StatzTabGruntBar`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Initialize(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int, int, int)` | `int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int, int, int)` | 0.37% | 1 | common to the managers, proven |

## `CSBI_WarlordHead`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetupImage(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int, int)` | `virtual int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int, unsigned long)` | 0.37% | 309 | 7 of 7, proven |

## `CSBI_WellGoo`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Setup(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int)` | `virtual int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int)` | 0.27% | 2 | 7 of 7, proven |

## `CStatusBarItem`

1 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Setup(CStatusBarMgr*, CGameWorld*, SbiCommandId, StatusBarTab, RECT, const char*, int)` | `virtual int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, int)` | 0.25% | 2 | 7 of 7, proven |

## `CWarpStoneFly`, retail `CFlyingWarpStone`

3 proven, 0 likely, 0 leads.

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Init(CStatusBarMgr*, int, int, WarpStoneFragment)` | `int Init(CGruntzStatusBar*, int, int, int)` | 0.35% | 1 | common to the managers, proven |
| `Tick(unsigned int)` | `int Update(unsigned long)` | 0.92% | 1 | common to the managers, proven |
| `Draw()` | `int Draw()` | 0.64% | 1 | common to the managers, proven |
