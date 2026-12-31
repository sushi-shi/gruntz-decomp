# Cleanup proposals: names retail's jump table gives back

The order of retail's incremental jumps tests a function's whole decorated name
([the jump table](../../vc5/thunk-order.md)). Each row below was found by trying
word lists and signatures on every class that overrides one virtual, or
repeats one member: the proposed name fits the slot of **all** of them, ours
fits few or none. One slot admits a wrong name about once in two hundred, so
four or more slots settle a name and three are strong. Rows with two slots are
the only sensible name among some 24,000 tried.

Check a row with `gruntz verify thunk-order --candidates 'CState::EnterState=?OnEnter@CState@@UAEHH@Z'`,
which reports the whole family, and again with `--class` after the change.
Remove a row when the source has it. Several names can hash alike in every
class (`Exit` and `Init` do), so the meaning still has to agree.

The types are the ones the decorated name spells. An enum of ours where the
row has `int` makes the name a miss as well, so adopting a row means taking
its types too, or keeping the enum and knowing that the slot stays wrong.

## The game states (`CState` and its overrides)

| ours | retail | slots |
| :-- | :-- | --: |
| `LoadGameAssetNamespaces(CGruntzMgr*, int, int)` | `Init`, same types | 11 of 11 |
| `ReleaseResources()` | `Term()` | 11 of 11 |
| `GetStateId()` returning an enum | `int GetType()` | 11 of 11 |
| `EnterState(GameStateId)` | `int OnEnter(int)` | 10 of 10 |
| `LeaveState(GameStateId)` | `int OnExit(int)` | 10 of 10 |
| `Render()` | `int OnUpdate()` | 11 of 11 |
| `RestoreGraphics()` | `int OnRestore()` | 9 of 9 |
| `CompleteLevel()` | `int OnNextLevel()` | 4 of 4 |
| `PauseGame()`, `ResumeGame()` | `int Pause()`, `int UnPause()` | 2 of 2 each |
| `LoadLevel(int, int)` (`CPlay`, `CMulti`) | `int SetLevel(int, int)` | 2 of 2 |
| `OnKeyDown`, `OnKeyUp`, `OnChar` with `(int, int)` | `(int, long)` | 9 of 9, 2 of 2, 3 of 3 |
| `OnLButtonDown`, `OnLButtonUp`, `OnRButtonDown`, `OnRButtonUp`, `OnMouseMove` with `(int, int, int)` | `(unsigned short, int, int)` | 10, 2, 4, 2 and 3 of as many |
| `OnLButtonDblClk`, `OnRButtonDblClk` | `OnLButtonDblClick`, `OnRButtonDblClick`, `(unsigned short, int, int)` | 3 of 3, 2 of 2 |

`RestoreDisplay` (9 slots) is not found.

## The application, manager and window

| ours | retail | slots |
| :-- | :-- | --: |
| `HandleCommand(int, GruntzCommandId, int)` of `CGameApp`, `CGameMgr`, `CGruntzApp`, `CGruntzMgr` | `int OnCommand(unsigned short, unsigned int, long)` | 4 of 4 |
| `HandleWindowCommand` of `CGameWnd`, `CGruntzWnd` | `int OnCommand(unsigned short, unsigned int, long)` | 2 of 2 |
| `PreDispatchMessage(unsigned, unsigned, long)` of the windows | `OnMessage`, same types | 2 of 2 |
| `IsActive()` of `CGameMgr`, `CGruntzMgr`, `CState` | `int IsValid()` | 3 of 3 |
| the mouse handlers of the windows with `(unsigned, int, int)` | `(unsigned short, int, int)`, and `...DblClick` | 2 of 2 each |

## The logics (`CUserLogic`)

| ours | retail | slots |
| :-- | :-- | --: |
| `FireActivation(int)` | `void ProcessState(unsigned int)` | 52 of 52 |
| `static RegisterActs()` | `static void BuildStateMap()` | 32 of 32 |
| `AdvanceMotion()` | `void Move()` | 3 of 3 |
| `UpdateMovement()` of `CUFO`, `CPathHazard`, `CRainCloud` | `int Moving()` | 3 of 3 |
| `GetDisplayedValue(CGrunt*)` | `protected: virtual int GetValue(CGrunt*)` | 4 of 4 |
| `SwitchDown()`, `SwitchUp()`, declared private | `int SetDown()`, `int SetUp()`, public | 4 of 4, 2 of 2 |
| `Activate()`, `OnObjectRemoved()` | `void Create()`, `void Term()` | 2 of 2 each |
| `AdvanceAnimation()` | `int Hit()` | 2 of 2 |
| `OnGruntContact(int, int)` | `int HandleCollision(int, int)` | 2 of 2 |

What `ProcessState` and `BuildStateMap` say of the design: the registered
"acts" are a logic's states, and the table is its state map. `GetTypeTag` (70
classes) and `SerializeDispatch` (61) are not found; with either, the class of
the file or the enum in the signature can be proven too.

## The status bar items (`CStatusBarItem`)

| ours | retail | slots |
| :-- | :-- | --: |
| `Reset()` (also of `CMapMgr` and `CGruntzMapMgr`) | `void Term()` | 11 of 11 |
| `Render()` | `int Draw()` | 10 of 10 |
| `Refresh(int)` | `int Update(unsigned long)` | 10 of 10 |

## The network commands (`CGruntzCommand`)

| ours | retail | slots |
| :-- | :-- | --: |
| `UnusedCommandQuery()` | `int Term()` | 3 of 3 |
| `Recycle()` | `void Free()` | 2 of 2 |

## The dialogs

`DoDataExchange` (6 of 6), `OnInitDialog`, `OnOK` (2 of 2 each), `OnDrawItem`,
`OnMeasureItem` (3 of 3 each) and `CMultiStartDlg::OnTimer` keep their names and
are `protected`, in the sections ClassWizard writes.

## Single slots with the right name

`CPlay::LoadLevelSounds`, `LoadGameSounds`, `LoadLevelImages`, `LoadGameImages`
and `DrawCustomLevelBanner` fit as `protected` members and not as public ones:
five of one class against one expected by chance.
