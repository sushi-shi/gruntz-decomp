# namesrev-libs: proposals

What this lane found and did not do, and why.

## One class under two names

- **`CFileImagePal` is `CDDPalette`.** Its one used member, the `PALETTEENTRY*`
  at 0x0c, is `CDDPalette::m_entries`, and `CDib::Save8` of the sister library
  takes its palette class in the same place. Done and measured: one class fewer in
  front of every unit that includes `DDSurface.h`, and some twenty functions change through
  compiler state (`minimap`, `fileimage`, `dirsurf`, `grunt`; the told counts of
  `SaveBmp16` have its old signature). Taken back in this lane; for one that may
  tell the counts again.

## zTools

- **`zBitSet` has one pointer and no union.** `ztools.h` (No One Lives Forever)
  has `unsigned max; unsigned *_body;` and `body()` returns
  `max > UPB ? _body : (unsigned *) &_body`. The two names are in; `m_inline` is
  the union member left. Without it `fixup` writes `_body = 0` and `realloc` moves
  `&_body`. One declaration fewer in front of everything.
- **The six headers are one, `ztools.h`.** `Error.h`, `PTree.h`, `BitSet.h`,
  `ZVec.h`, `ZDArray.h` and `PlacementNew.h` are its parts, and the debug library
  names it: `butemgr\ztools\ztools.h`. Units that include one part would get the
  names of all.
- The enumerators of `ztools.h` and `butemgr.h` are written `logging`, `passive`,
  `IntType`; ours are in capitals for the enum gate.

## File names that the link order refutes

The objects of the game stand in the alphabetical order of their names. These do
not fit their place. The last column is a candidate that fits the window and the
content, and no more than that: it is not the name of a class or of the file's
functions, so none is taken.

| file | stands between | content | candidate |
| :-- | :-- | :-- | :-- |
| `PlayAssetLoad.cpp` | `PlayerSlot` and `PreviewState` | the `Load...` functions of `CPlay` | `PlayLoad.cpp` |
| `GruntVoice.cpp` | `Utils` and `VoiceMgr` | `CGruntVoice` and `CVoiceTrigger` (RTTI) | `Voice.cpp` |
| `SpriteRefTable.cpp`, `SpriteRef.cpp` | `Projectile` and `SaveGameDialogs` | `CGruntPaletteTable` and `CGruntPalette`; the table stands first. The window refutes the class names as file names too | none |
| `SBI_WellGoo.cpp` | `SBI_FlashingImageSet` and `SBI_Image` | `CSBI_WellGoo` (RTTI) | `SBI_Goo.cpp` |
| `SBI_GruntMachine.cpp` | `SBI_RectOnly` and `SBI_SideTab` | `CSBI_GruntMachine` (RTTI) | none |
| `GruntzStatusBar.cpp` | `StatsMgr` and `StatusBarItem` | `CGruntzStatusBar` | `StatusBar.cpp` |
| `StartUpPrompt.cpp`, `WinAPICdRom.cpp` | `BootyState` and `ChatBox` | the search for the game's disc | `CD.cpp`, the house form once `CD_ExistFile` and `CD_ExistGame` are taken |
| the eight `Battlez...` task files | `CompConAI` and `Config_Audio` | one task of `CCompConAI` each | `CompConAI_` and the task keeps their order |

## Files of libraries that could follow their classes

No string, source or order names these, so the rename is for reading only and
costs a unit name each.

- `FileImageSurface.cpp` holds `CDDrawOffscreenSurface`: `DDrawOffscreenSurface.cpp`.
- `FileMem.cpp` holds `CArchiver` and `CFileArchiver`: `Archiver.cpp`, as its header.
- `MovingLogicSerial.cpp` holds the stream functions of `CMotionMgr`:
  `MotionMgr.cpp`, its header `MotionMgrStream.h`.
- `LogicEventDispatch.cpp` and `.h`: `LogicDispatch`. A `CLogic` holds a state, not
  an event.
- The twelve zTools files in `src/ZTools` could take the library's form, which its
  debug archive shows: a folder for each class, lower case, an abbreviated class,
  eight letters at most (`ptree\ptctdt`, `slist\slapp`, `errclass\ehhandle`). That
  is `bitset/` with `bsadd`, `bsassign`, `bsct`, `bsdt`, `bsfixup`, `bsparse`,
  `bsread`, `bsrealoc` (now `BitArray.cpp`) and `bswrite`, and `vector/` with
  `vctdt`, `dvctdt` and `dvrealoc`.

## Headers that declare globals alone (lane globals)

Left where they are, for the lane that moves each declaration to its owner's
header. `MgrAutoScroll.h` has the wrong name: it declares the four limits of the
screen shake (`GruntzMgr.cpp`) and `g_backView` (`Play.cpp`), and no scrolling is
in it; `ScreenShake.h` if anything is left. `FaderSettings.h`, `SoundState.h` and
`SerialCounter.h` are named for what they declare.

`g_saveGameInfo` stands in `Archive.h` now, the header of the file that defines it.

## Headers that declare nothing

To delete, not to rename. Not done beside the lanes that edit the files that
include them; a forward declaration that goes takes a name out of the units.

- Nothing at all: `MapStringToOb.h`, `ObList.h`, `String.h`.
- Includes alone: `ActName.h`, `DrawDebugStats.h`, `GruntVoiceActReg.h`, `HaznColl.h`,
  `PortalPath.h`, `Dsndmgr/SfManager.h`.
- Forward declarations, some with an include: `Wwd/AniAdvance.h`, `BankMgr.h`,
  `View.h`, `WwdGameReg.h`.
- A declaration without a definition or a user: `CryptMgr/BitStreamBlowfish.h`
  (`BitStreamBlowfishDecode`).
- `GameRegistry.h` (88 files) and `SbiConfig.h` (12) hold includes and forward
  declarations only. Dissolving them gives each file the includes it needs.

## Functions with a jump (names5)

- `GetMapBaseName` (0x3bb50) stands beside `Custom_GetWorldLevel` and takes a
  path: the prefix is probably `Custom_`. Eighteen forms (`GetWorldName`,
  `GetFileName`, `GetName`, `StripPath`, ...) do not fit its eight buckets.
- `CDirectDrawSurface::FlipVertical` is the twin of the surviving `CDib::Invert`;
  the level editor calls the flag of the blit beside it Invert too.
- `CAni::RecordAt` (0x6b270) is out; its result type is an unknown class name as
  well.
