# Proposals of the cleanup-ddraw lane

Changes that need files outside the lane, or that no review list holds.

## `include/DDrawMgr/DDSurface.h`

- `CDDSurface::BlitSurf` creates a surface from a size, depth and caps, and
  `BlitIntoDesc` creates the surface from `m_apiDesc`; neither draws. Rename
  them to `Create` forms.
- `CDDSurface::FillPalette(key)` sets the source colour key and
  `m_hasColorKey`. Rename to `SetSrcColorKey` or the like.
- `CDDSurface::Restore(dstRect, fillColor)` fills a rectangle. Rename to
  `FillRect`.
- `CDDSurface::DecodeThunk` draws a thick line as a wall quad through
  `ProjectWallQuad`.
- `CDDSurface::RotateBlit` takes a scale and passes angle 0; `ScaleBlit` takes
  an angle and passes scale 1. The two names are swapped.
- `CDDSurface::ReloadImageCache` and `g_imageCache` enumerate attached
  surfaces. `g_enumSurfaceArray` fits retail's `.bss` order (inferred).
- `g_lut16` holds the palette as 16-bit pixels. `g_pal16` fits retail's `.bss`
  order (inferred).
- Status results from `i32` to `b32`; `Flip`, `SetColorKey`, `SetDestColorKey`,
  `Blt`, `BltEx` and `BltFast` return a DirectDraw result and become `HRESULT`.
- A name for the colour key `-1` (no key), shared with `CDDrawShadeBlit`.
- `PidFlags` does not name `0x08` and `0x10`, which `SavePid` sets
  (`0x3d`, `0xbd`). `PidWriteHeader` repeats `PidHeader`'s eight words.

## Shift globals (`PixelShift.h`)

- `g_rUp`, `g_gUp`, `g_bUp` to `g_dwLeftShiftR/G/B` and `g_rDown`, `g_gDown`,
  `g_bDown` to `g_dwRightShiftR/G/B`. With `g_BlendGreen/Blue/Red` and
  `g_pal16` the whole `.bss` block of DIRSURF.cpp fits retail's order. Several
  other templates also fit, so this is inferred. Used by SpriteRef.cpp,
  GruntzMgr.cpp and Font.cpp.

## `include/DDrawMgr/DirectDrawMgr.h`

- `CDDPalette` status results from `i32` to `b32`; `SetAndNotify`, `SetRange`
  and the `SetEntries` forms to `HRESULT`.
- `item->Destroy(); delete item;` recurs for `CDDPalette`. It may be a
  `~CDDPalette()` that calls `Destroy()`, as `CShadeTable::Reset` was the
  destructor of `CShadeTable`. Not tested.

## Members other lanes read

- `CDDrawShadeBlit::m_palDescr` to `m_shadeTable` and `m_drawType` to
  `m_shadeMode` (SBI_WellGoo.cpp, SBI_WarlordHead.cpp, WwdGameObject.cpp,
  GruntzMgr.cpp).
- `CDirectDrawMgr::ConfigureSurface` to `SetDisplayMode`: it passes its five
  arguments to `IDirectDraw2::SetDisplayMode` (GruntzMgr.cpp,
  DDrawSurfacePair.cpp).
- `CShadeTableCache::AddFromArray` to `AddFromFile`: its argument is a path
  (FaderShape.cpp). `FindRemove` to `Remove` (SpriteRef.cpp).
- `CDirectDrawMgr::GetCapsChecked` returns an `HRESULT`; its body is in
  GruntzMgr.cpp.

## Float constants that are literals

- `g_rasterZero`, `g_wallHalf`, `g_negativePi` and `s_degToRadNeg` of
  ImagePolyClip.cpp look like pooled literals. The eight constants of
  ShadeTableCache.cpp were: with plain literals the compiler emits retail's
  pool in retail's order. It writes `x + c` as `x - (-c)`, so a negative
  constant that is only subtracted is a plain addition. Where a product and a
  sum are one expression it can move the sign into the product; separate float
  locals keep retail's form.

## Names-in-front rows

- These are exact at some count of names in front and
  could be recorded: `GreyTable` (40, 64, 192), `ConvertRowDouble` (236, 240,
  272, 300), `ConvertRowDoubleFwd` (32 to 256), `ShadeRect` (40).
