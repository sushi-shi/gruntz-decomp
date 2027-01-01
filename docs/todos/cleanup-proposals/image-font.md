# image-font: proposals

## CryptMgr

- `include/CryptMgr/BitStreamBlowfish.h`: delete, with its two includes in
  `GruntzMgr.cpp` and `ChatBoxOwner.cpp` and their `<CryptMgr/Blowfish.h>`. It
  declares `BitStreamBlowfishDecode`, which nothing defines or calls.

## zTools

- `include/ZTools/BitSet.h`, `src/ZTools/ZBitSetCtDt.cpp`, `ZBitSetFixup.cpp`,
  `src/Utils/BitArray.cpp`, `BitArrayStream.cpp`: take the class text of the
  surviving `ztools.h` (NOLF, blob 8f548108, already the source of `PTree.h`):
  members `max` and `_body` (one pointer; `body()` returns `&_body` cast for
  the inline word, no union), `const int UB = 8*sizeof(unsigned)` and
  `UPB = 8*sizeof(unsigned *)`, the literals `5` and `31`. `Utils/BitArrayWord.h`
  goes with it.
- The literals `0xc` and `0x16` of `handle` in `ZBitSetCtDt.cpp` are `ENOMEM`
  and `EINVAL` of `<errno.h>`, which `ztools.h` includes.
- Move `src/Utils/BitArray.cpp` and `BitArrayStream.cpp` to `src/ZTools`: two
  objects of `ztools.lib` (`config/link_archives.tsv`).

## WAP32

- Move `src/Utils/DebugTiming.cpp` to `src/Wap32`: its object arrives inside
  the span of the archive that holds `GameWnd.cpp` and `GameApp.cpp`
  (`anon07`, 0x13cf00-0x13e050).

## FEC

- Rename `FecCrypt.{h,cpp}` to `FecMgr.{h,cpp}` and put them beside
  `SmackMgr`: `CFecMgr` fits retail's jump table, `.FEC` is the movie container
  (`Gruntz.FEC`), not an encryption, and the object arrives in one archive with
  `CSmackMgr` (`anon27`, 0x17b510-0x17d8b0).
- `CFecMgr::CFecMgr()` in `GruntzMgr.cpp` belongs in the class header as an
  inline constructor beside the inline destructor: a library class has its
  constructor in the game's object only because that object uses it.
- `m_openGate` is `m_initialized`, `ReadArchive` is `OpenArchive` (it formats
  "Opened FEC File %s", and its counterpart is `CreateArchive`), `Lookup` is
  `SeekFile`. Used by `GruntzMgr.cpp` and `DDPageMgr.cpp`.

## Surface files (DDSurface.h, DIRSURF.cpp, DDSurfaceKinds.cpp)

- The two functions that create a surface from a PID are called
  `DecodePcxData` and `DecodePcxEx`; they belong to the family
  `CreateFromBmpData`/`CreateFromBmpFile`, `CreateFromPcxData`/
  `CreateFromPcxFile`: `CreateFromPidData` and `CreateFromPidFile`.
- All three writers write a `.BMP`. By the surviving twin `CDib::Save` and
  `CDib::Save8`: `SaveDispatch` is `Save`, `SaveBmp` is `Save8`, `SaveRle16`
  is `Save16` (16-bit surface, 24-bit file, no run lengths), `SaveTga` is
  `Save24`. Their last parameter is `b32 append`; `SaveFile` passes it on.
- `CFileImagePal` is `CDDPalette`: the one field it has, `PALETTEENTRY*` at
  0x0c, is `CDDPalette::m_entries`, and `CDib::Save8` takes the library's own
  palette class at the same place. Delete the class and its `@identity-TODO` in
  `Image.h`.
- The loaders take `void* data` now; the `static_cast<PcxHeader*>(data)` and
  `static_cast<BmpFileImage*>(data)` at their calls are no longer needed, nor
  the forward declarations of the two structs in `DDSurface.h`.
- `COPY_RGB_PALETTE_DO` in `DirPal.h` has no user left.
- `Bmp256Info`: fields `hdr` and `colors`, as `DIB_BMI256` in `dib.h`;
  `DIRPAL.cpp` uses `m_bmiColors`.

## CImage

- **`CDDrawShadeBlit::~CDDrawShadeBlit() { Teardown(); }`, inline in
  `DDrawShadeBlit.h`.** `CImage::Unload` writes `Teardown()` and a `delete`
  through a local; with the destructor it is `delete m_shadeBlitter;
  m_shadeBlitter = NULL;`, which is exact (76.25 without the destructor). It is
  the only place that deletes one. Measured, then reverted: the header was the
  ddraw-core lane's, which has landed since.
- **Inline members of `CDDSurface` for the DirectDraw surface's own calls.**
  `CImage::Reload` is exact only when `Restore()` of the surface is an expanded
  call (99.40 for eight other spellings); the lane wrote it as the file-local
  `RestoreSurface(CDDSurface*)`. `DDrawSurfacePair.cpp` has the same two steps
  twice (`IsLost()` and `Restore()` through a pointer of the surface).
- `g_resourceInstallActive` is `g_imagesInSystemMemory`: see its globals row.
  It is set in `PlayAssetLoad.cpp`, `DDrawWorkerRegistry.cpp`, `InitLevel.cpp`,
  `MenuState.cpp`, `State.cpp` and `Play.cpp`.
- A name for the `-1` that means "no colour key": `CImage.cpp`,
  `DDSurfaceKinds.cpp`, `DIRSURF.cpp`, `DDrawShadeBlit.cpp` and
  `DDrawSurfacePair.cpp` compare with it or pass it.
- Still open from the status bar lane: `CImage::SetShadeMode` and
  `SetShadeTable` as members. The two bodies are in `Image/CImageShade.h`;
  sixteen calls in `SBI_WellGoo.cpp` and `SBI_WarlordHead.cpp` change with it.

## ImagePolyClip

- `ProjectWallQuad` draws a line of a given thickness, clipped to a rectangle:
  `DrawThickLine`, in `DDrawMgr/WallProject.h` and one call in `DIRSURF.cpp`.
  `CDDSurface::DecodeThunk`, which only passes its arguments on, is
  `CDDSurface::DrawLine`; its `halfWidth` is the whole width (the function
  halves it).
- `RotateRasterize` clips a textured polygon to a rectangle and draws it:
  `DrawClippedPolygon`, with one call in `DIRSURF.cpp`, where the four `-1` are
  `RASTER_CLIP_NONE` (`Image/RasterVtx.h`).
- The `i32 mode` of `ImageRotateBlit`, `RotateBlit`, `ScaleBlit`,
  `RotateScaleBlit` and `StretchBlit` is `b32 useColorKey`: 0 copies every
  pixel, any other value leaves out the pixels of `colorkey`.
- **The last two constants of `ProjectWallQuad` are literals.** In
  `config/retail/data.tsv` give the rows `0x1efb10`, `0x1efb14`, `0x1efb20` and
  `0x1efb24` the kind `fppool` (`gruntz lane allow` refuses the file while the
  worktree of the landed menus-options lane still lists it), then
  delete `s_half` and `s_negativePi` and write `width * DATA_COMPGEN(0x001efb20,
  0.5f)` and `- DATA_COMPGEN(0x001efb24, -3.1415927f)`, which is `+ pi`: VC5
  pools the addend negated. Built that way in this lane:
  `ProjectWallQuad` 91.27 against 84.12 with the two named constants, every
  other function unchanged, and the compiler's pool is retail's, constant for
  constant. The pins can go when the function is exact.
