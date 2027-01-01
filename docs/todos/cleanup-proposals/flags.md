# Proposals of the flags lane

The settings of each project are in `docs/vc5/project-settings.md` and
`config/units.toml`. What follows needs source files, which this lane did not
touch. "Measured" means compiled from a copy outside the tree.

## Units that are several objects

With a precompiled header cl writes the inline members of an object's header
classes behind its last plain function. Such a group in the middle of a unit is
the end of an object.

| unit | the objects | the group that ends the first |
| :-- | :-- | :-- |
| `soundmgr` (`SoundMgr.cpp`) | `CSoundMgr` up to 0x1586db; `CSound` from `LoadFromWave` (0x1586e0): `Sound.cpp` | `CSound::IsValid`, its deleting destructor, `~CSound` |
| `wwdgameobject` (`WwdGameObject.cpp`) | `CSprite` and `CDynamic` up to 0x151eab; `CImageSet` from `Unload` (0x151eb0): `ImageSet.cpp` | the six members of `CLogic`, `IsValid` to `Unload` (0x151d60 to 0x151eab), which are inline in `Logic.h` and not `.cpp` definitions |
| `ddrawsurfacepair` (`DDrawSurfacePair.cpp`) | up to `CAni::DeleteAll`; `CDDrawPaletteRegistry` from 0x165810; from `CArchiver::SetName` (0x165e30) on | `CAniFrameRecord`'s two destructors; the four of `CDDrawPaletteResource` |
| `anirecord` (`AniRecord.cpp`) | `CAniFrameRecord`; `CDDrawPaletteResource` from 0x168ea0 | `CStringArray::GetAt` |

- **Measured**: with the four units cut at these places, and the archives
  below, the replay of the library search gives retail's arrival order for all
  122 units (but for the three findings main has today). So the cuts agree with
  a second, independent order.
- By class there are more files in them: `CSprite` and `CDynamic`; the transient
  draw list, `CVirtPage`, the front page, `CRenderState`, `CLogic`,
  `CLogicMgr`, `CAni`; `CFileMem` and the transient items; in
  `wwdgameobjectrender` `CWwdDotObject` and `CWwdGameObject`. No order of
  functions proves these.

## The archives

Since the helpers lane the objects ask for each other as retail's did, and most
boundaries of `config/link_archives.tsv` that rested on order are gone.
**Measured**: this plan of 23 archives in place of 29 gives the same arrival
order and the same image, byte for byte.

- `DDrawMgr.lib` takes `anon09`: `0x13e050-0x148ce0`.
- `anon12` to `anon18` are two archives: `0x1504d0-0x1588f0,0x1915c0-0x193080`
  and `0x1588f0-0x169000`. The boundary is behind `CSound`: only the object of
  `CSoundMgr` asks for it, so it arrives last in its library, and retail has the
  pages behind it. With `Sound.cpp` a file of its own neither today's boundary
  (0x1591e0) nor one archive for both gives the order.
- `wwdgrid` can be in any archive in front of the second one.
- `anon10` and `anon11` stay two, and neither joins its neighbours.
  `RegMgr`/`RezMgr`, `anon21`/`CryptMgr`, `ButeMgr`/`dibmgr` and
  `NetMgr`/`anon26` cannot be told from one by order; their settings and
  classes differ.
- Main's own three findings (`pixeltileimageset`, `recttileimageset`,
  `gamelevelmove`) come from the order of the tile image sets in `gamelevel`'s
  object: `CRectTileImageSet` is asked for in front of `CPixelTileImageSet` in
  retail. `ImageSets.h` and the class order are in `level-map.md`.

## Folders and names

- The world framework is two libraries of its own (`anon12` to `anon18`, 20
  units) in `src/DDrawMgr`, `src/Gruntz`, `src/Image` and
  `src/Wwd`. In `src/DDrawMgr` belong `DIRSURF`, `DDRAWMGR`, `DIRPAL`,
  `DDrawMgrReportError`, `DDSurfaceKinds` and, from `src/Image`, `FileImage` and
  `ImagePolyClip`. Not there: `DDrawShadeBlit` (`anon10`), `ShadeTableCache` and
  `DataBuffer` (`anon11`), the nine fader files (`anon28`), `DDPageMgr`, which
  holds the Smacker manager (`anon27`), and the files of the framework.
- In `src/Gruntz` but not the game's: `GameLevel` and the three tile image sets
  (the framework), `ScatterSamples` (the faders), `MenuTree`, `MenuPage` and
  `MenuItem` (the menus), `LogicEventDispatch` and `MovingLogic` (the logic
  library), `MovingLogicSerial` (`anon19`).
- `ButeMgr`: the surviving project has `stdafx.h` (MFC) and a `stdafx.cpp` that
  only includes it. A `[pch.butemgr]` row needs that file in `src/ButeMgr`.

## What `/Ob2` lets the source say

Each was measured in the named unit: the callers keep their score, and under
`/Ob1` they fall.

- `WwdGameObject.cpp`: `AddFrameAt(frame, index)` in `InsertFrame`, `LoadFrame`,
  `CreateDescriptorFrame` and `CreateBlankFrame`; the macro `ADD_FRAME_AT`
  (`DDrawWorker.h`) goes, its text becomes the body of `AddFrameAt`.
- `CImage.cpp`: `SetOrigin(desc, format)` in `LoadDispatch`.
- `WwdGameObjectRender.cpp`: `Clear()` in `CWwdGameObject::Setup`; the macro
  `CLEAR_WWD_GAME_OBJECT_CHILDREN` becomes the body of `Clear`.
- `LevelPlane.cpp`: `SetTileSizeFromImageSet(set)` in `Read` and
  `SetTileSizeFromImage(f)` in `SetTileSizeFromImageSet`. `Load` and
  `DeactivateDistantObjects` move by one load order (99.98, 99.93).
- `SoundMgr.cpp`: `AddCue(cue, key)` in `LoadCueFromSource` and
  `LoadCueFromFile`; the macro `ADD_SOUND_CUE_ENTRY` goes. Together with the
  split and the profile `cpp-ob2`. Left is `ConfigurePrimaryFromFirstCue`: its
  callee `ConfigurePrimaryFromCue` costs 152 and has to cost 175 to stay a call.
  `GetSoundStream()` in place of the member gives 158.
- `DynamicMgr.cpp`: in `LoadObjects` the three cases are
  `CreateNamedDeferredObject`, `CreateSprite` and `CreateNamedContainerObject`
  with `desc.m_logicTypeName`; in `AttachSprite` the template comes from a plain
  `m_templatesByName.Lookup(name, ...)`, which makes it cost 175 and stay a call
  (with `MapFind` it costs 169). `LoadObjects` is then back at 97.16, the score
  it had under `/Ob1`; now it is at 85.23.
- `CDynamic::Archive` restates `PrepareSave` (0x1512e0), `ResolveCarrier`
  (0x151b90) and `NotifyForEventCode` (0x151d20), which nobody calls. Written as
  plain calls of the three it is at 79.9, so one of them has another form than
  ours. `ResolveCarrier`'s parameter is tested for zero and never read: the
  archive.

## Headers: the order retail's objects show

Measured:

- `DinMgr2/DirectInputMgr.h`: `~CKeyboardDevice`, `~CMouseDevice`,
  `~CJoystickDevice` and `CGameDevice::ResetState` are inline members (they are
  `.cpp` definitions in `DinMgr2.cpp`), and `CJoystickDevice` stands in front of
  `CMouseDevice`. All 26 functions of the object are then in retail's order;
  today five rows of the exact link's table are about it. No function of the 21
  units that read the header moves. The helpers lane kept the destructors in
  `DinMgr2.cpp` because the three device files would keep them; compiled with the
  bodies in the classes, no device file holds one, with `/YX` or without.
- `Lith/TypedList.h`: `CLTList` has a written constructor and destructor,
  `CLTList() {}` and `~CLTList() {}`. `WwdGrid.cpp` is then in order; one row
  today. The header is in the game's precompiled header, so functions that
  follow the count of names move in both directions: `CSBI_ImageSet::Draw` is
  exact with it, `CSBI_MenuItem::Draw` and `CGruntzStatusBar::Draw` are not.

By the rule, not measured:

- `DDrawSubMgrPages.h`, `DDrawSurfacePair.h`: `CVirtPage` stands in front of
  `CDDrawFrontSurface`.
- `DDrawWorkerHost.h`: `CWwdGridIter` and `CWwdSpatialMgr` stand in front of
  `CLevelPlane`.
- `DDSurface.h`: `~CDDSurface` is defined in front of `Unlock` and `Scale`.
- `AniElement.h`: `~CAni` is an inline member; `AniMgr.cpp` keeps it.
