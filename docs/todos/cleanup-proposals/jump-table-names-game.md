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

The class and type names of this section are applied (`CDynamic`, `CWap`, `CVirtPage`, `CInitLevel`, ... and `int` for every enum in a fitting signature). They were found by
putting `Init`, `Term`, `Update`, the window handlers and the constructor or
destructor under millions of class names made from the words of the game and of
Monolith's sources; the names below are the only sensible ones left.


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

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `OnMusicMuteEnd()` | `void OnMidiMute()` | 0.99% | 11 | lead |
| `SetTileHandle(int, int, int)` | `void ChangeTile(int, int, int)` | 0.20% | 21 | lead |

## `CGrunt`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `ReapplyLoopSoundParams()` | `void RestartLoopingSounds()` | 0.69% | 26 | lead |

## `CPlay`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `UpdateWorldFixedSteps()` | `virtual int UpdateLogic()` | 0.67% | 10 | lead |
| `ExecuteCommand(unsigned char, char, char, short, short, char, unsigned char)` | `int ProcessPlayerCommand(unsigned char, char, char, short, short, char, unsigned char)` | 0.52% | 17 | `UpdateCommand` fits as well, lead |
| `AddLevelGruntz()` | `int AddEnemyGruntz()` | 0.35% | 29 | lead |
| `OnStatusBarDockChanged(StatusBarDock, StatusBarDock)` | `int OnStatusBarMove(int, int)` | 1.16% | 5 | lead |

## `CMulti`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `PollSession()` | `int ReceiveMessages()` | 0.82% | 30 | `CMultiMgr` has the same member, lead |

## `CStatusBarMgr`, retail `CGruntzStatusBar`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `ResetWidgets(int)` | `void ClearItemList(int)` | 0.67% | 20 | lead |
| `BuildGameTabContent()` | `int AddGameTabItems()` | 0.27% | 48 | lead |
| `FinishResourcePlacement(int, int)` | `void OnPlacedItem(int, int)` | 0.59% | 4 | `OnItemDrop` fits as well, lead |

## `CTriggerMgr`, retail `CGruntMgr`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `FindAtPixel(int, int)` | `CGrunt* GetGruntInTile(int, int)` | 0.84% | 13 | lead |
| `CollectLevelWarpStone(int, int)` | `void GetWarpStoneLetter(int, int)` | 0.15% | 78 | lead |
| `BeginLevelFinish(FinishLevelReason)` | `void DoVictory(int)` | 0.79% | 17 | lead |

## `CAreaMgr`, retail `CInitLevel`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Reset()` | `private: void Clear()` | 0.30% | 17 | lead |

## `CNetSession`, retail `CMultiMgr`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Poll(int)` | `int ReceiveMessages(unsigned long)` | 0.20% | 4 | `CMulti` has the same member, lead |
| `AdvanceTick()` | `int AdvanceFrame()` | 0.97% | 10 | lead |
| `AllPeerWindowsReached(int)` | `int ArePeerWindowsReached(int)` | 0.64% | 2 | lead |

## `CVoiceManager`, retail `CVoiceMgr`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `PlayVoice(int, int, int, int, int)` | `int PlayWarlordVoice(int, int, unsigned int, int, int)` | 0.69% | 16 | lead |

## `CWorldSoundSet`, retail `CAmbientSoundMgr`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `CreateAmbientFromKey(const char*, int, RECT*, int, int)` | `CAmbientSound* Add(const char*, int, RECT*, int, int)` | 0.25% | 1 | lead |
| `Resume()` | `void Restart()` | 0.99% | 4 | lead |

## Free functions

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `ReadMenuOptionsDialog(HWND)` | `void ReadMenuOptionsDialog(HWND)` | 0.35% | 1 | our own name, lead |

