# Proposals: the prelude of the game project

## The missing inline bodies are in `GruntzMgr.h`, not in the prelude (applied)

A function of MFC's own headers has a fixed place in the prelude's stream, so a
header added behind `afxwin.h` cannot bring one in front of a function of the
unit. Compiled with `afxext.h`, with the OLE headers and with the database ones as
well, `battlezdlg`, `chatmgr` and `gruntzmgr` have the same functions out of place.

`GruntzMgr.h` reads the headers of its managers now, in the order of retail's
destructors and in front of `State.h`, and `ChatMgr.cpp` reads `GruntzMgr.h`:

| in front of | retail needs | before | now |
| :-- | --: | --: | --: |
| `RenderInputText` (`chatmgr`) | 67,712 | 17,646 | 86,407 |
| `~CState` (`gruntzmgr`) | 77,172 | 39,802 | 63,643 |
| `DoDataExchange` (`battlezdlg`) | 139,002 | 88,180 | 111,691 |

Backward steps: `chatmgr` 1 to 0, `gruntzmgr` 6 to 4; `battlezdlg` 1 to 2 and `grunt` 3
to 4. In the linked image 98 items of `.text` were out of order and 93 are.

## The order of the headers in the prelude (`MotionMgr.h` applied)

What retail's places say about `include/Gruntz/StdAfx.h`, each compiled:

| order of the prelude | backward steps, game units | exact | `~CGameMgr` from its window |
| :-- | --: | --: | --: |
| as it was | 32 | 2,424 | +148,184 |
| `Wap32.h` directly behind MFC | 32 | 2,424 | +33,725 |
| `Wap/Wap.h`, `Wap/Dynamic.h`, `Gruntz/MotionMgr.h` behind `ButeMgr.h` | **30** | 2,425 | +148,306 |
| both, and `RegMgr.h` behind `Wap32.h` | 31 | 2,425 | +33,789 |
| `ButeMgr.h` and `Wap32.h` behind the logic headers | 32 | 2,424 | +148,064 |

- **`MotionMgr.h` stands behind the class of `CSprite` and in front of `UserLogic.h`** (applied). Retail has
  `CSprite::SetAni`, `~CMotionMgr`, `CMotionMgr::SetMaxStep`, `CUserLogic`'s constructor in
  this order behind `grunt`, and `CMotionMgr`'s constructor in front of `CUserLogic`'s in
  `serialobjectfactory`. A step goes in `grunt` and one in `gruntbehavior`, no function
  leaves 100 and one score moves (`OpenActionOptionsMenu`, 99.85 to 100).
- **`Wap32.h` stands in front of `ButeMgr.h`.** Nothing but `gruntzmgr` tells. Directly behind
  MFC it is 33,725 bytes too late, and no order of the eight brings it nearer: only
  MFC's 217,844 bytes are in front of it then. So the rest is missing in `GruntzMgr.cpp`'s own
  stream, 33.7 to 33.9 KB in front of `GetRezPath`, of which 13.5 KB in front of `State.h`.
- **`ButeMgr.h` stands in front of the logic headers**: `grunt` wants `CSprite` as late as it can be.
- `RegMgr.h` (418 bytes) and `WapSerializationInline.h`: no function tells.
- **The prelude lacks bytes in front of `CSprite::SetAni`.** It stands behind the last function of
  `Grunt.cpp`, which begins at 325,958 in ours; `SetAni` is at 303,919. So 22.0 KB more, or 17.2
  with `Wap32.h` in front. `afxext.h` gives 15.2, unused inline members of the engine's classes any number.
- `CTileTrigger` and `Coord` are not in the prelude; `CTimer` is, behind `CMotionMgr`.

## The files that do not read `GruntzMgr.h`

25 are left. None is decided. Four keep a function of the prelude (`edit_attribs`
`CButeMgr::Parse`, `winapicdrom` `~CRegMgr`, `battlezdefenderstep` `handle_inl`, `actionarea`
`CUserBase` and what follows), the other 21 none. Each was compiled with the header in
front of its own: some 12,000 names and 74 KB more, no function in another place, no
score moved. The four functions lie from 251,749 on in the prelude, and the units end
at 169,679 at most with the header.

## Guard bytes: more static members in front

The number in a guard byte's name counts them
([the counter](../../../docs/vc5/data-layout.md#which-name-is-hashed)). So many more
than ours fit retail's order of `.bss`, of 0 to 250:

| unit | guards | more than ours |
| :-- | --: | :-- |
| `tiletrigger` | 6 | 57, 117, 126 |
| `hazardlogic` | 4 | 57, 64 to 67, 117, 124 to 127, 134, 135, 194, 195 |
| `gruntindicatorlogic` | 4 | 58, 65 to 68, 118, 125 to 128, 135, 136, 195, 196 |
| `gruntvoice` | 2 | 63, 70 to 73, 80, 81, 123, 130 to 133, 140, 141, 190 to 193, 200, 201 |
| `visualandmarkerlogic` | 8 | 128, 129, 188, 189 |
| `fortresslogic` | 11 | 133, 134, and 9 of 275 pairs stay wrong |
| `butemgr` (a library) | 5 | 5, 65 |

- **What it leans on.** In the six game units the neighbours are `E`, `N`, `S` and `W` of
  `GruntDirStatics.h`, which are not proven names, and `m_stateMap` of a class. With
  other names of the same shape the numbers move together (to 16 to 37, or 217 to
  237). In `butemgr` they are the `defVal` of each getter.
- `afxext.h` would give 43, with `afxdisp.h` 48, with the OLE headers 96, with the
  database ones 103 or 112. None fits one of these units. `afxext.h` and `afxole.h` are
  not 129 together: the second reads the first.
- Two static members in each logic class instead of one would fit as well. Units
  moved at random reach 12 to 14 of 18 under the same search, so the shape of
  the difference is not shown, only that ours has too few.

## The count of names

No count stands out. 506 random ones behind MFC's headers give 2,391 to 2,424 exact
functions of 2,567 (mean 2,409.5), ours 2,401 and `afxext.h` 2,420, which 5.7% of the
random ones reach. Five sets of headers were tried, so that is no evidence.
