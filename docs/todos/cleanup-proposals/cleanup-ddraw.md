# Proposals of the cleanup-ddraw lane

Changes that need files outside the lane, or that no review list holds.

## `include/DDrawMgr/DDSurface.h`

- `CDirectDrawSurface::Init` creates a surface from a size, depth and caps, and
  `CreateSurface` creates the surface from `m_ddsd`; neither draws. Rename
  them to `Create` forms.
- `CDirectDrawSurface::Restore(dstRect, fillColor)` fills a rectangle. Rename to
  `FillRect`.
- `CDirectDrawSurface::DrawWall` draws a thick line as a wall quad through
  `ProjectWallQuad`.
- `CDirectDrawSurface::RotateBlit` takes a scale and passes angle 0; `ScaleBlit` takes
  an angle and passes scale 1. The two names are swapped.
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
  could be recorded: `Rgb444Table` (40, 64, 192), `ConvertRowDouble` (236, 240,
  272, 300), `ConvertRowDoubleFwd` (32 to 256), `ShadeRect` (40).
