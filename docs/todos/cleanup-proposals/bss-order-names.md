# Cleanup proposals: names of globals from retail's `.bss` order

The compiler places a unit's uninitialised globals by a hash of their names
([data layout](../../vc5/data-layout.md)), so the address of a global bounds
the hash of the name it had. The rows below were found by trying word lists
against those bounds. The sister lists for functions and classes are the
`jump-table-names` files of this folder.

How to read the tables:

- `bucket`: where the proposed name hashes (0 to 1,023).
- `window`: the buckets its proven neighbours leave open, ends included.
  `chance` is the window's share of 1,024, or for a family the share of random
  stems that put **all** its members in order.
- `tries`: how many names at least as plausible were looked at.
- `proven`: many slots, or a family whose tries times chance is far below 0.01.
  `likely`: tries times chance up to about 0.03. `lead`: more than that. The
  name fits and reads right, but so would another; do not rename for it alone.

Check a row with `gruntz verify bss-order --unit U --candidates OURS=NAME ...`,
giving the nine direction letters and the other proven names of the unit in the
same call: the verb's windows are only as good as the neighbours' names. Remove
a row when the source has it.

## Header statics

`GruntDirStatics.h`, in 106 units. The eight letters are the whole names,
without any prefix.

| ours | original | bucket | status |
| :-- | :-- | --: | :-- |
| `s_gruntDirEast` | `E` | 69 | proven |
| `s_gruntDirNorth` | `N` | 78 | proven |
| `s_gruntDirSouth` | `S` | 83 | proven |
| `s_gruntDirWest` | `W` | 87 | proven |
| `s_gruntDirNorthEast` | `NE` | 385 | proven |
| `s_gruntDirNorthWest` | `NW` | 403 | proven |
| `s_gruntDirSouthEast` | `SE` | 406 | proven |
| `s_gruntDirSouthWest` | `SW` | 424 | proven |
| `s_gruntDirCenter` | `None` | 424 | lead |

- The state maps of the logics (next section) stand among the nine and bound
  them: `E` to `W` in 17..139, `NE` in 383..398, `NW` and `SE` in 398..410,
  `SW` in 421..430.
- 490,824 prefixes, each with the letters and with 16 other sets of endings
  (`East`, `EAST`, `Right`, row and column digits, ...), were tried against
  these bounds. Ten fit. The empty prefix is one; the others are `d3dx`,
  `RAS1_DRV_OBJ_M_`, `b1ba5`, `Nobuyuki` and the like.
- The centre hashes to 421..424. Of 63 words for "middle", "none" and "stay"
  only `None` does. It shares the bucket of `SW` and stands in front of it, as
  the name declared later does. Chance 0.4%.

`MainMenuBuilder.h` or whichever header the menu state and the menu builder
share (see [cleanup-menus.md](cleanup-menus.md)): `g_versionRect` and
`g_menuTextRect` are two copies of one `static CRect`. Window 0..69 (6.8%):
`s_rcVersion` (59), the first name tried. Lead.

## Class statics

**`m_stateMap` is a public static member of each logic.** Proven for 49 of the
51; the other two, `CCursorSnapSprite` and `CStatusBarSprite`, stand alone in
their units. Of 245,411 identifiers (Monolith's sources and our tree) it is the
only one that puts all 169 neighbouring pairs in the 15 other units in order;
of 4,000 picked at random the best reaches 151.

| ours | original |
| :-- | :-- |
| `CActRegPool<CX>::s_table` | `static zDArray<int (CUserLogic::*)()> CX::m_stateMap`, public |

The same test proves the rest of the decorated name: with `protected` or
`private`, with `CUserBase` for `CUserLogic`, with a `void` handler, or with
another array class at least 26 pairs fail. Done for the fortress, marker and
candy logics; still to do for `CInGameIcon`, `CToyPeek`, `CInGameText`,
`CGruntVoice`, `CVoiceTrigger`, `CProjectile`, `CTimeBomb`, `CGrunt`,
`CObjectDropper`, `CDroppedObject`, `CDroppedObjectShadow`, `CExplosion`,
`CParticlez`, `CCursorSnapSprite`, `CStaticHazard`, `CToobSpikez`,
`CWarpStonePad`, `CTileTriggerTransition`, `CTileTriggerSwitch`, `CBrickz`,
`CCheckpointTrigger`, `CTileTrigger`, `CLightFx`, `CActionArea`,
`CGruntPowerupSprite`, `CGruntToySprite`, `CGruntHealthSprite`,
`CGruntSelectedSprite`, `CSpotLight`, `CRollingBall`, `CKitchenSlime`,
`CPathHazard` and `CStatusBarSprite`.

| ours | proposed | evidence | status |
| :-- | :-- | :-- | :-- |
| `CGruntzSingleCommand::s_freeList`, `CGruntzMultiCommand::s_freeList` | `m_freeList` | 234 and 986 as a public member (285 and 433 as a private one) in 87..385 and 424..1023; chance 17%; the `m_` of `m_stateMap`. Our name fits too | lead |
| `CSplashState::s_titleName` | `m_sTitleName` | 287 in 87..385, chance 29%, first try | lead |

## `GruntzMgr.cpp` (0x245168 to 0x24556c walked)

Every slot of this range is known, also those our tree defines in other files
(last section), so each neighbour counts.

| ours | proposed | bucket | window | chance | tries | status |
| :-- | :-- | --: | :-- | --: | --: | :-- |
| `g_debugGruntRow` | `g_nGRow` | 96 | 87..98 | family | | proven |
| `g_debugGruntToy` | `g_nGToy` | 133 | 98..385 | family | | proven |
| `g_debugGruntPlayer` | `g_nGPlayer` | 147 | | family | | proven |
| `g_debugGruntRadius` | `g_nGRadius` | 420 | 406..424 | family | | proven |
| `g_debugGruntTool` | `g_nGTool` | 473 | 424..1023 | family | | proven |
| `g_debugGruntColor` | `g_nGColor` | 485 | | family | | proven |
| `g_debugGruntColumn` | `g_nGCol` | 879 | | family | | proven |
| `g_debugGruntAiType` | `g_nGAIType` | 996 | | family | | proven |
| `g_gruntzWinApp` | `theApp` | 98 | 96..133 | 3.7% | 1 | proven, the name AppWizard writes |
| `g_debugGruntMoveLeft`, `...Top`, `...Right`, `...Bottom` | one `RECT g_rcGMove` | 993 | 977..996 | 2.0% | 2 | likely; `g_rcGRect` (889) if `g_nHazardDeath` is wrong |
| `g_areaHazardDeath` | `g_nHazardDeath` | 977 | 879..996 | 11% | 1 | likely, with `g_rcGMove` |
| `g_profileTextLine1` to `8` | `g_sDebug1` to `8` | 840..855 | 485..879 | 0.6% | 4 | likely |
| `g_areaPitDeath` | `g_nTileDeath` | 358 | 147..385 | 23% | 2 | lead |
| `g_buteMgr` | `g_ButeMgr` | 723 | 485..840 | 35% | 1 | lead; `g_buteMgr` does not fit |
| `g_msgScratch` | `g_szMsg` (684), `g_szBuf` (499) | | 485..840 | 35% | 2 | lead |
| `g_areaNames` | `g_strAreaNames` | 761 | 485..840 | 35% | 7 | lead |
| `g_screenShakeAmplitudeX`, `g_screenShakeAmplitudeY` | `g_nScreenShakeXMax`, `g_nScreenShakeYMax` | 415, 472 | 406..420, 424..473 | 0.13% | 40 | lead |
| `g_screenShakeMinDelayMs`, `g_screenShakeMaxDelayMs` | `g_nScreenShakeDelayMin`, `...DelayMax` | 773, 787 | 485..840, in order | 8.3% | 8 | lead |

- **The eight `g_nG` names** are the labels of the dialog `DEBUG_GRUNTTYPE` word
  for word (`Player:`, `Tool:`, `Toy:`, `AI Type:`, `Col:`, `Row:`, `Radius:`,
  `Color:`) behind one prefix, `G` for grunt. Of 749,176 other prefixes 19 put
  all eight in order: `bAllocate`, and 18 short ones like `nAmp` and `lLcd` that
  lead the hash to the same state as `g_nG`. Of 340 million two-word prefixes 542
  do, none of them a phrase that fits the dialog.
- **The rectangle.** The four edges stand in the order left, top, right,
  bottom, which is the layout of a `RECT`; as four names behind `g_nG` or
  `g_nGMove` they would stand in another order. The dialog's group is called
  `Move Rect`.
- **The screen shake.** `CPlay::DoScreenShake` gives the words, and both pairs
  have one form. Of 25,200 pairs that differ in the axis only, 34 fit.
  `g_nScreenShakeTimeMin` (547) and `...TimeMax` (713) fit as well, but not
  behind `g_ButeMgr`.
- **The leads agree.** `g_szMsg`, `g_ButeMgr`, `g_strAreaNames`, the two delays
  and `g_sDebug5` stand in this order together.
- **The text lines.** Retail's order is 5, 6, 7, 8, 1, 2, 3, 4. Names that
  differ in the last digit have it only where a bucket bit turns between 4 and
  5; 228 of 38,899 prefixes do that inside the window. `Debug` with `g_s`,
  `g_str`, `g_sz` and `g_cs` are four tries.

Windows for the globals still without a name, for a later search:

| ours | window | note |
| :-- | :-- | :-- |
| `g_logFile` | 485..840 | 787..840 if the leads in front of it hold; no plain name with `Log` or `Debug` is there |
| `g_attractStateCount` | 855..879 | it counts the `TITLE%d` screens; 700 names with `Title`, `Screen`, `Attract`, of which `g_nAttractScreens` (870) reads best |
| `g_coordPool`, `g_cfgWord` | 879..996 | 977..993 if `g_nHazardDeath` and `g_rcGMove` hold |

## `VideoConfig.cpp`: the options as the dialog found them

**File statics with the stem `Org`.** Proven: nine members in order, one of
them in a window of 1.9%. Of 1,045 million consistent ways to spell the nine
(70 stems, 22 pairs of type prefixes, spellings of each option) 16 fit, and
this one is the plainest: the words are those of the registry keys, two of them
shortened. About 65,000 spellings are as plain, at a chance of 2 in 100 million each.

| ours | original | bucket |
| :-- | :-- | --: |
| `g_savedScrollSpeed` | `s_nOrgScrollSpeed` | 105 |
| `g_savedSoundVolume` | `s_nOrgSoundVolume` | 304 |
| `g_savedEasyMode` | `s_bOrgEasy` | 324 |
| `g_savedSoundEnabled` | `s_bOrgSound` | 389 |
| `g_savedVoiceVolume` | `s_nOrgVoiceVolume` | 510 |
| `g_savedResolutionMode` | `s_nOrgRes` | 569 |
| `g_savedMidiVolume` | `s_nOrgMusicVolume` | 691 |
| `g_savedMusicEnabled` | `s_bOrgMusic` | 834 |
| `g_savedVoiceEnabled` | `s_bOrgVoice` | 1007 |

`g_unusedMusicEnabledSnapshot`, the second copy of the music flag, hashes to
87..105. Nothing with `Music`, `Midi` or `Ambient` stands out
(`s_nOrgMidiPlaying` is the nearest).

The eight window handles behind them follow in definition order and say nothing
about their names. Ours are wrong by the resource: 1133 (`g_optHwndMusic`) is
the sound switch, 1137 (`g_optHwndSpeech`) the music switch.

**The naming style.** These nine and the `g_nG` family agree: `s_` for a file
static, `g_` for a global, then `n` for a number or `b` for a flag, then plain
words. `s` for a `CString` and `rc` for a rectangle rest on the likely rows.
Try it first elsewhere.

## Other units

Leads, except the one marked likely: these units have one or two open windows
each, and most are wide.

| unit | ours | proposed | bucket | window | chance | tries |
| :-- | :-- | :-- | --: | :-- | --: | --: |
| `dirsurf` | `g_rUp`, `g_gUp`, `g_bUp`, `g_rDown`, `g_gDown`, `g_bDown` | `g_dwLeftShiftR`, `G`, `B`, `g_dwRightShiftR`, `G`, `B` (*likely*) | 490..722 | 427..1023, in order | 0.03% | 96 |
| `dirsurf` | `g_lut16` | `g_pal16` | 439 | 427..490 | 6.2% | 18 |
| `multistartdlg` | `g_multiState` | `g_pMulti` or `s_pMulti` | 324, 298 | 87..385 | 29% | 3 |
| `netlobbydialogs` | `g_dropInPlayerName` | `g_sDropIn` | 30 | 0..69 | 6.8% | 2 |
| `gruntzapp` | `g_errorText` | `s_szError` | 156 | 87..385 | 29% | 1 |
| `gruntzplayer` | `g_playerColorAvailable` | `s_bColorFree` | 316 | 87..385 | 29% | 16 |
| `cmdscrollapply` | `g_lastScrollX`, `g_lastScrollY` | `g_nLastScrollX`, `g_nLastScrollY` | 756, 757 | 424..1023 | 17% | 2 |
| `customworlddialog` | `g_customLevelPath`, `g_infoLevelName`, `g_selectedLevelName` | `s_sFile`, `s_sInfo`, `s_sName` | 616, 870, 1022 | 424..1023, in order | 3.3% | 3 |
| `bootystateactivate` | `g_bootyStatLabels` | `g_sStatLabels` | 98 | 87..385 | 29% | 3 |
| `savegamedialogs` | `g_previewMgr` | `g_pDibMgr` | 282 | 87..385 | 29% | 3 |
| `imagepolyclip` | `g_warpU`, `g_warpV`, `g_rasterEdgeR`, `g_warpUStep`, `g_warpVStep`, `g_rasterEdgeL` | `g_u`, `g_v`, `g_Right`, `g_uStep`, `g_vStep`, `g_Left` | 153..586 | in order | 1.6% | 84 |

## Initialisers the order contradicts

A definition with `= 0` follows all others in the unit, in definition order. It
decides nothing about the code, but the source is wrong:

| unit | change |
| :-- | :-- |
| `gruntzmgr` | no initialiser: `g_attractStateCount`, `g_areaHazardDeath` (they stand among the walked names) |
| `gruntzmgr` | `= 0`: `g_curDlg`, `g_gruntDestruction`, `g_gruntCreation`, `g_gooPuddlez`, `g_traitorMode`, `g_monolithOverlayVisible`, `g_debugDisplayFlags`, `g_explosionz`, `g_resolutionChanged`. They stand behind `g_gameReg = NULL`, where only 28 buckets are left for 36 globals |
| `videoconfig` | no initialiser: the nine `Org` statics and `g_unusedMusicEnabledSnapshot` |
| `multi` | `= 0`: the scalars from 0x248ce0 to 0x248d14. The last six (`g_sessionListHwnd` to `g_ackThrottleDeadline`) are each used by one function and stand in the order of those functions, so they are probably statics inside them |
| `dsnderr`, `dinmgr2error` | `= FALSE` on the four flags: with `ddrawmgrerror` and `netmgrerror` four units have log, message box, beep, debugger in the order of the setter's parameters |
| `netmgrerror` | `= ""` on `g_szCode` and `g_szMsg`, which stand behind the flags |
| `imagepolyclip` | no initialiser on the scalars in front of `g_rasterEdgeL`, unless the four vertex arrays have one |
| `ehctdt` | `= 0` on `zErrHandler::ndh`: it stands behind `dl` against the order of the two names |

## Globals inside another object's block

Each stands between two globals of the object named here, so that object
defines it:

| global | defined in | belongs to |
| :-- | :-- | :-- |
| `g_screenShakeAmplitudeX`, `g_screenShakeAmplitudeY` | `CmdScrollApply.cpp` | `GruntzMgr.cpp` |
| `g_logFile` | `LevelRezPath.cpp` | `GruntzMgr.cpp` |
| `g_cfgWord` | `Multi.cpp` | `GruntzMgr.cpp` |
| `g_backView` | `CmdScrollApply.cpp` | `Play.cpp` |
| `g_playerColorAvailable` | `Play.cpp` | `GruntzPlayer.cpp`, its only user |

Those of `GruntzMgr.cpp`'s zero-initialised tail are in
[cleanup-shell.md](cleanup-shell.md) and [cleanup-menus.md](cleanup-menus.md).

## Not found

| what | tried |
| :-- | :-- |
| `g_lastColours`, `g_lastDiffs`, `g_lastMaxGruntz` (registry keys `LastColour%d`, `LastDiff%d`, `LastMaxGruntz%d`) | the keys' words with 47 prefixes, singular and plural. `g_nLastColours` (31) and `g_nLastDiffs` (816) fit, `g_nLastMaxGruntz` (590) does not |
| `g_bootyCheatMessages`, 385..403 | 112 names with `Cheat`, `Cheatz`, `Booty`, `Message` |
| `g_saveBuf`, 0..69 if `SerialObjectFactory.cpp` defines it | 100 names with `Reserved`, `Extra`, `Save`, `Data` |
| the fonts (`g_tinyFont` to `g_smallFont`) | 40,000 spellings; 1.0% fit and none is plain |
| `g_attribsText`, `g_attribsLength`, `g_dwRectsText`, `g_dwRectsLength` | 524,000 spellings, 0.4% fit. Each pair is used by one dialog procedure and may be static inside it |
| the SoundFont globals (`sfselectdevice`) | no proven name in the unit bounds them |
| the statics inside functions (`s_musicVariant`, `s_scrollSpeedRange`, `s_alert`, `s_buf`, `s_clip`, the packets of `Multi.cpp` and `NetSessionMgr.cpp`) | their hash holds the function's name and signature too, and neither part is proven for any of them |
