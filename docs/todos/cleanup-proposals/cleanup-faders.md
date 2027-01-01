# Proposals of the cleanup-faders lane

Changes that need files outside the lane, or that no review list holds.

## The library's place

- The faders are one library, used unchanged by Claw (1997), Get Medieval (1998)
  and Gruntz, so its headers do not belong under `include/Gruntz`. Move
  `Fader.h`, `FaderBufferInline.h`, `FaderMgr.h`, `FaderMode.h`,
  `FaderSubtypes.h`, `ShapeFaderConfig.h`, `FaderConfig.h`, `FaderConfigKind.h`
  and `FaderKind.h` to `include/DDrawMgr`. Game files that include them:
  `Attract.cpp`, `MenuState.cpp`, `CreditsState.cpp`, `GameAssetNamespaces.cpp`,
  `GruntzMgr.cpp`. `FaderSettings.h` stays: it declares a game option.
- `src/Gruntz/ScatterSamples.cpp` belongs to the same library: its two functions
  are byte for byte in every Claw and Get Medieval build, directly behind the
  shape fader, as in Gruntz (link order 249 and 250), and only `FaderSine.cpp`
  calls them. Move it to `src/DDrawMgr`, with its two declarations in a
  `ScatterSamples.h` instead of `Fader.h`.
- `MenuState.cpp` and `CreditsState.cpp` include `Gruntz/Fader.h` and name
  nothing that it declares.

## `include/DDrawMgr/DDSurface.h`

- Add `i32 GetBytesPerPixel() const { return m_bytesPerPixel; }` to
  `CDDSurface`. Compiled: with it in `new u8[... * max(cy, cx)]`
  `CFaderShape::Init` (0x1817e0) goes from 99.65 to 100; `PixelOffset(x, 0)`
  and the bare member do not. The line is the last one of `Init` in
  `FaderShape.cpp`. `FaderSine.cpp`, `FaderLight.cpp`, `FaderShape.cpp`,
  `DDrawSurfacePair.cpp` and `DDrawShadeBlit.cpp` read the member too.
- `PixelOffset(0, y)` is the original's way to a row, not `m_apiDesc.lPitch * y`
  and not `Scale(y)`: `CFaderLight::RenderEdgeRow` went from 98.43 to 99.97 and
  the row loop of `CFaderShape::Init` became exact with it. An accessor
  `GetPitch()` gives the same bytes in both. Try one of them where
  `DIRSURF.cpp`, `DDrawSurfacePair.cpp` and `DDrawShadeBlit.cpp` write the
  product out.
- `Scale(n)` returns `lPitch * n`; the name says nothing of rows.
- `Clear(i32 white)` takes a `b32`.

## The init structures

- Retail's messages in `CFaderMgr::Add` call the argument `pInit`, the object an
  "init class" and its subclasses "derived class". Rename `CFaderConfig` to
  `CFaderInit`, and `CShapeFaderConfig`, `CLightFaderConfig`, `CSineFaderConfig`,
  `CRadialFaderConfig`, `CFlatFaderConfig`, `CMeshFaderConfig` to
  `CFaderShapeInit` and so on, with their headers. Inferred names. `Attract.cpp`
  uses the light and sine ones.
- The messages call the kind `nFaderType`: `FaderKind` becomes `FaderType` with
  `FADER_TYPE_*`, `FaderConfigKind` becomes `FaderInitType` with `FADER_INIT_*`.
  The tags were checked: `Add` switches on 0 to 5 in the order shape, light,
  sine, radial, flat, mesh, and compares the tag with 1 to 6 in the same order;
  0 is the untagged base.
- Fields that the fader classes already name otherwise: `m_clearMode` is
  `m_clearToBlack`, `m_spanCount` is `m_edgeWidth`, `m_durationPercent` and
  `m_intensityPercent` are `m_bandPercent`, `m_primeSource` is
  `m_backgroundSurface`, `m_reverseOrder` is `m_disperse`. `Attract.cpp` writes
  `m_clearMode` and `m_intensityPercent`; the parameter `intensityPercent` of
  its three sine fades is the same number.
- `FaderConfig.h`, `FaderConfigKind.h`, `FaderKind.h` and `FaderSettings.h` were
  on no lane's file list in this round.

## Other files

- `CFaderMgr::SetDefaults` is `Init` (`GruntzMgr.cpp`, one call): it sets the
  initialized flag and its caller treats false as a failed start. Its partner is
  now `CFaderMgr::Term`. Inferred.
- `FaderSine.cpp` includes `GameRand.h` inside `namespace {}`, as
  `WwdFactoryObject.cpp` does, because retail has a second and third copy of
  `s_holdrand` among the COMMON data (0x2c2798, 0x2c27a8 beside 0x2c1288). Three
  copies mean three differently named inline functions, one for the game and one
  for each library; a namespace is not what the team wrote. In the Claw and
  Get Medieval builds the same expression calls `rand()`. Give each library its
  own header with its own name; the two rows of
  `config/retail/data_compgen.tsv` for each follow.
- A name for the colour key -1, as the ddraw lane proposed, has one more site:
  `CFaderLight::BeginFade`.

## Names-in-front rows

Filled from `gruntz names-in-front` on the lane's final source:

- `fadersine`: 13 to 28 (and the same 16 of every 32 from there) turn
  `GetFrameCount` exact; no count costs the unit anything.
- `fadershape`: 27 to 29 turn `RenderPartialRoll` exact and keep `RenderFrame`.
  `Init` does not change with the count; it waits for the accessor above.
- `faderflat`: no count turns `RenderFrame` exact (99.27 now and with half of
  the counts).
- `faderlight`: no count turns `RenderFrame` exact (99.44 now, 98.53 to 99.44).
