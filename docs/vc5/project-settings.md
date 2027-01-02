# The settings of retail's projects

Retail was linked from the objects of one game project and from static
libraries, and each of them was a project of its own: one list of compiler
options for all its files. This page says which project a unit belongs to, what
each project was compiled with, and what shows it.
[config/units.toml](../../config/units.toml) holds the result.

Three words grade a statement:

- **proven**: another setting gives other bytes or another order than retail's.
- **inferred**: nothing contradicts it and a neighbouring fact supports it.
- **no trace**: the objects would be the same either way.

## What the options are

`CL.EXE` of VC5 SP3 holds its option table as text. The combined options stand
for these, and for nothing else:

| option | stands for |
| :-- | :-- |
| `/O2` | `/Og /Oi /Ot /Oy /Ob1 /Gs /Gf /Gy` |
| `/O1` | `/Og /Os /Oy /Ob1 /Gs /Gf /Gy` |
| `/Ox` | `/Og /Oi /Ot /Oy /Ob1 /Gs` |

So `/O2` is not `/Ob2`, and `/Ox` pools no strings and packages no functions.

Monolith's surviving project files (`.dsp` of LithTech, Shogo, Blood II, AVP2)
build a release with `/MT /W3 /GX /O2`, `/D "WIN32" /D "NDEBUG" /D "_WINDOWS"`
and `/YX` (libraries, and DLLs without MFC) or `/Yu"stdafx.h"` (MFC
applications). One has its own list, `/G5 /MT /W3 /Ot /Oi /Oy /Ob1` (Blood II's
client), so a project could differ. None of them is a library of this game.

## What each option leaves

| option | what to look for in retail |
| :-- | :-- |
| `/Ob2` | a function that nobody calls and whose code stands expanded in the functions beside it. Under `/Ob1` only marked functions, members defined in a class and templates expand, and such a function keeps a body only where something calls it |
| `/Ob1` | a call of a small plain function of the same file. Under `/Ob2` cl expands every function that costs less than 175 (`gruntz walls inline-trace` prints the cost), wherever in the file it is defined. A virtual call, a function with an object to destroy and one in another file prove nothing |
| `/Gy` | an inline function's body between two plain functions of its object. Without `/Gy` the plain functions are one section and every inline body stands behind it. Also `0xCC` behind a function with inline assembly: cl pads functions with `0x90` but not that kind, and only between two sections does the linker fill the rest |
| `/Gf` | a literal written twice in a file, or in two files, stands once in the image |
| `/YX`, `/Yu` | the inline bodies of the unit's header classes behind its last plain function ([pattern](patterns/precompiled-header-inlines-are-emitted-last.md)) |
| `/GX` | exception frames in functions with an object to destroy |
| `/GR` | a complete object locator in front of a vtable. The linker keeps the first object's copy, so only a class that no object of the game defines tells about a library |
| `/Oy` | no `ebp` frame in functions without exception frame |
| `/Oi` | `rep stos` and `repne scas` in place of calls of `memset` and `strlen` |
| `/Ot` | `mov eax,1` where `/Os` writes `push 1; pop eax`, and aligned loops |
| `/Gs` | no `__chkstk` in functions with small frames |
| `/G5` | the pairing of the Pentium. It is the default (`/GB` gives the same bytes); `/G6` reorders nearly every function |
| `/Zp8` | the padding inside a structure, in the offsets of the members behind it |
| `/Gz`, `/Gr` | `ret n` and decorated names of free functions |
| `/MT` | the lock calls of the iostream classes' inline members, and direct calls of the C runtime |

Tools: `gruntz walls patterns flags --try UNITS` compiles units with another
setting and prints the scores and the functions out of retail's order
([profile controls](../tooling/pattern-sweeps.md#profile-controls));
`gruntz walls inline-trace` gives the cost of a callee. A change goes to all
units of a project at once. What it must explain is a function that falls: a
different order of two loads is
[compiler state](names-in-front.md), a call that became code is not.

## Common to all projects

`/O2 /MT` with cl's defaults for the rest is proven for the image:

| option | a witness | tells nothing about |
| :-- | :-- | :-- |
| `/Ot`, not `/Os` | `CInputDevice::IsValid`, `CRegMgr::Delete`; every project has one | |
| `/Oy`, `/Og` | `CMidiMgr::HandleMciNotify`, `CRezMgr::Free` (three bytes each); every project | |
| `/Oi` | `CDirectDrawMgr::ResetSurfaceDesc`, `CRegMgr::Set`, `_inflate_set_dictionary` | ButeMgr, Font, `movinglogicserial` |
| `/Gs` | `CRezMgr::GetCurTime`, `CDirectSoundBuffer::GetPan` | `movinglogicserial` |
| `/Gf` | `C:\Proj\NetMgr\NetMgr.cpp` once for 21 uses; `1.0.4` once for three files of zlib; the four error formats once for DinMgr2, Dsndmgr, DDrawMgr and NetMgr. No literal of two or more characters stands twice | RegMgr, CryptMgr, Font, `ddrawshadeblit`, the shade tables, the logic library: no literal of theirs is used twice |
| `/G5` or `/GB` | the two give the same bytes; `/G6` is refuted in every project with more than a few lines | |
| `/Zp8` | `deflate`, `zPTree`, most of ButeMgr, `CFaderRadial::Init`, `SoundStream`, `CAniAdvanceCursor` | DinMgr2, MidiMgr, lith, RegMgr, RezMgr, the application framework, DDrawMgr, the shade tables, CryptMgr, dibmgr, NetMgr, Font, SmackMgr, the menus |
| `__cdecl` | `ActiveWait`, `IsPowerOf2`, `SetDInputReportModes` | the projects without a free function |
| `/MT`, not `/ML` | `operator>>(istream&, zBitSet&)` and `CButeMgr::Save`, which take the stream's lock. No DLL of the C runtime is imported, so `/MD` is out everywhere | the other projects |

`/D` names that no header tests leave nothing. `_MBCS` turns every `CString`
comparison into a call of `_mbscmp`: the game and the menus were compiled
without it, and no Monolith function calls the multibyte runtime. Debug
information (`/Zi`, `/Z7`) leaves nothing in the image.

## Project by project

`/Ob`, `/Gy`, the precompiled header and `/GX` are what differs. An archive's
name and span are from [config/link_archives.tsv](../../config/link_archives.tsv).
"P" is proven, "I" inferred, "-" no trace. For the precompiled header "P" says
that the units' header classes were in one; that it was `/YX` and not a shared
`stdafx.h` is proven for DinMgr2 and inferred from the project files elsewhere.

| project | units | profile | `/Ob` | `/Gy` | precompiled header | `/GX` |
| :-- | :-- | :-- | :-- | :-- | :-- | :-- |
| Gruntz | the 136 objects of the command line | `cpp-rtti` | 1 P | P | `/Yu` P | P |
| DinMgr2 | `dinmgr2`, `dinmgr2reporterror`, `keyboarddevice`, `gamedevice`, `mousedevice`, `joystickdevice`, `inputdevicegroup`, `inputdevice` | `cpp` | 1 P | I | `/YX` P | P |
| Dsndmgr | `dsndmgr`, `dsndmgsr`, `dsmstrm`, `dsnderr` | `cpp` | 1 P | P | `/YX` P | P |
| MidiMgr | `midimgr`, `midi` | `cpp` | 1 P | I | `/YX` I | P |
| lith (`BaseList` and a part of `Menu`) | `baselist`; `basehash`, `dprintf`, `virtlist` | `cpp` | 1 P | P | - | P |
| RegMgr | `regmgr` | `cpp` | 1 P | - | - | - |
| RezMgr | `rezmgr`, `rezhash`, `rezfile` | `cpp` | 1 P | P | - | P |
| the application framework (`Wap32`) | `gamewnd`, `gameapp`, `gamemgr`, `debugtiming` | `cpp` | 1 P | - | - | P |
| DDrawMgr | `dirsurf`, `ddrawmgrreporterror`, `ddrawmgr`, `fileimage`, `imagepolyclip`, `dirpal`; `fileimagesurface`, `ddrawoverlaysurface`, `ddrawprimarysurface`, `ddrawzbuffersurface` | `cpp` | 1 P | P | `/YX` P | P |
| the shade blitter (`ShadeBlit`) | `ddrawshadeblit` | `cpp` | - | - | - | P |
| the shade tables (`ShadeTable`) | `shadetablecache`, `shadetable` | `cpp` | 1 P | - | - | P |
| the world framework, two libraries (`Wap`, `Wwd`) | the units of the next table | `cpp-ob2` | **2** P | P | `/YX` P | P |
| the motion streams (`Motion`) | `movinglogicserial` | `cpp` | - | - | - | - |
| zTools | `ptlook` to `ptdiff`, `zbitsetwrite`, `zbitsetread`, `pttrav`, `ptins`, `zbitsetadd`, `zbitsetrealloc` | `cpp` | 1 P | P | - | P |
| the logic library (`Logic`) | `logiceventdispatch`, `userlogic`, `movinglogic` | `cpp-noeh` | - | - | - | **without** P |
| CryptMgr | `cryptmgr`, `blowfish` | `cpp` | - | - | - | - |
| ButeMgr | `butemgr` | `cpp` | 1 P | P | not its own header P | P |
| dibmgr | `dibmgr`, `dib`, `dibpal` | `cpp` | 1 P | - | - | P |
| NetMgr | `netmgr`, `netmgrreporterror`, `netservice`, `session`, `player` | `cpp` | 1 P | I | `/YX` P | P |
| Font | `font`, `fontrenderer` | `cpp` | 1 P | - | `/YX` or `/Yu` P | P |
| the coder and the Smacker manager (`SmackMgr`) | `fecmgr`; `smackmgr` | `cpp` | 1 P | - | - | P |
| the faders (`FaderMgr`) | `fadermgr`, the eight `fader*`, `scattersamples` | `cpp` | 1 P | P | - | P |
| the menus (`Menu`) | `menutree`, `menupage`, `menuitem`, `animatedmenuitem` | `cpp` | 1 P | - | `/YX` or `/Yu` P | P |
| zlib (in `Menu`) | the twelve C files | `c` | 1 P | - | - | |

The last four units of DDrawMgr are its own: each holds the methods of one
surface class that `DDRAWMGR.CPP` constructs, and replayed as members of that
archive they arrive where retail has them. The shade blitter and the shade
tables do not.

`/GR` is the game's alone. Retail's vtables of `CRenderState` (first defined by
`CImage.cpp`), `CDirectDrawSurface`, `CWorldMgr`, the three tile image sets,
`CMenuItem`, `CFader`, `zBitSet` and every other class that only libraries
define have no locator in front, and the game's own have one.

### The world framework

By the arrival order it is two libraries, next to each other on the link line
and both with the one setting no other project has. Their files stand in
`src/Wap` and `src/Wwd`, one class in each as a rule:

| | span | units | contents |
| :-- | :-- | :-- | :-- |
| `Wap` | 0x1504d0 to 0x1588f0 | `sprite`, `dynamic`, `imageset`, `animgr`, `cimage`, `imagesetmgr`, `wap`, `soundmgr`, `sound`; inferred: `wwdgrid` | `CSprite`, `CDynamic`, `CImageSet`; `CAniMgr`; `CImage`; `CImageSetMgr`; `CWap`; `CSoundMgr`, `CSound`; `CWwdGrid` |
| `Wwd` | 0x1588f0 to 0x169000 | `pagemgr`, `dynamicmgr`, `aniadvancecursor`, `worldmgr`, `plane`, `transientdrawlist`, `virtpage`, `frontpage`, `renderstate`, `logic`, `logicmgr`, `ani`, `palettemgr`, `filemem`, `transientpixel`, `transientimage`, `dotobject`, `containerobject`, `recttileimageset`, `uniformtileimageset`, `pixeltileimageset`, `worldmgrmove`, `wwdspatialmgr`, `aniframerecord`, `ddrawpaletteresource` | `CPageMgr`; `CDynamicMgr`; `CAniAdvanceCursor`; `CWorldMgr`; `CPlane`; the draw list, the pages, `CRenderState`, `CLogic`, `CLogicMgr`, `CAni`, the palettes, `CFileArchiver`, the transient items; `CDotObject`, `CContainerObject`; the tile image sets; `CWwdSpatialMgr`; `CAniFrameRecord`, `CDDrawPaletteResource` |

The boundary is behind `CSound`: only `CSoundMgr` asks for it, so it
comes last in its library, and retail has the pages behind it. `wwdgrid` arrives
in the second round, so its library stands in front of `Wwd`; `Wap` is the
nearest. The names are inferred: `CWap` is the class that owns the rest, and the
editors call a level file a "Wap World" (`.WWD`).

Both have witnesses for `/Ob2`, a body that nothing in its own object calls:

| | the body | expanded in |
| :-- | :-- | :-- |
| `Wap` | `CImageSet::AddFrameAt` (0x1521c0) | `InsertFrame`, `LoadFrame`, `CreateDescriptorFrame`, `CreateBlankFrame` |
| | `CImage::SetOrigin` (0x153330) | `LoadDispatch` |
| | `CSoundMgr::AddSound` (0x157ec0) | `LoadSoundFromSource`, `LoadSoundFromFile` |
| `Wwd` | `CDynamicMgr::CreateNamedContainerObject` (0x159a10) | `LoadObjects` |
| | `CWorldMgr::FindFloor` (0x15f090) | `ClimbUp` |
| | `CPlane::SetTileSizeFromImageSet` (0x161fa0) | `Read` |
| | `CLogic::CacheTargetId` (0x164920) | `Archive` |
| | `CContainerObject::Clear` (0x166810) | `Setup` |
| | `CWorldMgr::ResolveRightX` (0x167a20) and its three sisters | the four `MoveStep` functions |

For each of them the source with a call compiles to retail's bytes under `/Ob2`
and not under `/Ob1`. The flag alone moves nothing where the source spells the
expansion with a macro, a file-local inline or a second copy, so a unit that
does not move is no evidence against it.

### Calls that prove `/Ob1`

One per project, a plain function of the same file that `/Ob2` would expand:

| project | the call | to |
| :-- | :-- | :-- |
| Gruntz | `CBattlezDlg::OnSelChangeType1` | `BroadcastPlayerSlotChanges` (one byte long) |
| DinMgr2 | `CInputDevice::ReleaseDevices` | `Unacquire` |
| Dsndmgr | `CDirectSoundBuffer::SetFrequencyOffsetPercent` | `UpdateDuration` |
| MidiMgr | `CMidiMgr::PlaySequence` | `EndAndClearCurrent` |
| lith | `CBaseList::InsertAfter`, `dprintf` | `InsertFirst`, `dprintfdoprint` |
| RegMgr | `CRegMgr::SetSubKey` | `CreateKey` |
| RezMgr | `CRezMgr::GetDirFromPath` | `GetRootDir` |
| framework | `CGameMgr::TrySetFrameRate` | `SetFrameRate` |
| DDrawMgr | `CDirectDrawMgr::CreatePrimarySurface` | `RegisterSurface` |
| shade tables | `CShadeTable::LoadFromMem` | `ReadFrom` |
| zTools | the deleting destructor of `zErrHandling` | `~zErrHandling` |
| ButeMgr | `CButeMgr::NextState` | `CharClass` |
| dibmgr | `CDibMgr::RemoveDib` | `RemovePal` |
| NetMgr | `CNetMgr::RemovePlayerById` | `RemovePlayer` |
| Font | `FontRenderer::MeasureText` | `Font::GetMaxHeight` (four bytes long) |
| SmackMgr | `CFecMgr::AddFile`, `CSmackMgr::ReleaseDisplay` | `Random`, `ResetPalette` |
| faders | `CFaderLight::~CFaderLight` | `Term` (one byte long) |

### Function packaging

`/Gy` is proven where a body that cl puts in a section of its own stands between
plain functions: the deleting destructors of `CDirectSoundBuffer` and
`SoundSample` (Dsndmgr), of `CBaseRezFile` (RezMgr), `CDDrawOffscreenSurface`
(DDrawMgr), `CObjectActivationGrid` (world framework), `zErrHandling` (zTools),
`CFaderMesh` (faders), the members of `CBaseHash::CHashBin` (lith), the
template members in ButeMgr. Dsndmgr and DDrawMgr also have the linker's `0xCC`
behind their functions with inline assembly (`VolumeToAttenuation`,
`CDirectDrawSurface::DecodeRun8`).

DinMgr2, NetMgr and MidiMgr have every inline body behind the last plain one.
That is what an object without `/Gy` looks like, and also one with a
precompiled header:

- **In DinMgr2 it is the precompiled header.** Retail has the joystick's
  destructors in front of the mouse's. Without a precompiled header cl writes an
  inline body when the first function needs it, and `InitializeMouse` stands in
  front of `DinEnumJoystickCallback`, so the mouse would be first. From a
  precompiled header the order is that of the classes. With the joystick's
  class in front of the mouse's and the destructors inline, all 26 functions
  stand as in retail.
- **In NetMgr too.** `CNetService::ProviderName` stands in front of the
  destructors of its class, as the class declares it. The function that makes a
  node stands in front of the one that asks for its name, so without a
  precompiled header the destructors would come first.
- In MidiMgr one class has inline bodies, and either reading explains it.

Behind a precompiled header a missing `/Gy` would leave no trace in these three.
It is inferred, because they pool their strings: that is `/O2`, which holds
both, and not `/Ox`, which holds neither.

### Precompiled headers

- **Gruntz: `/Yu`**, one header for the project
  ([what it held](../todos/exact-link.md#source-preludes-and-precompiled-headers)).
  Its order shows where retail keeps functions of several of its headers behind one
  unit: `CSprite`'s class, then `MotionMgr.h`, then `UserLogic.h` (`grunt`; the last two
  also `archive`).
  Its first lines are the next section's.
- **`/YX`** for DinMgr2, Dsndmgr, DDrawMgr, NetMgr and the world framework: the inline
  members of each unit's own header classes stand behind its functions, in the
  order of the classes. In DinMgr2 it cannot have been a shared header:
  `DinMgr2.cpp` defines the GUIDs of `<dinput.h>`
  ([why](linker-flags.md#what-the-plan-rests-on)), and its device classes, which
  need that header, were precompiled with them. That image belongs to one file.
- **Font and the menus**: a header was precompiled; which way, the objects do
  not tell.
- **ButeMgr: not its own header.** The members of `CSymTabItem` and of the
  `zSymTab` templates stand between the functions. The surviving source has a
  `stdafx.cpp` that only includes `stdafx.h` (MFC), so the project was compiled
  with `/Yu"stdafx.h"`; the object is the same without.
- **RezMgr, RegMgr, lith, the application framework, the shade units, zTools,
  CryptMgr, dibmgr, SmackMgr, the faders**: no class of theirs is a witness. The
  wizard's `/YX` is likely, and the build does not claim it.

### What the preludes read

| project | prelude | grade | evidence |
| :-- | :-- | :-- | :-- |
| Gruntz | `VC_EXTRALEAN`; `<afxwin.h>`, `<afxext.h>`, `<afxdisp.h>`, `<afxcmn.h>`, then `<afxtempl.h>` and the headers of the framework and of the game | I | the surviving `StdAfx.h` of Shogo's and Blood II's servers and of ModelEdit (`lithtech-845119c/Shogo/ShogoServ`, `Blood2/Blood2Serv`, `tools/ModelEdit`) read the four, in this order. The bodies of the second and third put `CSprite::SetAni` behind the last function of `Grunt.cpp`, where retail has it. `<afxtempl.h>` is in none of them; the game's headers need it |
| dibmgr, RegMgr, RezMgr | `<afxwin.h>`, `<afxext.h>` | I | the library's own surviving file, word for word |
| ButeMgr | `<afxwin.h>`, `<afxext.h>`, `<afxcmn.h>` | I | the same |
| lith, CryptMgr | no MFC | I | their surviving sources read no `stdafx.h` |
| ShadeTable | `<afxwin.h>`, `<afxext.h>`, `<afxcmn.h>`, `<afxtempl.h>` | I | ButeMgr's three in their order, and the templates that its headers need. With `<afxcmn.h>` all 26 functions of the cache have retail's code and no count is told |
| Wap, Wwd, ShadeBlit, FaderMgr, Menu, SmackMgr, Logic | `<afxwin.h>`, `<afxext.h>`, `<afxtempl.h>` | I | the pattern of the surviving ones, and their headers do not compile without the templates |
| DDrawMgr, DinMgr2, Dsndmgr, Font, MidiMgr, Motion, NetMgr, the application framework, zTools | `<afxwin.h>`, `<afxext.h>` | I | the pattern of the surviving ones |

- None of the surviving libraries defines `VC_EXTRALEAN`, and every program does.
- A prelude decides the [names in front](names-in-front.md) of every function of its
  project. Behind the pattern `CDirectDrawSurface::ShadeRect` and `DecodeBmp`,
  two converters of `CDDrawShadeBlit` and `CWorldMgr::CanLandOnPlatform` are exact,
  which they were behind no prelude before.
- `<afxole.h>`, `<afxdb.h>`, `<afxdao.h>` and `<afxsock.h>` in the game's prelude are not
  refuted, only unsupported: retail imports no `WSOCK32.dll`, and the first three
  take inline bodies of `play` further out of retail's order.
- The bodies in front of the unit's own functions are too short by 25 to 34 KB in
  the units that read `GruntzMgr.h` (`CRgn` against `~CState` in `gruntzmgr`,
  `CPlane::GetValue` in `play`, `SetAni` against `PlaySelectionVoice` in `grunt`):
  inline members of the managers' headers that retail does not use.

## Open

- **`CSoundMgr::ConfigurePrimaryFromFirstSound`** calls
  `ConfigurePrimaryFromSound` in retail and holds it expanded in ours: the callee
  costs 144 as we spell it and has to cost 175. The accessor of the stream and
  tests against `false` make it 156, the results in a local 159.
- **The shade blitter** has no function that decides `/Ob`, and
  neither have CryptMgr, the logic library and `movinglogicserial`. A small plain
  function that retail calls, or an uncalled body, in a file still missing from
  these projects would.
- **lith** arrives in two archives, `baselist` beside the MIDI manager and the
  other three among the menus and zlib. Its settings agree.
