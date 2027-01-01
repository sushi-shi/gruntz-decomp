# Cleanup proposals: level-map

Changes this lane found but could not make, because they reach files of other
lanes, rename files or join units. "Jump table" is the test of
`gruntz verify thunk-order`; a percentage is the chance that an unrelated name
fits the slot.

## Names from the jump table that reach other files

| ours | retail | slot | chance | other files |
| :-- | :-- | :-- | --: | :-- |
| `struct BrickzNode` | `struct PATHNODE` | seven members of `CMapMgr` | 0.02 to 1.3 each | `Brickz.h` |
| `CMapMgr::AllocGrid` | `BOOL Init(unsigned long, unsigned long, void (*)())` | 0x9ea60 | 0.3 | `BrickzLoad.cpp` |
| `CGruntzMapMgr::BuildCellAttributes` | `BOOL Init(unsigned long, unsigned long)` | 0x810f0 | 0.6 | `BrickzLoad.cpp`, `Play.cpp` |
| `CLevelPlane::SetCell` | `void CPlane::SetValue(int, int, unsigned long)` | 0x77dc0 | 0.2 | many |
| `CLevelPlane::GetTileHandle` | `unsigned long CPlane::GetValue(int, int)` | 0xd53a0 | 0.3 | many |
| `CLevelPlane::SnapToTileCenter` | `POINT CPlane::Align(int, int)` | 0x311e0 | 1.0 | many |
| `CGameLevel::ActivateVisibleObjectsOnMainPlane` | `BOOL CWorldMgr::ActivateObjects()` | 0xcedf0 | 0.3 | `Play.cpp` |
| `CGameLevel::DeactivateDistantObjectsOnMainPlane` | `BOOL CWorldMgr::DeactivateObjects()` | 0xcee10 | 0.6 | `Play.cpp`, `DDrawSurfaceMgr.cpp` |
| `CGameLevel::PointInBounds` | the free `BOOL PtInRect(RECT*, int, int)` | 0x6b330 | 0.2 | the Grunt files |

- `PATHNODE` is certain: 733,000 type names were tried, the next best fits
  three slots. The seven member names in `MapMgr.h` are in the tree already and
  fit once the struct is renamed.
- `CPlane` and `CWorldMgr` are likely, not proven. Neither class has a
  constructor or destructor among the game's objects, so the test that
  convicts a class name is not available. Each rests on two or three members.
- `CWorldMgr::DeactivateObjects` and `ActivateObjects` have no better pair
  among about 30,000 class names. `LookupTile` (0x82600) fits neither class
  name and gave no name back among 130,000.
- `0x9eca0` `FindPath`, `0x9f010` `ExpandNeighbor`, `0x81e10`, `0x82030`,
  `0x82250`, `0x853f0`, `0x75a40` and `0x77790` of the map manager, `0xa3a20`,
  `0xa3b50` and `0xa9660` of the small map, and `0xde420` and `0xde590` of the
  preview state keep our names, which do not fit. `BOOL ShowNextPreviewScreen()` fits 0xde420 as a private
  member, but the function returns nothing in its bytes.

## GameLevelMove.cpp

`GameLevelMove.cpp` is compiled with `/Ob2` like `GameLevel.cpp`: the profile
`cpp-ob2` stands in `config/units.toml`. Under it cl 5.0 expands every function
below a cost of 175 on its own and still emits its body, which is what retail
shows: `ResolveRightX`, `ResolveLeftX`, `ResolveBottomY` and `ResolveTopY` are
expanded in the four `MoveStep` functions and stand there as bodies as well.
Measured here, then taken back because the file is not this lane's:

- give the unit `cpp-ob2`;
- delete the four `Backtrack*` copies and their declarations in `GameLevel.h`
  and call the `Resolve*` functions;
- include `<Gruntz/GameLevelInline.h>`, call `AxisProbe` where `PROBE_TILE`
  stands, and use `ScreenX`, `ScreenY`, `SetScreenX` and `SetScreenY` for the
  object's position (the accessor calls decide which probes are expanded).

Every `MoveStep*` and `Resolve*` function is exact with it; `BroadPhase` falls
to 99.50 from a load order. `LevelPlane.cpp` is probably `/Ob2` as well: the
trial moved only `Save`, 100 to 99.98. The game's own units are not: 59 of 66
functions that move get worse.

`GruntMgr.cpp` (two sites) and `Play.cpp` still use `PROBE_TILE` and
`PROBE_TILE_VIA_HANDLE`. `AxisProbe` is private and would become public. Not
measured. The two macros go with the last user.

## Accessors and headers

- The position of an object (`m_screenX`, `m_screenY`) had accessors:
  `CDynamic` needs four inline members, then `ScreenX`, `ScreenY`,
  `SetScreenX` and `SetScreenY` of `GameLevelInline.h` and the status bar's
  `SetSpriteScreenX` and `SetSpriteScreenY` go.
- `CLevelPlane::GetTileHandle` is an inline body in `GameLevelInline.h`, which
  only the level code includes: `CheckFooting` is exact with the call and 92.3
  without it. It belongs in the class header `DDrawMgr/DDrawWorkerHost.h`
  together with the other inlines of the tile trigger lane ("One set of
  inlines for the tile of a cell"); alone it takes `CTileTriggerLogic::Toggle`
  from 100 to 97.9 (88.2 when the two `Direct` lookups of
  `LevelCollisionInline.h` call it), because the budget runs out at another
  place. Retail keeps the body in the play state's object, ours in the
  level's.
- `ImageSets.h`: `CTileImageSet` belongs before `CGameLevel` and the three
  derived classes behind it; that gives retail's order of bodies in
  `GameLevel.cpp`. `gruntz walls emission --unit gamelevel` shows two backward
  steps today.
- `Demo.cpp` spells out `CGameLevel::SetScrollPosition`.
  `CGruntzMgr::RecomputeViewScale` sets a region size and calls
  `MainPlaneNotify` three times in a row: three calls of one inline member for
  each size.
- The region sizes (`LevelDims`) and the grid cell sizes (`i32[2]`) are each a
  `SIZE`; `LevelPlane.cpp`, `GruntzMgr.cpp` and `CWwdSpatialMgr::Init` read
  them.
- `InitLevel(int)` is declared in `Play.h`; it belongs in `InitLevel.h`, which
  names it as a friend already. `SpawnList.h` and `SpawnListInline.h` hold
  `CSetList` and `CSetInfo`: `SetList.h`.
- `LevelPreview.h` holds one constant: its class stands in `PreviewState.h`,
  and one of the two headers is enough.
- `RecycleCells` of `CGruntzMapMgr`, the two functions of `PlayInline.h` and
  the loops in `BattlezMapConfig.cpp` (288, 1695, 1710) give the coordinates
  of a `CPtrArray` back to the pool: one `RecycleCoordArray(CPtrArray&)`
  beside `RecycleCoordList` in `CoordPool.h`.

## Names and enumerators of other files

- `WwdFlags` has no name for bit 4, which `DispatchMove` tests to take
  `ApplyMove` in place of the platform moves. The list's candidate
  `WWD_PLANE_FLAG_X_WRAPPING` is a plane flag and wrong here.
- `CMapMgr::m_attrMgr` is the `CWap`: `m_world`. `CGruntzMapMgr::m_arr` holds
  the cells around an exit for the time of one call: `m_exitCells`.
  `m_reserved90` is saved and never read.
- `g_pAreaMgr` is `g_pInitLevel`: it points at the one `CInitLevel`.
- `MainPlaneNotify`, `NotifyAllPlanes`, `VisitVisible` and `AxisProbe` of
  `CGameLevel` say `UpdateActiveRegionSizes`, `ResolveColorKeys`, `Draw` and
  `GetTileAttribute`; the verdicts are in the list.
- White and black pyramids may be swapped. The tile attributes of nine demo
  levels put the timer switch next to the white pyramid (tiles 243 to 246) and
  switch C next to the black one (217, 218, 249, 250), and every colour table
  of the small map paints the first pair dark grey (0x37) and the second near
  white (0xd7).
- `BridgeTileId` and `TileCollisionKind` disagree: tile 257 is
  `BRIDGETILE_WATER_UP` and has the attribute `TILEKIND_WATERBRIDGE_DOWN`, and
  so on for 257 to 260 and 263 to 266; the small map paints 257 as a bridge and 258 as water.
