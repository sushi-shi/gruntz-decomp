# globals: what the review of the global data leaves open

## Names of `.bss` globals, for the names lane

All are leads: the name fits retail's order and reads right, and others would
fit as well. Windows are buckets, ends included.

| unit | ours | candidate | bucket | window |
| :-- | :-- | :-- | --: | :-- |
| `compconai` | `g_battlezClaimTarget` (one `CPoint`) | `g_ptClaimTile` | 658 | 424..1023 |
| `compconai` | `g_battlezWandUseChanceDenominator` | `g_nWandUseChance` | 985 | 424..1023, behind the point |
| `compconai` | `g_battlezClaimSearchActive` | `g_bSearching`, `g_bClaimActive` | 270, 137 | 87..385 |
| `gruntzmgr` | `g_areaPitDeath` | `g_nTileDeath` | 358 | 147..385 |
| `gruntzmgr` | `g_attractStateCount` | `g_nAttractScreens` | 870 | 855..879 |
| `gruntmgr` | `g_curPlayer` | `s_nCurPlayer` (`g_nCurPlayer` does not fit) | 149 | 87..385 |
| `gruntzapp` | `g_errorText` | `s_szError` | 156 | 87..385 |
| `multidialogs` | `g_dropInPlayerName` | `g_sDropIn` | 30 | 0..69 |
| `splashstate` | `s_titleName` | `m_sTitleName` | 287 | 87..385 |
| `screenpos` | `g_screenShakeDelayRemainingMs` | `g_nScreenShakeDelayLeft` | 762 | 718..867 |
| `fortresslogic` | `s_alert` of `SetPanic` | 14 of 36 words fit, among them `s_notifyString`, `s_strAlert`, `s_default` | | 773..1018 |

- `screenpos`: `g_serializedScrollReservedFirst` and `...Second` stand side by
  side like `g_lastScrollX` and `...Y`. Two names that end in `X` and `Y` hash to
  neighbouring buckets, so a pair of coordinates is the first thing to try.
- `sf`: none of the sixteen walked names has a neighbour that is proven, so no
  window bounds them.

## Pointers to a manager with a name of ours

Shogo and Blood II, Monolith's games of 1997 and 1998, name every global
pointer to a class of their own `g_p...`, and the five to a manager `g_p` and the
class without its `C`. By that habit:

| ours | class | would be | retail's order |
| :-- | :-- | :-- | :-- |
| `g_directDrawMgr` | `CDirectDrawMgr` | `g_pDirectDrawMgr` | tests nothing: alone in its object |
| `g_netMgr` | `CNetMgr` | `g_pNetMgr` | tests nothing: zero-initialised |
| `g_inputMgr` | `CDirectInputMgr` | `g_pDirectInputMgr` | tests nothing: zero-initialised |
| `g_gameplayInput` | `CControlMgr` | `g_pControlMgr` | tests nothing: zero-initialised |
| `g_saveDlgSaveGame`, `s_loadDlgSaveGame` | `CSaveMgr` | `g_pSaveMgr`, `s_pSaveMgr` | tests nothing: zero-initialised |
| `g_multi` | `CMulti` | `g_pMulti` | both fit (296 and 324 in 87..385) |
| `g_currentMulti` | `CMulti` | | `g_pMulti`, `g_pCurMulti` and `g_pCurrentMulti` do not fit; ours does |

`GameRegMfcPtr.h` declares the one pointer `g_pGruntzMgr` and is named for the
name it had; `GruntzMgrPtr.h` would say what it holds.

## Linkage

- The number of external symbols asks for no more statics
  ([exact-link.md](../exact-link.md), *External symbols*). If the joint check of
  the jump table is right, some 20 are missing. The 24 statics of `SF.cpp`
  compile alike as globals; nothing says that they were.

## Declarations

- `FindAvailablePlayerColor`, `SetPlayerColorAvailable`, `IsPlayerColorAvailable`,
  `ResetPlayerColorAvailability`, `GetColorName` and `GetDifficultyName` are
  defined in `PlayerSlot.cpp` and declared in `Play.h`. They belong in
  `PlayerSlot.h`.
- `RezSync.h`, `TraitorMode.h` and `CurPlayer.h` are headers of ours for globals
  of `GruntzMgr.cpp` and `GruntMgr.cpp`. Their contents belong in the owners'
  headers.
