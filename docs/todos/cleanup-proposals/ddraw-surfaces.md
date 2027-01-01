# Proposals of the ddraw-surfaces lane

Nothing here is applied unless it says so. "Measured" means compiled in the
lane's tree and taken out again.

## The engine library is compiled with /Ob2

- `ddrawsurfacemgr`, `ddrawsubmgrpages` and `ddrawsurfacepair` are built with
  `cpp-ob2` now, as `gamelevel` is in the level-map lane. The flag alone moves
  none of their 172 functions; with it the calls that retail expanded are
  written as calls, and `SaveSnapshot` and `LoadSnapshot` became exact.
- **Other units of the library**, measured one at a time with the flag and no
  source change: `wwdgameobject`, `animgr`, `cimage`, `ddrawworkerregistry`,
  `levelplane`, `wwdgameobjectrender`, `gamelevelmove`, `wwdspatialmgr` and
  `anirecord` do not change at all. `dynamicmgr` and `aniadvancecursor` move in
  one function each, and that one is below 100 already (`LoadObjects` 97.16 to
  85.23, `CAniAdvanceCursor::Advance` 94.29 to 63.81). Set the flag for the
  library and look in each unit for a retained body whose code stands expanded
  in its callers: a file-local `static inline`, a macro or a twin body is the
  sign.
- **Not /Ob2**, measured: `dirsurf`, `ddpagemgr` and `databuffer` lose
  functions that retail keeps as calls. So DDrawMgr and the Smacker player are
  libraries of their own, beside the engine. The three tile image sets have
  another flag set and were not measured. `soundmgr` loses four functions
  (`ConfigurePrimaryFromFirstCue`, `~CSound`, `LoadCueFromSource`,
  `LoadCueFromFile`) although it lies among the engine's objects: the calls that
  ours has there are worth a look.
- A function with a `CString` or another object to destroy is not expanded
  under /Ob2 either: `CDDrawPaletteRegistry::Unload` and `ClearPalettes` are two
  written bodies.

## `include/DDrawMgr/DDSurface.h`

- **`IsLost()` and `Restore()`** as inline members of the surface class:

  ```cpp
  b32 IsLost() {
      return m_ddSurface == NULL || m_ddSurface->IsLost() != DD_OK;
  }
  HRESULT Restore() {
      return m_ddSurface->Restore();
  }
  ```

  `DDrawSurfacePair.cpp` has them as the file-local `IsSurfaceLost` and
  `RestoreSurface`; both `RestoreIfLost` are exact with them in the plain form
  and were not without (85 and 99). They read `m_ddSurface` itself, not its
  accessor. The states lane found the first in six more files. `Restore(RECT*,
  i32)` of today is `FillRect`.
- **`GetPitch()`**: `DrawCross` still writes `m_surface->m_apiDesc.lPitch`.
  `PixelOffset(x, y)` is proven by one more function: `DrawBox` is exact with
  it and was 91.75 with the product written out. In `DrawCross` the two
  spellings take turns at 100 and 99.84 with the headers in front.
- **The names follow dibmgr.** The surviving `CDib` is the twin of this class:
  `Init` takes a size, bytes or a file name, the file form tests `.BMP`, `.PCX`
  and `.PID` in the order of `LoadByExt` and falls back to a resource, and the
  parts are `InitBmp`, `InitPcx`, `InitPid`, `InitRes` and `Term`. The verdicts
  for the functions that create a surface say so, and the same holds for
  `ResolveEx`, `LoadByExt` and `LoadKeyed` in `Image.h` and for `CreateOverlay`,
  `CreatePrimary` and `CreateZBuffer` in `ddrawmgr.h`: `Init`. In retail's
  vtables the form with a size stands last of the three in both classes, where
  cl puts the overload declared first. Inferred: no name of the
  class is in any binary.
- **A name for the colour key -1** (no key), which `DIRSURF.cpp`,
  `DDSurfaceKinds.cpp`, `DDrawSurfacePair.cpp` and `CDDrawShadeBlit` use, and an
  enumerator for bit 1 of `m_dontOwn` (`m_flags`): do not release.
- **Types**: `b32` for the results that `DIRSURF.cpp` and `DDSurfaceKinds.cpp`
  define so; `HRESULT` for `Flip`, `Blt`, `BltEx`, `BltFast`, `SetColorKey` and
  its three forms (the decorated name changes); `RECT*` for `struct tagRECT*`;
  `b32 append` for the last argument of `SaveFile`, `SaveDispatch`, `SaveBmp`,
  `SaveRle16` and `SaveTga`.
- `g_lut16`, `g_imageCache` and `EnumSurfacesCallback` are used by
  `DIRSURF.cpp` only. The three `extern` lines can go when the two globals take
  their names.
- The pivot of `ImageRotateBlit` and of `RotateBlit`, `ScaleBlit` and
  `RotateScaleBlit` (`i32*`, two numbers) is a `POINT*`.

## `CVirtPage::Copy` is an inline member

- Retail keeps its body (0x3a1d0) among the inline copies at the end of
  `CreditsState.cpp`'s object, the jump table names it `Copy`, and its code
  stands expanded in `CreateOverlay`, `CopyBackToOverlay`, `CopyOverlayToBack`,
  `CMenuTree::PresentFrame`, `CCreditsState::StepVideo` and twice in the booty
  state. Today it is the function `CopyPage` in `DDrawSurfacePair.h`, and
  `CreditsState.cpp` defines the member around it, because
  `CCreditsState::OnUpdate` calls it and ours would expand it (94.42).
- **Measured**: as the inline member every one of those functions keeps its
  score, and `OnUpdate` calls it and is exact when three statements of it are
  inline calls as well: the test for a lost surface (`IsLost` above), the flip
  and copy as an inline on `CWap` that calls the one on the pages, and one more
  inline behind it, for which the test of the running sequence was used
  (`s != NULL && !s->IsPlaying()`). Without the third it is expanded: the
  budget is 64 where the body costs 60. The third is a guess, the first two
  have other users.
- `FlipFrontAndRestoreOverlay(CDisplayBuffers*)` is that second one: an inline
  member of `CDisplayBuffers`, behind an inline of `CWap` or `CState`, since
  all four places pass `m_world->GetDisplayBuffers()`.

## Objects and files

- **`DDrawSurfacePair.cpp` is at least three objects.** Retail's inline copies
  stand at the end of an object: those of `CAniFrameRecord` (0x165780) behind
  `CAni`, those of `CDDrawPaletteResource` (0x165d90 to 0x165dd0) behind
  `CDDrawPaletteRegistry`. So: up to `CAni::DeleteAll`; the palette registry;
  from `CArchiver::SetName` on. By class there are more, in this order: the
  transient draw list, `CVirtPage`, the front page, `CRenderState`, `CLogic`,
  `CLogicMgr`, `CAni`, the palettes, `CArchiver` and `CFileMem`, the transient
  items.
- **The empty `CVirtPage::BlitDirtyRect`** (0x164650) stands between the two
  functions of `CDDrawFrontSurface`, as `RestoreIfLost` of that page does
  (moved there in this lane). It is probably the front page's, and the first
  argument of `CSprite::BltDirtyRegions` and `CWwdDotObject::BltDirtyRegions` the
  front page.
- `DDPageMgr.cpp` holds `CSmackMgr` and nothing else: `SmackMgr.cpp`.
  `DDrawSurfaceMgr.cpp` is `Wap.cpp`, `DDrawSubMgrPages.cpp` is `PageMgr.cpp`
  (or what its class is called).
- The engine classes (`CWap`, `CWapObj`, the pages, `CLogic`, `CAni`, the
  managers) are not DDrawMgr's: another project with other flags. Their files
  stand in `src/DDrawMgr`, `src/Gruntz`, `src/Image` and `src/Wwd`; `src/Wap32`
  exists.

## `CAni`

- `Build` takes the bytes and moves its parameter over them (done: one line in
  `AniElement.h`; the function is exact). The macro
  `DELETE_ANIMATION_SEQUENCE_CONTENTS` is gone: it was `DeleteAll`, which /Ob2
  expands.
- `ANI_FRAME_RECORD_BYTES` belongs beside `CAniFrameRecord` in
  `AniRecordView.h`, where `Parse` can take `u8*` too.

## `SmackMgr.h`

- `b32` for the results that `DDPageMgr.cpp` defines so.
- The union of `m_forceSingleRow` and `m_interlaced` is one member,
  `m_interlaced`. `DDPageMgr.cpp` uses that name only; the constructor the other.
- A name for -1, play for ever (`Pump`, `Advance`, `PlayList`, and the callers
  in `CreditsState.cpp` and `GruntzMgr.cpp`).

## Smaller things

- `FileMem.h`: an enum for the mode of `CArchiver::SetName`, 0 to write and 1 to
  read; `b32` for the virtuals that `DDrawSurfacePair.cpp` defines so.
- `GameLevel.h`: the level's flag 4 that `CWap::Init`, `Demo.cpp` and
  `PlayAssetLoad.cpp` set and `GameLevel.cpp` tests needs its name.
- `CreateOverlay` takes `RenderBufferFlags`; the enum stands in
  `DDrawSurfacePair.h`, which includes the header of `CreateOverlay`.
- Repeated code that stays: the two `switch` statements of `Refresh` and
  `BlitIntoDesc`, and the three loops over a colour mask in
  `InstallColorFormat` and `CDirectDrawMgr::ComputeColorMasks`. The report lines
  around them (126 to 213 in DIRSURF.CPP, 2092 to 2210 in DDRAWMGR.CPP) leave
  room for the code written out, not for a call.
- `FlipVertical` (92.47): 50 more forms of the three loops, pointers, a named
  row, `PixelOffset` and the accessors included, do not stop ours from keeping
  `height - y` as a counter. `ShadeBlt`: the order of the three channels in the
  source changes nothing.
- The jump table was asked for the names of the surface and of the pages
  through the only functions of the game that mention them: `SaveScreenshot` and
  `EngStr_RenderText` (the surface class as argument; 322 class names) and the
  two groups of three in `Tools.cpp` that do the same for the front, the back
  and the overlay page (some 10^12 names). No sensible name came out of either.
- `ShadeRect` was exact twice in this lane, before each of its two rebases, and
  is at 94.59 with today's headers: only the order in which the three channels
  are ORed differs. It is a candidate for a names-in-front row.
