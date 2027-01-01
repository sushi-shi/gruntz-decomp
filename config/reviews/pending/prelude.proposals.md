# Proposals: the prelude of the game project

Nothing in the source was changed. These replace the last paragraph of "How long
were the original files?" in `docs/todos/cleanup-proposals/link-residue.md`.

## The missing inline bodies are in `GruntzMgr.h`, not in the prelude

A function of MFC's own headers has a fixed place in the prelude's stream, so a
header added behind `afxwin.h` cannot bring one in front of a function of the
unit. Compiled with `afxext.h`, with `afxole.h`, `afxodlgs.h` and `afxdisp.h`, and with
`afxdb.h` and `afxdao.h` as well, the three units have the same functions out of place.
`CGameMgr`'s in `gruntzmgr` goes further back: `Wap32.h` stands behind MFC's headers.

| unit | retail needs in front | ours | `GruntzMgr.h` as it is | and with its managers |
| :-- | --: | --: | --: | --: |
| `chatmgr`, `RenderInputText` | 67,712 | 17,646 | 63,990 | 86,246 |
| `gruntzmgr`, `~CState` | 77,172 | 39,802 | (read) | 63,482 |
| `battlezdlg`, `DoDataExchange` | 139,002 | 88,180 | (read) | 111,225 |

- **`ChatMgr.cpp` reads `GruntzMgr.h`.** It is one of 26 files of the project that do
  not in ours. This alone closes 46,344 of the 50,066 bytes.
- **`GruntzMgr.h` reads the headers of the managers**, in front of `State.h`. The
  managers' destructors stand in retail in this order, which is the order of their
  headers: `SaveMgr.h`, `CommandMgr.h`, `GruntMgr.h`, `GruntzMapMgr.h`, `VoiceMgr.h`,
  `CheatMgr.h`, `AmbientSoundMgr.h`, `ChatMgr.h`, `DinMgr2/DirectInputMgr.h`,
  `MidiMgr/MidiMgr.h`. In place of the four of them that it reads today, behind
  `SpriteRefTable.h`, and `State.h` behind them, two of the six backward steps of
  `gruntzmgr` go; with the include in `ChatMgr.cpp` all of `chatmgr` is in retail's order.
- That trial has 2,410 exact functions in the 128 units (2,404 without): 15 more, 9
  fewer, which is what any other count of names gives. The order is its evidence,
  not the score.
- **`Wap32.h` stands earlier in the prelude.** Retail has `~CGameMgr` between `GetRezPath`
  and `Term`, 185,061 and 185,283 in our unit; it is at 333,921 of our prelude. Directly
  behind MFC's headers it would be at 219,686, by arithmetic and not compiled, and the
  unit would then lack 34.4 to 34.6 KB in front of it.
- `gruntzmgr` still lacks 13.7 KB and `battlezdlg` 27.8 KB. Inline members that
  retail never uses leave no trace, so this can stay open.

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
