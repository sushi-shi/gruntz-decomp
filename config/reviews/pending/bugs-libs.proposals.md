# bugs-libs: what was found and not marked

Scope: every folder under `src/` and `include/` except `Gruntz`. Remarks went into functions whose
best score is 100.

## 1. Leads for matching lanes: suspected faults in functions below 100

Each may be ours and not the game's.

| function | file | what looks wrong |
| --- | --- | --- |
| `CDDrawShadeBlit::BlitShadedForward` | `src/ShadeBlit/DDrawShadeBlit.cpp` | The same four faults as in `BlitCopyForward`, which matches: `Lock` is not tested, the branch for the left side ignores `clip->right`, the run at the right side stops in front of `clip->right`. In `SHADE_RUN` a doubled last row also writes the row below `dst->bottom`. |
| `CDDrawShadeBlit::BlitShadedMirrored` | `src/ShadeBlit/DDrawShadeBlit.cpp` | As in `BlitCopyMirrored`, which matches: rows begin at `m_width` and not at `m_width - 1`, `Lock` is not tested, the branch for the left side ignores `clip->right`. |
| `CDirectDrawSurface::ShadeBlt` | `src/DDrawMgr/DIRSURF.cpp` | Both `Lock` results are used without a test (beside the remark that stands there). |
| `DrawTexturedPolygon` | `src/DDrawMgr/ImagePolyClip.cpp` | The mask of the texture's rows comes from its width and not its height, so a texture that is not square is read past its end. Neither `Lock` is tested. `RotateRasterize` answers true even where this refuses a width that is no power of 2. |
| `CAniAdvanceCursor::Advance` | `src/Wwd/AniAdvanceCursor.cpp` | The time that is left when a record ends is dropped, so each record lasts up to one frame too long and animations run slow at a low frame rate. |
| `CDynamicMgr::LoadObjects` | `src/Wwd/DynamicMgr.cpp` | There is no case for `CLASSID_WWD_DOT_OBJECT`, though `WriteSnapshot` saves such an object; the whole load fails. The early ways out leave `g_wwdObjIdCounter` at the object's id. |
| `CFaderFlat::RenderFrame` | `src/FaderMgr/FaderFlat.cpp` | The second row of each pair is not held against the end of the band, so an odd band writes one row too many, at the end behind the surface. The copy below stops at `height - 1` and never draws the last row. |
| `CWorldMgr::InflateMainBlock` | `src/Wwd/WorldMgr.cpp` | The length is tested against `destLen + m_headerSize`; the room is `destLen - m_headerSize`. |
| `CWorldMgr::LoadWwd` | `src/Wwd/WorldMgr.cpp` | A level without a main plane goes to `SetScrollPosition`, which uses `m_mainPlane` without a test. |
| `CWwdGrid::Setup` | `src/Wap/WwdGrid.cpp` | `m_bounds` is stored before the rectangle is put in order, so the sizes and the bounds differ for a rectangle that is turned round. |

## 2. Doubtful cases, not marked

- `CNetMgr::AddProvider` (`src/NetMgr/NetMgr.cpp`) keeps the GUID pointer of the enumeration callback.
  The name is copied. Whether DirectPlay keeps the GUID alive is not shown by the code.
- `CInputDevice::SetProperty` (`src/DinMgr2/InputDevice.cpp`) counts `DI_PROPNOEFFECT` as a failure, so
  such a joystick would be refused. No driver known that answers so; the game opens no joysticks.
- `CDirectSoundBuffer::Restore` (`src/Dsndmgr/DSndMgr.cpp`) asserts `m_pDSBuffer == NULL` and then uses
  it. Asserts leave no trace in retail, so this may be our slip: worth a look at the debug build.
- `CDirectSoundBuffer::SetFrequencyOffsetPercent`: an offset below -100 wraps and is held at the
  maximum. No caller passes one.
- `ParseWaveChunks` believes a data chunk that is longer than the file.
- `CDirectDrawSurface::Init` with another bit depth gives `ddpfPixelFormat` no flags, so DirectDraw is
  not told what `dwRGBBitCount` means. Needs a word from the DirectDraw documentation.
- `CDirectDrawMgr::WrapAttachedSurface`: `GetAttachedSurface` adds a reference, and `Term` never releases
  a surface that was handed in. The chain dies with the primary surface, so it may not matter.
- `CDirectDrawMgr::Clear` releases `m_device` and leaves `g_directDraw`, which `CreateDevice` would use
  again. Only the unused `Init` sets it.
- `CVirtPage::BlitDirtyRect` has an empty body, so `BltDirtyRegions` of every object does nothing. It
  may have been switched off on purpose.
- `CImage::BlitShade`: without an override the shade mode of the last sprite drawn from the picture
  stays. The game also sets modes on whole image sets, so this may be meant.
- `CImageSet::SetKey` cuts a name at 63 characters, and `CImageSetMgr::RemoveImageSet` looks for the cut
  name. No name is that long.
- `CPlane::Read` stops a picture set's name at its terminating zero and never steps over it. If the
  names in a file are separated by zeros, only the first set of a plane is read. No level file was
  at hand to look at.
- `BuildColorChannelTables` rounds both halves down, so blending a color with itself darkens it a step.
- `FontRenderer` writes 16-bit pixels only and has no test of the depth, and `Font` has no test that a
  character is below `m_glyphCount`.
- `CFader::RunFade` subtracts the two clock values as floats. Whether that loses precision after some
  hours depends on the compiled code, which was not looked at.
- `CSmackMgr::CloseSmacker` closes the archive before the movie that reads from it.
- `CGameMgr::SpinWaitForMs` waits one millisecond longer than asked.
- `WriteCurve` is marked (its numbers run together). The effect in the game is not worked out: a grunt
  takes its motion from this after a load, and `CGrunt` compares `m_motion.m_position` of two grunts.

## 3. Bugs in files that carry no remarks

Taken from Monolith's own source, or named by the coordinator as such (`ButeMgr`, `RegMgr`).

### CryptMgr (`src/CryptMgr/CryptMgr.cpp`)

- The constructor and `SetKey` pass `sizeof(key)`, the size of a pointer: only the first four
  characters of a key count.

### RezMgr (`src/RezMgr/rezmgr.cpp`, `rezfile.cpp`)

- `CRezMgr(const char*, BOOL, BOOL)` calls `CRezMgr();`, which builds and drops a second object and
  leaves this one unset.
- `CRezMgr::Reset` closes first, which deletes `m_sFileName`, and then opens `NULL`.
- `GetRezFromPath` and `GetRezFromDosPath` take `i <= 1` for a path without a directory, so a directory
  with a name of one letter is ignored and the root is searched.
- The same two hold 31 characters for the name and 255 for the directory, and `GetDirFromPath` holds 63,
  all without a test.
- `GetRezFromDosName` and `ReadEmulationDirectory` copy an extension into 5 characters; `StrToType`
  writes outside its 4 bytes for a longer one. A folder opened as an archive that holds a file with an
  extension of five letters damages the stack.
- `CRezItm::Read` behind the end works out a huge length, for the difference has no sign.
- `CRezItm::GetChar` returns an unset character at the end.
- `CRezFileSingleFile::ReallyOpen` tests `>` and opens one file more than the limit; `Read` ignores its
  answer and goes on with a NULL file.

### ButeMgr (`src/ButeMgr/ButeMgr.cpp`, `include/ButeMgr/ButeMgr.h`)

- `ScanTok` puts a token into `m_szTokenString[80]` without a test, so a string of 80 characters or more
  in an attribute file runs over the members behind it.
- `Set...` puts a new attribute into `m_auxTagTab` or `m_newTagTab`, and `Get...` and `Exist` look only
  into `m_tagTab`, so a new value cannot be read back.
- `Save` leaves these two tables filled and does not move their contents to `m_tagTab`. A second save
  finds the new attributes in the file, writes the value for "not found" over them (`INT_MIN` for a
  number) and adds them once more.
- `Parse` from a file leaks the stream when the file is missing, and `Parse` from a resource frees an
  array with plain `delete`.
- `Save` writes over the old file without cutting it off, so a shorter result keeps the old end.
- `CSymTabItem::operator=` goes by its own type and not the other's, so setting an attribute to another
  type copies through the wrong pointer.
- `ScanTok` ignores the answer of the call to itself, so a bad symbol after a blank is not reported to
  the caller.
- `GetFloat` and `GetDouble` answer `FLT_MIN` and `DBL_MIN` for a missing value, the smallest positive
  numbers, where `GetInt` answers the most negative one.

### RegMgr (`src/RegMgr/RegMgr.cpp`)

- Both `Get` with a buffer go to the default when the buffer is NULL and copy the default into it.
- `DeleteSubKey` looks under the company key; the sub key was made under the version key.
- `SetSubKey` leaves the old key open, and `Init` leaves four keys open when it fails.
- `Get` does not test that the default fits the buffer.

### DibMgr (`src/DibMgr/Dib.cpp`, `DibMgr.cpp`)

- `CDib::Blt` cuts a picture at the left and the top but still copies from its first column and row, so
  the wrong part is shown; one that lies wholly outside gives a negative length.
- `CDib::InitPid` tests the caller's flags for transparency and not the file's; `InitRid` does the same.
- `CDib::InitBmp` from memory skips `sizeof(BITMAPINFO)` for 24 bits, four bytes too many.
- `CDib::Init` with 16 or 24 bits takes the width for the pitch, though the rows are filled up to four
  bytes. `Invert` uses the width for 8 bits too.
- `CDib::FillRect` takes the right side as outside and the bottom as inside.
- `CDib::Save8` does not fill up its rows.
- `CDib::InitPcx` lets a run go past the row, in front of its buffer.
- `CDibMgr::RemovePal` does not clear `m_pCurPal` as `RemoveAllPals` does.

### Lith (`src/Lith/baselist.cpp`, `virtlist.cpp`, `dprintf.cpp`)

- `InsertAfter` and `InsertBefore` handle a NULL neighbour and then go on through it, for want of a
  `return`. Nothing in the game calls them.
- `dprintf`: "LPT2" selects LPT1, and "FILEAPPEND" opens the file for writing, empties it and closes it.
  The output is switched off in retail.
