# Cleanup proposals: type names and families from retail's jump table

A second list beside [jump-table-names.md](jump-table-names.md), found the same
way ([the jump table](../../vc5/thunk-order.md)): what to rename to what, with
the slots that prove it. Types stand first: a decorated name holds its types,
so a function that mentions a wrong one cannot fit whatever it is called.

- All members of a family share the text `?Name@` and so the 32-bit state of
  the hash behind it. Trying all 2^32 states finds the signature without
  knowing the name; the name then only has to lead to that state.
- A class name is tested by its constructor, destructor and its `Init`,
  `Term`, `Update`, `Draw`, `Archive`, `Save` and `Load` together.
- **Joint check.** The names below and the large families of the other file,
  put on their slots beside the proven ones, are 1,258 names in one ascending
  order, without an exception.
  That also leaves only 4,041 or 4,042 buckets for retail's table, which is
  12,373 to 12,378 external symbols.

One slot admits a wrong name about once in two hundred. Rows marked *likely*
rest on one slot, or on a search large enough to find some name by chance; they
are listed because the word and the signature say what the function does.

Check a row with `gruntz verify thunk-order --candidates F=<decorated name>`
and remove it when the source has it.

## Classes

| ours | retail | evidence | slots |
| :-- | :-- | :-- | --: |
| `struct CGameObject` | `class CDynamic` | the logic constructors (68 of 68) and dispatchers (74 of 74) | 142 |
| `class CFileMemBase` | `class CArchiver` | every `Archive`, `Save` and `Load` below | 125 |
| `class CAreaMgr` | `class CInitLevel` | constructor, destructor, `Init(int)`, `InitLevel1` to `InitLevel40` | 43 |
| `class CGameWorld` | `class CWap` | `Init` of the status bar items, of `CGruntzStatusBar` and of `CGruntMgr`, the four `LoadObject...` of `CInitLevel` | 17 |
| `class CStatusBarMgr` | `class CGruntzStatusBar` | destructor, `Init(CWap*)`, `Term`, `Update`, `Draw`, `Archive`, `Save`, `Load`, and the parameter of 11 `Init` functions | 19 |
| `class CTileTriggerContainer` | `class CTriggerMgr` | destructor, `Init`, `Term`, `Update`, `Archive`, `Save`, `Load`, `RemoveAll` and the members below | 14 |
| `class CTriggerMgr` (the gruntz on the map) | `class CGruntMgr` | destructor, `Init(CWap*)`, `Term`, `Archive`, `Save`, `Load` | 6 |
| `class CWorldSoundSet` | `class CAmbientSoundMgr` | destructor, `Init`, `Term` and the members below | 13 |
| `class CMinimap` | `class CMiniMap` | `Init(CGruntzMgr*, unsigned long)`, `Term`, `Update`, `Draw` and three mouse handlers | 7 |
| `class CGruntzCmdMgr` | `class CCommandMgr` | destructor, `Init(CGruntzMgr*)`, `Term`, `Archive`, `Save`, `Load`, `AddCommand` | 7 |
| `class CVoiceManager` | `class CVoiceMgr` | destructor, `Init(CGruntzMgr*)`, `Term`, `Reset` and three more | 7 |
| `class CSaveGame` | `class CSaveMgr` | destructor, `Init(const char*)`, `Term`, `Save(char*, int)`, and private `Load`, `Encode`, `Decode` | 7 |
| `class GruntzPlayer` | `class CPlayerSlot` | constructor, destructor, `GetName`, `Term`, `Init(int)`, `Archive` | 6 |
| `struct CNetCmdSlot` | `class CMultiPlayer` | constructor, destructor, `GetName`, `Term`, `Init(CMulti*, CPlayerSlot*, int)`, `Reset`, `Clear` | 7 |
| `class CActionOptionsMenuBar` | `class CActionOptions` | constructor, `Init`, `Term`, `Draw`, `Save`, `Load` | 6 |
| `class CBrickStack` | `class CBrickzLogic` | constructor, `Archive`, `Save`, `Load`, `AddBrick`, `SetTile` | 6 |
| `class CNetSession` | `class CMultiMgr` | destructor, `Init(CGruntzMgr*, CMulti*, CNetMgr*)`, `Term`, `Reset`, `AddPlayer` | 5 |
| `class CGameText` | `class CChatMgr` | destructor, `Init(unsigned long, unsigned long)`, `Term`, `Update`, `RemoveAll` | 5 |
| `class SoundCueRegistry` | `class CSoundMgr` | `CAmbientSoundMgr::Init`, `Init` of the two ambient sounds, `GetSound`, `PlaySound` | 5 |
| `class SoundBuffer` | `class CDirectSoundBuffer` | `Init` of the two ambient sounds, `Add`, `AddPos`, `AddRandom` | 5 |
| `struct GruntIdentity` | `CPoint` by value | `Init` of the four sprites over a grunt | 4 |
| `class CBrickzNodePool` | `class CPathList` | constructor, destructor, `Init(unsigned long)`, `Term` | 4 |
| `class CBrickzCellNodePool` | `class CClosedList` | constructor, destructor, `Init(unsigned long)`, `Term` | 4 |
| `class CAnimationSequence` | `class CAni` | `SetAni` of `CWapX` and `CSprite`, `CAniMgr::GetAni` | 3 |
| `class CMotionState` | `class CMotionMgr` | constructor, destructor, `int Init(...)` of eleven doubles | 3 |
| `class CWwdSpriteObject` | `class CSprite` | `SetAni(CAni*, int)`, the result of `GetNextSprite` | 2 |
| `struct SoundCue` | `class CSound` | `Play(int, int, int, int)`, the result of `GetSound` | 2 |
| `class AnimationRegistry` | `class CAniMgr` | `CAni* GetAni(const char*)` | 1 |
| `struct CLogicRecord`, `class CLogicRecordRegistry` | `class CLogic`, `class CLogicMgr` | `CLogic* GetLogic(const char*)` | 1 |
| `class CDDrawChildGroup` | `class CDynamicMgr` | `CSprite* GetNextSprite()` | 1 |
| `class CRenderBuffer` | `class CVirtPage`, *likely* | `Draw` of `CLevelTimer` and `CMiniMap`, `void Copy(CVirtPage*)`, protected `CPlay::DrawCursor(CVirtPage*)` | 4 |
| `struct ClockInterval` | `class CTimer`, *likely* | `Archive` | 1 |
| `struct CGruntDirectionRecord` | `class CDirection`, *likely* | `Archive` | 1 |

The four registries of the engine prove each other: a class `C<X>Mgr` whose
function `Get<X>` returns a `C<X>*`, for the sound, the animation, the logic
and the sprite. An image registry will follow the same scheme, but no jump
mentions one.

`CCheatMgr`, `CLevelTimer` (10 slots) and `CPreviewState` (9) have their
original names. `CPreviewState` is a `CState`: its functions are the public
virtual ones of that family, `Init`, `Term`, `OnEnter`, `OnExit`, `OnUpdate`,
`OnRestore`, `OnRebuild`, `OnKeyDown(int, long)` and
`OnLButtonDown(unsigned short, int, int)`.

Our `CTriggerMgr` has to become `CGruntMgr` before `CTileTriggerContainer` can
take its name.

## Other types

| ours | retail | where |
| :-- | :-- | :-- |
| `SerialMode`, `LogicTypeId` and the payload of the serialization functions | `int`, `unsigned int`, `long` | `Archive` |
| `LogicTypeId` as a result | `unsigned long` | `GetUserClassType` |
| `SbiCommandId`, `StatusBarTab` | `int` | `Init` of the status bar items |
| `RECT` by value | `CRect` | `Init` of the status bar items; it stays `RECT` in `CTriggerMgr::AddBrickz` |
| `AmbientPoint*` | `POINT*` | `CAmbientPosSound`, `CAmbientSoundMgr::AddPos` |

Sizes, times and counts are often `unsigned long` where we have `int`; the rows
below spell them.

## The common functions

Nearly every manager and every part of one has the same seven functions. Try
them first on any class that is not listed here.

| retail | ours |
| :-- | :-- |
| `int Init(...)` | `Initialize`, `Init`, `Setup`, `SetupImage`, `SetManager`, `SetWorld`, `Allocate`, `SeedForSlot`, `LoadAssets`, `LoadTimerSprite`, `BindToGrunt`, `CreateAndShow` |
| `void Term()` | `Reset`, `Clear`, `Shutdown`, `Teardown`, `Cleanup`, `Free`, `Destroy`, `CloseResources`, `Deactivate` |
| `int Update(unsigned long)` | `Tick`, `UpdateStatusBar`, `UpdateTimedLogics`, `AdvanceMessageTimer` |
| `int Draw()` | `Render` |
| `int Archive(CArchiver*, int, unsigned int, long)` | `SerializeDispatch`, `SerializeFields`, `Serialize`, `SerializeState`, `SerializeGameState` |
| `int Save(CArchiver*)`, `int Load(CArchiver*)` | `Save`, `SaveState`, `Serialize`, `SerializeFields`, `HeaderWrite`, `SavePlayState`; `Load`, `LoadState`, `Deserialize`, `DeserializeFields`, `HeaderRead`, `LoadPlayState` |

`CMotionMgr`, `CPathList` and `CClosedList` have no more than `Init` and
`Term`.

## Families

| ours | retail | slots |
| :-- | :-- | --: |
| `GetTypeTag()` | `virtual unsigned long GetUserClassType()` | 70 of 70 |
| `SerializeDispatch(CFileMemBase*, SerialMode, LogicTypeId, CGameObject*)` of the logics | `virtual int Archive(CArchiver*, int, unsigned int, long)` | 61 of 61 |
| the functions of these four parameters elsewhere, `SerializeFields` of the status bar items among them | the same `Archive` | 30 of 40 |
| the two halves with one `CFileMemBase*` | `int Save(CArchiver*)`, `int Load(CArchiver*)` | 34 of 38 |
| `InitializeArea1Stage1()` to `InitializeTrainingStage4()` | `int InitLevel1()` to `int InitLevel40()` | 40 of 40 |
| `RestoreDisplay()` of the states | `virtual int OnRebuild()` | 9 of 9 |
| `Setup`, `SetupImage`, `Initialize`, `Init` of `CStatusBarItem` and the `CSBI_` classes | one overloaded `int Init(CGruntzStatusBar*, CWap*, int, int, CRect, const char*, ...)` | 11 of 11 |
| `BindToGrunt(GruntIdentity)`, `(GruntIdentity, int)` of `CGruntSelectedSprite`, `CGruntToySprite`, `CGruntHealthSprite`, `CGruntPowerupSprite` | `int Init(CPoint)`, `int Init(CPoint, int)` | 4 of 4 |

The functions without `Archive`, `Save` or `Load` belong to the classes whose
names are missing, except `CTriggerMgr::SerializeSwitchLogic`,
`SerializeTriggerLogic` and `DeserializeLogic`, `CPlay::SerializeHeader` and
the two free functions `GameSerializationCallback` and `SerializeScrollState`.

The tails of `Init` are `int` for `CStatusBarItem`, `CSBI_RectOnly` and
`CSBI_WellGoo`; `int, unsigned long` for `CSBI_Image`, `CSBI_ImageSet`,
`CSBI_MenuItem`, `CSBI_WarlordHead` and `CSBI_GruntMachine`; and longer mixtures
of the two in `CSBI_ImageSetAni`, `CSBI_StatzTabGruntBar` and `CSBI_SideTab`.

## The logics (`CUserLogic`)

| ours | retail | slots |
| :-- | :-- | --: |
| `DispatchXLogic(CGameObject*)` | `int X(CDynamic*)`, X the registered name | 74 of 74 |
| the handler of act "A" | `int Idle()` | 39 of the 51 registered for "A", and 2 for "B" |
| `AdvanceAnim()` of the six candy and cycle animations, `CSingleFrameMessage::AdvanceAnim`, `CGruntPuddle::Idle` | `int Wait()` | 8 of 8 |
| the `Register*` functions of `CInGameIcon`, `CToyPeek`, `CInGameText`, `CCursorSnapSprite`, `CActionArea` | `static void BuildStateMap()` | 5 of 5 |
| `PrepareSave()`, `AfterSave()`, `AfterLoad()`, `AfterLoadReferences()` | `virtual void ArchivePreSave()`, `ArchiveSave()`, `ArchiveLoad()`, `ArchivePostLoad()` | 4 of 4, one each |
| `RecordFrameTick()`, `StepAttackFire()` of `CUserLogic`, `CGrunt` | `int Bump()`, `int Attack()` | 2 of 2 each |
| `LaunchProjectile(PickupType, ...)` of `CProjectile`, `CBoomerang` | `virtual int Init(int, int, int, int, int, int, int)` | 2 of 2 |
| `OnLeaveActiveRegion()` | `virtual void Deactivate()` | 1 |
| `CGruntVoice::HideIndicator()`, `UpdateIndicator()` | `int Idle()`, `int Play()`, *likely* | 1 each |
| `CTeleporter::Begin()` | `int Open()`, *likely* | 1 |
| `CDroppedObject::AdvanceFall()` | `int Dropping()` | 1 |
| `CWapX::ApplyAnimation`, `CWwdSpriteObject::SetAnimation` | `void SetAni(CAni*, int)` | 2 of 2 |

`CInGameIcon::RefreshCell` is `CToyPeek::Update`. The warlord's states are
`Idle`, `Moving`, `Death`, `Panic`, `Joy` and `BattleCry`, each entered by
`Set<State>`.

## The application and the windows

| ours | retail | slots |
| :-- | :-- | --: |
| `InitializeGameWindow()`, `InitializeGameManager()` of `CGruntzApp` | `virtual CGameWnd* OnCreateGameWindow()`, `virtual CGameMgr* OnCreateGameManager()` | 2 of 2, one each |
| `CGameApp::HasWindowAndManager()` | `virtual int IsValid()` | 1 |
| `CGruntzApp::CloseResources()`, `CGruntzWnd::Destroy()` | `virtual void Term()`, `void Term()` | 2 of 2 |
| `CGruntzWnd::CreateAndShow` | `int Init(CREATESTRUCT*, CGameApp*)` | 1 |
| `CGruntzApp::ShowMessage` | `void DisplayMessage(const char*, HWND)` | 1 |

## The level, the triggers and the commands

| ours | retail | slots |
| :-- | :-- | --: |
| `LoadObjectImageResources`, `LoadObjectSoundResources`, `LoadObjectAnimResources` of `CInitLevel`; `LoadObjectResources` stays | `LoadObjectImages`, `LoadObjectSounds`, `LoadObjectAnis`, each `int (CWap*, CRezDir*)` | 4 of 4 |
| `CInitLevel::IsSameWorld(int)` | `int IsSameArea(int)` | 1 |
| `CTriggerMgr::AddBrickStack`, `AddPlayerBrickStack` | `CBrickzLogic* AddBrickz(int, int, int, int, RECT)`, `AddBrickz(int, int, int, int, int)` | 2 of 2 |
| `CTriggerMgr::RemoveBrickStack`, `RemoveIdleLogic`, `RemoveSwitchLogic` | `int RemoveBrickz(CBrickzLogic*)`, `int RemoveTrigger(CTileTriggerLogic*)`, `int RemoveTriggerSwitch(int, int)` | 3 of 3, one each |
| `CTriggerMgr::FindNearbyGiantRock` | `CGiantRockLogic* GetGiantRock(int, int)` | 1 |
| `CBrickzLogic`: `AddTopBrick`, `SetBrickTile` | `int AddBrick(int, int)`, `int SetTile(int)` | 1 each |
| `Execute(CState*)` of the two commands | `virtual int Process(CPlay*)` | 2 of 2 |
| `GetRecordKind()` | `virtual unsigned char GetType()`; `int` fits as well, the code returns a byte | 2 of 2 |
| `ReleasePool()` | `static void FreeAll()`, *likely* | 2 of 2 |
| `CCommandMgr::EnqueueCommand` | `void AddCommand(int, CGruntzCommand*)` | 1 |
| `CMultiMgr::CreateSlot` | `CMultiPlayer* AddPlayer(int, int)` | 1 |
| `CMultiMgr::ResetRound`, `CMultiPlayer::ClearSyncState`, `CVoiceMgr::ResetVoiceSelections` | `void Reset()` | 3 of 3 |
| `CMultiPlayer::ClearDrainAcks` | `void Clear()` | 1 |
| `CSaveMgr::Load`, `EncodeSlots`, `DecodeSlots` | `int Load()`, `int Encode()`, `int Decode()`, all private | 3 of 3 |
| `CVoiceMgr::IsVoiceSlotPlaying`, `PlayGruntVoiceCue` | `int IsVoicePlaying(int)`, `int PlayGruntVoice(CGrunt*, int, int, int, int)` | 1 each |
| `CChatMgr::ClearMessages`, `CAmbientSoundMgr::Teardown` | `void RemoveAll()` | 2 of 2 |

## The sounds

| ours | retail | slots |
| :-- | :-- | --: |
| `CreateAmbientFromKey`, `CreateAmbientFromSound` | `CAmbientSound* Add(X, int, RECT*, int, unsigned long)`, X a `const char*` or a `CDirectSoundBuffer*` | 2 of 2 |
| `CreatePositionedFromKey`, `CreatePositionedFromSound` | `CAmbientPosSound* AddPos(X, int, POINT*, int, unsigned long)` | 2 of 2 |
| `CreateRandomFromKey`, `CreateRandomFromSound` | `CRandomAmbientSound* AddRandom(X, int, RECT*, int, unsigned long, unsigned long, unsigned long, unsigned long, unsigned long)` | 2 of 2 |
| `InitFromKey`, `InitFromSound` of `CAmbientSound` and `CAmbientPosSound` | `int Init(CSoundMgr*, const char*, int, int, RECT*, int)`, `int Init(CDirectSoundBuffer*, int, int, RECT*, int)`, with `POINT*` in the second class | 4 of 4 |
| `CAmbientSoundMgr::Deactivate`, `Stop`, `SetListenerPosition` | `void Term()`, `int StopAll()`, `void SetPosition(int, int)` | 3 of 3, one each |
| `ApplyMasterVolume` of `CAmbientSound`; `SetMasterVolume` of the manager stays | `void SetMasterVolume(int)` | 2 of 2 |
| `SoundCueRegistry::Lookup`, `PlayCueIfElapsed` | `CSound* GetSound(const char*)`, `int PlaySound(const char*)` (`PlaySoundA` after `<windows.h>`) | 2 of 2 |
| `SoundCue::PlayIfElapsed` | `int Play(int, int, int, int)` | 1 |

## The status bar items

| ours | retail | slots |
| :-- | :-- | --: |
| `OnClick`, `OnDoubleClick`, `OnPointerRelease`, `OnPointerDrag` of `CStatusBarItem` | `OnLButtonDown`, `OnLButtonDblClick`, `OnLButtonUp`, `OnMouseMove`, each `virtual int (unsigned short, int, int)` | 4 of 4, one each |
| `BeginMinimapPan`, `EndMinimapPan`, `ContinueMinimapPan` of `CMiniMap` | `OnLButtonDown`, `OnLButtonUp`, `OnMouseMove`, each `int (unsigned short, int, int)` | 3 of 3, one each |
| `CMiniMap::Refresh(int, int)` | `int Update(int, int)` | 1 |
| `CSBI_WarlordHead::SetDisplayState` | `int SetState(int)`, *likely* | 1 |

## The dialogs

The handlers are `protected: afx_msg void`, named by ClassWizard, so each gives
a resource identifier back. Counts are `CBattlezDlg` and `CMultiStartDlg`
together, with the four players numbered from 1.

| ours | retail | identifier | slots |
| :-- | :-- | :-- | --: |
| `OnPlayerTypeSelection0`.. | `OnSelChangeType1`.. (capital C) | `IDC_TYPE1`.. | 8 of 8 |
| `OnPlayerColor0`.. | `OnColor1`.. | `IDC_COLOR1`.. | 8 of 8 |
| `OnMaxGruntzSelection0`.. | `OnSelchangeMaxgruntz1`.. | `IDC_MAXGRUNTZ1`.. | 8 of 8 |
| `OnPlayerNameChange0`.. | `OnChangeName1`.. | `IDC_NAME1`.. | 8 of 8 |
| `OnPlayerNameKillFocus0`.. | `OnKillfocusName1`.. | `IDC_NAME1`.. | 4 of 4 |
| `OnReadyToggle0`.. | `OnReady1`.. | `IDC_READY1`.. | 4 of 4 |
| `OnCustomWorld` | `OnLoadCustom` | `IDC_LOAD_CUSTOM` | 2 of 2 |
| `OnWorldSelectionChange`, `CommitWorldSelection` | `OnSelchangeMaplist` | `IDC_MAPLIST` | 2 of 2 |
| `OnChatSend` | `OnSend` | `IDC_SEND` | 1 |
| `EchoLatencySettings` (the `?` button) | `OnMultihelp` | `IDC_MULTIHELP` | 1 |
| `CCheckpointDlg::OnToggleCheckpointPrompts` ("Do not ask me again") | `OnAgain` | `IDC_AGAIN` | 1 |

The helpers of the two dialogs are public members with the control's word:

| ours | retail | slots |
| :-- | :-- | --: |
| `GetPlayerTypeControl(int)`, `GetMaxGruntzControl(int)` | `CComboBox* GetTypeComboBox(int)`, `GetMaxGruntzComboBox(int)` | 2 of 2 each |
| `GetPlayerNameControl(int)` | `CEdit* GetNameEditCtrl(int)` | 2 of 2 |
| `GetReadyControl(int)` | `CButton* GetReadyCheck(int)` | 1 |
| `GetPlayerTypeSelection(int)`, `GetMaxGruntzSelection(int)` | `int GetType(int)`, `int GetMaxGruntz(int)` | 2 of 2 each |
| `SetPlayerTypeSelection(int, int)`, `SetMaxGruntzSelection(int, int)` | `void SetType(int, int)`, `void SetMaxGruntz(int, int)` | 2 of 2 each |
| `SetPlayerName(int, const char*)` | `void SetName(int, char*)` | 2 of 2 |
| `SetPlayerColor(int, ColorTint)` | `int ChangeColor(int, int)` | 2 of 2 |
| `HandlePlayerNameChange(int)` | `void HandleNameChange(int)` | 2 of 2 |
| `CBattlezDlg::ReadPlayerName(int)` | `void HandleNameKillfocus(int)` | 1 |

`CBattlezDlg::OnPaint` does not exist: the function the message map leads to is
MFC's inline `CWnd::OnPaint()` (`?OnPaint@CWnd@@IAEXXZ` fits its slot), which
`ON_WM_PAINT` names when the dialog declares none.

## Not found

What was tried, so that nobody repeats it. A name outside the word lists (the
identifiers of Monolith's sources, MFC and our tree, and an English dictionary,
136,000 words together) cannot be found this way.

| what | tried |
| :-- | :-- |
| the class `CBattlezAiController` | 400 thousand million names of up to four words on `Archive`, `Save`, `Load`, constructor and destructor, and on any four of the five |
| the class `CGruntDirectionData` | the same way on four slots, 90 thousand million names |
| the classes `CGameStats`, `CWarpStoneFly`, `CAniPlayer` | 10 to 20 thousand million names each on two or three slots; what fits makes no sense |
| `CResourceNameEntry`, `CResourceNameList`, `CKeyedNode`, `CKeyedList`, `CMenuTree`, `CMoviePlayer`, `CFecFile`, `CChatBox`, `CInputState`, `CLightFxMgr`, `CGruntPaletteTable`, `CFileLog` | too few slots: many names fit and none stands out (`CFecMgr` fits both slots of `CFecFile`) |
| `CGameLevel`, `CLevelPlane`, `CImageSet` | only functions whose own names are unknown mention them |
| `StepBehavior(char*)`, `FinalizeStep(char*)`, which frame `ProcessState` | 50 million names of two words, 200 million of three, with six parameter types |
| `EncodePacket`, `DecodePacket`, `Allocate` of the commands | 50 million names, two slots each |
| the eight palette builders of `CMiniMap` | numbered names of up to three words, and the area names |
| `CommitLatencySelection`, `CBattlezDlgCustom::OnDblclkCustomMapList`, `CBattlezDlgColors::OnOkCommand`, `GetPlayerColorControl`, `PaintPlayerColorControls` | control words of the resource script and the word lists |
