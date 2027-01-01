# Proposals of the ddraw-core lane

Changes that need files outside the lane, or that no review list holds.

## Destructors that are spelled as methods

- `CDDrawShadeBlit::Teardown` is `~CDDrawShadeBlit()`. Its only caller,
  `CImage::Unload`, calls it and then `operator delete` under one null test.
  Compiled: with the destructor declared and `if (m_owned != NULL) { delete
  m_owned; m_owned = NULL; }` in `CImage.cpp` every instruction of
  `CImage::Unload` stays (99.82, the name of the callee alone). The two edits
  have to land together; `CImage.cpp` is the image lane's.
- `CDDPalette::Destroy` to `Term`: the sister class `CDibPal` has `~CDibPal() {
  Term(); }`, the form `CDDPalette` has now. Its loaders are `Init`, `InitBmp`,
  `InitPcx`, `InitPal` and `InitRes` where ours say `Load...`. Inferred.

## `include/DDrawMgr/DirectDrawMgr.h`

- It is on no lane's list. It declares `CDDPalette` and the callbacks of
  `DDRAWMGR.cpp`, and the lane edited those declarations (`gruntz lane allow`).
  Merge it into `ddrawmgr.h`, the file name retail's reports prove, or give it
  the name of `DirPal.h`.
- `DDModeInfo`, which it declares too, is used by `CSmackMgr` alone: move it to
  `Io/SmackMgr.h`.

## `CDirectDrawMgr`

- `GetCapsChecked` is the one function of the library with a jump: it is an
  inline of `ddrawmgr.h` (line 309) that `GruntzMgr.cpp` keeps out of line.
  `protected: HRESULT CDirectDrawMgr::UpdateCaps()` fits its slot (one wrong
  name in two hundred does); `GetCaps`, `QueryCaps`, `RefreshCaps`,
  `GetDriverCaps` and every public form of them do not. Protected also explains
  the caller: `CGruntzMgr` calls it twice in a row and drops both results, as
  two public inlines would that return `m_driverCaps.dwVidMemTotal` and
  `dwVidMemFree` after it. Inferred; `GruntzMgr.cpp` holds the body.
- `ConfigureSurface` to `SetDisplayMode` (older proposal) returns an `HRESULT`
  now: `DDrawSurfacePair.cpp` compares it with `BPP_UNSET` and means `DD_OK`.
- `Create24BitPrimarySurface` makes a flipping primary surface of whatever depth
  the display has: `CreateFlippingPrimarySurface` (`DDrawSurfacePair.cpp`).

## The PID file

- `CDib::InitPid` of the surviving dibmgr names the format. The words are `id,
  flags, width, height, x, y, user1, user2`; flag 0x20 is `IDF_RLECOMPRESSED`
  and 0x100 is `IDF_KEYINDEX`, with the key index in `user1`. In `DDSurface.h`
  `PID_GRAMMAR_SKIPRUN`, `PID_FILL_IS_WORD`, `PidHeader::m_fill`,
  `m_formatTag` and `m_reserved1c` are those. `PidWriteHeader` has the names.
- `PidHeader` repeats `PidWriteHeader` and adds `m_pixels[1]`. One struct of
  eight words does for both, with the pixels at `header + 1`: `WritePidFile`
  takes it by value with 32 bytes.
- Record `CDDrawShadeBlit::Decompress` (0x1494b0) in the lineage ledger as the
  twin of the run-length loop of `CDib::InitPid`.

## Helpers and types in other files

- `MapLookup` and `MapGetNext` for a `CMapStringToOb` stand in
  `DDrawWorkerRegistry.cpp`; their place is `Utils/MapTyped.h` beside the
  `CMapStringToPtr` ones.
- `typedef tagRECT ShadeRect` in `DDrawShadeBlit.h` has no user left but
  `CImage.cpp`.
- `SetShadeDescr` is defined in `DDrawShadeBlit.cpp` and declared in
  `Gruntz/LightMgr.h`; its declaration belongs in `DDrawShadeBlit.h`.
- `g_scratch` of `DDrawShadeBlit.cpp` can be a file static (same scores) once
  the six rows of `config/retail/reloc_referents.tsv` that spell
  `?g_scratch@@3PAEA` say `_s_scratch$S`.
- `ComOutRef<>` has four uses left, three in `DDPageMgr.cpp` and one in
  `DIRSURF.cpp`; a cast at the call is what `DDRAWMGR.cpp` has now.
- The flag word 0x100ea stands three times in `SoundMgr.cpp`, on no lane's list
  here: `DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT | DSBCAPS_STATIC |
  DSBCAPS_LOCSOFTWARE`.

## File names

- `DataBuffer.cpp` holds the methods of `CShadeTable` and nothing else:
  `ShadeTable.cpp`. `DDrawWorkerRegistry.cpp` and `.h` hold `CImageSetRegistry`:
  `ImageSetRegistry`, or `ImageSetMgr` with the class.

## Tried and refuted

- One helper for the channel shifts of `ComputeColorMasks` and
  `CDDrawPrimarySurface::InstallColorFormat`: each alone compiles exactly with
  an inline, but the first stores the left shift first and the second the right
  shift, so no one body gives both.
- An inline function for the row skip above the clip rectangle, and one for the
  choice between plain and doubled rows: the first costs the exact
  `BlitCopyForward` and `BlitCopyMirrored`, the second changes which converters
  the shaded blits call.
- `g_modeArray` as a file static: `DdEnumModesCallback` falls to 66.11. It is
  external in retail's source, so the globals around it stay external too.
