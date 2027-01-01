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

## `CGruntzMgr`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `XorLiveObjectFlags(int)` | `void ToggleDrawFlags(unsigned long)` | 0.10% | 6432 | lead |
| `GetRect(U2@*)` | `RECT GetViewRect()` | 0.17% | 624 | likely |
| `DebugJumpLevel()` | `int DoJumpLevelDialog()` | 0.15% | 543 | the `Do` dialogs, lead |
| `RestoreMusicVolumeIfActive(int)` | `void OnRestoreMusic(int)` | 0.22% | 600000 | lead |
| `CountActivePlayers(int)` | `int GetNumPlayersPlaying(int)` | 0.12% | 765 | lead |

## `CBootyState`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `UpdateGruntSprintAnimation()` | `int UpdateRunningGruntz()` | 0.12% | 30472 | the pair; `Init` and `Update` as in the other three, proven |
| `PickGruntSprintStartPosition(GruntDirection, int*, int*)` | `GetRandomStartPoint(QAEXHPAH1@Z)` | 0.20% | 3108 | lead |

## `CBattlezAiController`, retail `CCompConAI`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `EnterDefenderMode(CGrunt*, PickupType)` | `int SetMode(CGrunt*, int)` | 0.29% |  | lead |

## `CMulti`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SendPlayerIdMessageTo(CNetPlayerNode*, NetMsgId, int)` | `int SendToPlayer(CPlayer*, unsigned long, unsigned long)` | 0.17% | 7400 | two overloads; `CPlayer`, likely |
| `HandleSystemMessage(DPMSG_GENERIC*, int)` | `int HandleMessage(DPMSG_GENERIC*, unsigned int)` | 0.12% | 810 | lead |
| `OnPlayerLeft(int)` | `int RemovePlayer(unsigned long)` | 0.34% | 672 | lead |
| `SendGameConfig(CNetPlayerNode*)` | `int SendGameSettings(CPlayer*)` | 0.34% | 300 | `SendGameData` fits as well, lead |
| `SendVersionCheck(CNetPlayerNode*)` | `void SendVersionInfo(CPlayer*)` | 0.22% | 300 | `CPlayer`, likely |

## `CPlay`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `DrawDebugStatsFull()` | `void DisplayDebugInfo()` | 0.05% | 1016 | lead |

## `CSaveGame`, retail `CSaveMgr`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `SetMagic()` | `private: void SetGamePerfect()` | 0.07% | 744 | `CStatsMgr::IsGamePerfect`, likely |

## `CMapMgr`

| ours | retail | chance | tries | support |
| :-- | :-- | --: | --: | :-- |
| `Clip(const RECT*)` | `void SetClipRect(CRect*)` | 0.12% | 534 | likely |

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
