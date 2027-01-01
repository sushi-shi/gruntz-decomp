# link-residue: what the linked image still says about the source

Measured with `gruntz link --matched`
([as if every function matched](../../../docs/tooling/exact-link.md#as-if-every-function-matched)).
The image is retail's, every byte: with retail's code in the functions that are
below 100 nothing is left that the link line or an object decides. The sections
below read the rows of `config/exact/link-marks.tsv`, each of which stands for
something the source does not say yet, and
[what is inferred](#objects-that-leave-no-boundary) in the list of objects.

Three names in applied source are ours, and only the thing they name is proven:
`CConInfo::Init` (the third exception state of `CConMgr::AddCon`), and `result`
and `bFound` in `StartUpPrompt` (eight bytes of locals in front of the cursor).

## The `order` rows that name a function

What each says, by the rule of
[comdat-order.md](../../../docs/vc5/comdat-order.md#functions-the-first-one-needed-in-the-order-of-the-bodies):
of the functions that are needed the one whose body comes first is written
next. Nothing here was edited.

| unit | function | what retail's place says |
| :-- | :-- | :-- |
| `serialobjectfactory` | `CGruntDirectionData` constructor | defined in front of the destructor |
| | `CTileTrigger`, all members | the class is not in the prelude: its bodies stand between `CTileTriggerSwitch`'s and `CBrickz`'s, so it is defined in a header between the two, constructor first |
| | `CMotionMgr`, `CUserLogic` constructors | `MotionMgr.h` stands in front of `UserLogic.h` in the prelude |
| | `CMovingLogic` | constructor, `GetUserClassType` and a written destructor in the class body, in this order; `FinalizeStep` behind the class |
| `battlezdlg` | `CWnd::OnPaint`, `BeginModalState`, `EndModalState` | the next section |
| `compconai` | `CUserLogic::GetScreenPos`, `CGrunt::IsAtSavedScreenPos` | inline members from a header near the front of the unit: bodies between 16 and 55 KB, neither in the prelude nor in `CompConAI.cpp` |
| | `CMapMgr::Clip` | `HandleUnitContact` (below 100) is the first function that calls it out of line; in ours only `RouteToNearbyPickup` does. Goes with that function |
| | `CPlane::Align`, `CDynamicMgr::NextSpriteChild` | behind the template instances of the unit, in front of `_zdvec::get`: inline members of the prelude's headers |
| `creditsstate` | `CArray<PLAYLISTINFOSTRUCT *>` | instantiated in front of `CVirtPage::Copy`, which is therefore an inline member from the prelude and not a function of `CreditsState.cpp` |
| `grunt` | `PlaySelectionVoice` | in front of `CSprite::SetAni`, which the prelude has 1,889 bytes too early for it |
| | `CMotionMgr` members | as above: `MotionMgr.h` in front of `UserLogic.h` |
| | `CTimer::Archive` | behind the prelude's functions: defined in the prelude, behind `CUserLogic`, and not in a header of the unit |
| `gruntbehavior` | `SetExit`, `Exit` ... | `CGrunt::Exit` to `FinishActiveAction` is one block behind the vcall thunk |
| | `PtInRect` | behind `CWapX::SetAni`: a function of the prelude's last headers, not of `Globals.h` read by the unit |
| `gruntmgr` | `Coord::Coord(int, int)` | not in the prelude: in front of `CMapMgr::CellFlagsAt` |
| | `IsCellPassable` | in front of `CGruntzMgr::GetMapMgr`: its header is read in front of `GruntzMgr.h` |
| | `CMapMgr::ComputeCellFlags` | in front of `CPlane::SetValue`: `MapMgr`'s header in front of `Plane.h` |
| `gruntzmapmgr` | the block to `Archive` | `CWorldMgr::LookupTile` stands behind it: inline in the prelude, not in a header of the unit |
| `gruntzmgr` | the default constructor closure of `CPtrList` | an inline body between `CMapMgr::IsCellClear` and `CGruntzMapMgr::Term` is the first to make an array of lists |
| | `CRect::SetRect`, `CRgn` | the next section |
| | `CPlay` | destructor, `GetType`, `UnusedPlayQuery`, `GetGameFrameNumber`, `OnMouseMove` in the class body in this order |
| `multi` | `CNetMgr` destructors | `~CNetMgr` is inline in `NetMgr.h` and not a function of `Multi.cpp` |
| | `GetSessionName` | inline in `Multi.h`, in front of `GetPlayerName` |
| `play` | `CTriggerMgr::~CTriggerMgr` | `TriggerMgr.h` in front of `GruntzStatusBar.h` |
| | `CImage` | `IsValid`, `GetType`, `FlipHorizontal` and `FlipBoth` are defined in the class body (the deleting destructor follows them) |
| `dynamic` | `CLogic` deleting destructor | the header has no inline constructor of the class: the first body that stores the vtable is `~CLogic` in `Dynamic.cpp`, and the deleting destructor stands with it |
| `wap` | 50 members from `CWapObj` to `CAniMgr` | `CArchiver` stands behind them in the unit's headers, in ours in front |
| `dynamicmgr`, `aniadvancecursor` | | `AniFrameRecord.h` and the inline half of `CAniAdvanceCursor` behind `RenderState.h` and `Dynamic.h`; `CAniFrameRecord` in front of `CImageSet` |
| `worldmgr` | `CWorldMgr`'s inline members | in front of the tile image sets': `WorldMgr.h` in front of `ImageSets.h` |
| `plane` | `CWwdGridIter`, `CPlane` | `~CWwdGridIter` in the class body; `CPlane`'s three members behind `CWwdSpatialMgr` |
| `wwdgrid` | `CLTList<WwdRegion>` | constructor and destructor behind everything else: instantiated at the end of the file, from a header of templates whose bodies stand outside the class |
| `netmgr` | one literal | the file's name is used in front of the first thing defined, by a macro in front of the first function |

## How long were the original files?

Retail's place of a function from the precompiled header says how many bytes
of bodies stood in front of it in the unit, not how many lines
([measured](../../../docs/vc5/comdat-order.md#behind-a-precompiled-header-two-streams-one-comparison)):
a line number costs 4 bytes more from line 128 on, and blank lines on top of a
unit move its functions by 278 bytes in the median and 750 at most.

The rows that name a function of MFC's own headers bound the bytes firmly, for
those headers stand first in any prelude:

| unit | retail has | in front of | ours has in front | retail at least | missing | all lines can give |
| :-- | :-- | :-- | --: | --: | --: | --: |
| `battlezdlg` | `CWnd::OnPaint` (129,815) | the constructor | 110,955 | 129,815 | 18,860 | 322 |
| `battlezdlg` | `CWnd::EndModalState` (139,002) | the deleting destructor | 111,320 | 139,002 | 27,682 | 322 |
| `gruntzmgr` | `CRgn::~CRgn` (77,172) | `CState::~CState`, in a header | 63,643 | 77,172 | 13,529 | 242 |

So no row is evidence about the length of a file: no number of comment and
blank lines comes near. What is missing is in the headers that the units read
behind the prelude: inline members that retail does not use leave no other trace.
The headers of the managers, read by `GruntzMgr.h` in retail's order, took up
about half of it, and all of it in `chatmgr`.

The rows of the other units compare with functions of our own headers in the
prelude, whose offsets depend on what the prelude holds. They say order, not
bytes.

## Objects that leave no boundary

An object whose functions are all packaged, without an initialiser or data of
its own, leaves its bytes in the image and no boundary. Only the `Rich` block
counts it ([what is counted](../../../docs/vc5/linker-flags.md#the-count-of-objects)):
retail's link had 1,057 objects without a signature, and ours has as many.

**What the count can and cannot show.** It is one sum. A wrong boundary and a
missing one cancel out, and the image is retail's with any other set of cuts of
the same number that the library search allows. So it confirms a rule that is
applied everywhere, and no single cut.

**Parted by a sibling build**, each in another order than retail's:

| object | in retail behind | in the sibling |
| :-- | :-- | :-- |
| `userlogic` | `logiceventdispatch` | `CMovingLogic::Move` (0xaccb0) between the two in the Get Medieval of 1998-04-29 |
| `zbitsetdt` | `ptlook`, in front of `zbitsetassign` | `extend` (0xdbd20) behind it in the Claw of 1997-07-13 |
| `zbitsetct` | `zbitsetparse` | ten objects of zTools between them in Get Medieval; the literal `" ,-"` in front of `defcap` says the same in retail |
| `bitarray` | `zbitsetadd` | 0x970 and 0xa30 apart in Claw and Get Medieval |

**Inferred**, seven boundaries: the library's other files have one class each, or
one function each in zTools, and cut there every object is pulled in retail's
order by a request of its own. No sibling parts them:

- `zbitsetassign` from `zbitsetparse`, `zbitsetwrite` from `zbitsetread`;
- `fileimagesurface`, `ddrawoverlaysurface`, `ddrawprimarysurface` and
  `ddrawzbuffersurface` from one another;
- `transientpixel` from `transientimage`;
- `menuitem` from `animatedmenuitem`.

`StdAfx.cpp`'s object is inferred as well
([why](../../../docs/vc5/linker-flags.md#the-link-line)).

**What could stand in for one of the seven.** Each changes nothing but the count:

- `getcwd` in `CustomWorldDialog.cpp`, whose alias `OLDNAMES.LIB` would add. The
  file has the old spelling `chdir`. In `FecMgr.cpp` alone it is refuted: the demo
  of 1998-12-05 has no `FecMgr`, and its count is short by that object,
  `SmackMgr` and the twelve members of `smackw32.lib`, and by no other.
- A file for the constructors of the faders' seven `CFader...Init` classes. They
  stand behind `CFader`, and the search allows a cut in front of each of the
  first four. The last four are together in any case, so this is no file for
  each class.

**Refuted**: cuts that send a member elsewhere (`dynamic` at `CLogic`, `filemem`
at `CFileMem`, `wwdspatialmgr` at `CWwdSpatialMgr`, `basehash` at `CBaseHash`,
`dsndmgsr` at `SoundStream`, `dprintf` at `dprintfinittype`, `gamemgr` at
`WaitKeyEdge`, `dirpal` at `ClearSystemPalette`); `wwdgrid` at `CWwdGridIter`,
because the list template that `CWwdGrid` needs stands behind the iterator;
`soundmgr` at `ConfigurePrimaryFromSound`, because `CSound`'s inline members,
which the loaders need, stand behind `FindSoundKey`; and `rezhash` at a class,
because the surviving `rezhash.cpp` holds all of them.

## Storage nobody reads

The `room` rows of the unused storage are of two kinds.

- **Behind the last variable of 25 objects: a second uninitialised section.**
  What retail has there fits no length of a longer last variable (an object's
  free fifth would grow with it). It fits, to the byte, a piece of its own behind
  the object's `.bss` and its free fifth, 8-aligned: 128 bytes in `attract`, `battlezswitchstep`, `checkpointdlg`, `edit_rects`,
  `gruntbehavior`, `gruntcombat`, `gruntzmapmgr`, `hazardlogic`, `multi`,
  `multihelpdlg`, `multiplayer`, `objectdropper`, `play`, `playerslot` and
  `winapicdrom`; 24 or 32 bytes in `battlezdlg`, `chatbox`, `commandmgr`,
  `config_audio`, `fortresslogic`, `gruntbehavior`, `gruntmgr`, `gruntzmgr`, `multi`,
  `multidialogs`, `multiplayer`, `multistartdlg`, `play`, `playassetload` and
  `playerslot`. Of the 14 units that include `Multi.h` ten are in the second
  list, so that one comes from a header of the network game. cl writes such a
  section for an uninitialised thing that is a COMDAT: a `static` with a zero
  initialiser in an inline function. But the linker keeps one copy of a COMDAT,
  and retail has one in every object. None of sixteen forms tried gives a second
  section that is not a COMDAT, so what it was is open. With a free fifth of its
  own the contents would be 104, 24 and 20 bytes.
- **Inside the walk: unused statics.** 4,096 bytes behind `g_chatMessage`
  (four more packets of its size), 1,279 behind `NetLobby::g_sessionFlag`, 1,028
  and 1,161 in `multimgr`, 1,088 in `multiplayer`, 68 behind
  `g_staticSampleBytes`, and the single words behind `g_cfgWord`,
  `g_disableAudio`, `g_connectMulti`, `g_backView`, `g_sfDevice`, `g_pApp`,
  `s_minScrollSpeed` and `zMinErr::ef`. The word-sized ones can be a variable of
  eight bytes that only its first half is read of. No row shows a length of ours
  that is wrong: nothing of ours is longer than retail's, and no array with a
  known element size gets a whole number of elements.

## Names of uninitialised variables

Of the 126 `bss` rows 55 are names, 43 rooms and 28 guard bytes (the number of
declarations in front). The names were searched before ([bss-order-names.md](../../../docs/todos/cleanup-proposals/bss-order-names.md));
new here, all leads:

| ours | fits | window | chance | tries |
| :-- | :-- | :-- | --: | --: |
| `g_battlezWandUseChanceDenominator` | `g_nWandUseChance` (985) | 915..1023 | 11% | 11 in that style |
| `g_battlezClaimTargetCol`, `...Row` | `g_nClaimTileCol` (741), `g_nClaimTileRow` (1016); `g_nTileCol` (641), `g_nTileRow` (902) | 424..1023, rising, in front of the wand's | 17% | 15 |
| `g_battlezClaimSearchActive` | `g_bSearching` (270), `g_bClaimActive` (137) | 87..385 | 29% | 15 |
| `g_curPlayer` | `s_nCurPlayer` (149); `g_nCurPlayer` does not fit | 87..385 | 29% | 2 |
| `g_screenShakeEndTime` | `s_nScreenShakeEnd` (641), `s_dwScreenShakeEndTime` (631) | 424..661 | 23% | 12 |
| `g_serialCounter` | `s_nSyncCount` (810), `s_nSerialCounter` (851) | 575..1023 | 44% | 11 |

`g_nClaimTileRow` (1016) and `g_nWandUseChance` (985) exclude each other:
the wand's variable stands behind the row's.
