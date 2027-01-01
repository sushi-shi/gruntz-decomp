# Proposals of the engine lane

"Fits" is the test of `gruntz verify thunk-order`, with the chance that an
unrelated name fits. "Budget" is the inline budget of cl 5.0 as `gruntz walls
inline-trace` prints it.

## Names the jump table gives, in files of others

| ours | retail | slot | chance | grade |
| :-- | :-- | :-- | --: | :-- |
| `CGameApp::InitDefault(HINSTANCE, char*)` | `int Init(HANDLE, LPCSTR)` | 0x80d20 | 0.22% | proven |
| `CGruntzApp::Init(HINSTANCE, char*, char*, char*, int, int, int)` | `int Init(HANDLE, LPCSTR, LPCSTR, char*, ...)`, three numbers | 0x80930 | 0.27% | likely |
| `CGameApp::InitInstance` | `Init`, the third overload | no jump | | inferred |
| `CAniMgr::FindAnimation` | `CAni* GetAni(const char*)` | 0x6b2a0 | 0.20% | proven |
| `CLogicMgr::FindTemplate` | `CLogic* GetLogic(const char*)` | 0x9cab0 | 0.17% | proven |
| `CDynamicMgr::NextSpriteChild` | `CSprite* GetNextSprite()` | 0x31250 | 0.05% | likely |
| `CWapObj::IsReady` | `virtual int Init()` | 0xd5da0 | 0.45% | likely |

- **The application's three `Init`.** At 0x80d20 one of eight signatures fits:
  `hInstance` is a `HANDLE` (`void*`, not `HINSTANCE__*`), the name is a
  `const char*`, the result an `int`. At 0x80930, 15 of 864 signatures fit, where
  chance gives two or three. All 15 return `int` and begin with `void*,
  const char*, const char*, char*`, the types of the first slot. They leave the
  three numbers open between `int`, `unsigned int` and `unsigned long`, so the
  slot alone does not prove this one. To change together: `Wap32.h`,
  `GameApp.cpp`, `GruntzApp.h`, `GruntzApp.cpp` and the caller in `WinMain.cpp`.
  This was the open row of `cleanup-shell.md`.
- **How the others were found.** `GetAni` is one of two names tried, `GetLogic` the
  only one. `GetNextSprite` came out of a sweep that has other hits; it is the
  plain one among them and follows the scheme, hence likely.
- **`CWapObj::Unload` is then `Term`**, in all its overrides. Inferred: no class
  of the game's objects has the function, so nothing tests it.
- `CGameApp::ShowError` fits its slot (0.59%) and `CGruntzApp::ShowError` does
  not, so the name is wrong: 120,000 names of the form verb, error word, ending
  gave nothing sensible for the two together.
- `CAni::RecordAt` (0x6b270) names the record's class. 400,000 pairs of a getter
  and a class fit no more often than chance. With the scheme of the registries
  (`Get<X>` returns a `C<X>*`) the plainest ones left are `CAniPage` and
  `CNode`; `GetStep(int)` fits with `CAniElement*`. Not enough to rename.
- `CLevelPlane::WorldToViewport` (0xa000) as a member of `CPlane`: 353 of 95,920
  names fit. `WorldToLocal(long*, long*)` is the plainest; a lead only.

## Outside evidence on the engine's classes

Claw (8 builds) and Get Medieval (5) were compiled with `/GR` in the game's own
project only, as Gruntz was. Both hold `CGameApp`, `CGameMgr`, `CGameWnd`,
`CState` and `CWapX` in RTTI; Claw also `CWapObj`, `CPage` and `CVirtPage`. Neither
has a class of this lane beyond the first three. None of their builds is an incremental link, so none has a
jump table. The three level editors have no engine class in RTTI or in their
runtime class names.

## Helpers

- **`CLevelPlane::WorldToViewport` is an inline member.** Retail keeps its copy
  among the game's objects (0xa000, ours defines it in `ActionOptions.cpp`), and
  `CDynamicMgr::DrawObjectDebugGeometry` and `DrawObjectSortKeys` hold it expanded
  once each, beside eight calls and one call. Measured with the body in
  `DDrawWorkerHost.h`: ours expands it three times and twice, so at three places
  too many. The six calls in `DrawObjectDebugRect` are right. The two functions fall
  to 62.76 and 34.63 with it, so it waits until they have the inline calls or the
  body cost they lack.
- **`CAni::GetDurationScale()`**, an accessor beside `GetDurationMs`:
  `CAniAdvanceCursor::SetAnimation` loads the float through the coprocessor,
  which cl 5.0 does for a value that passed through a local or an inline result,
  and not for a member that is copied. The source has a local today.
- **`CSprite::SetAnimationByName`** calls `GetAni` and `SetAni` when both are
  inline members (the inline-recovery lane is making them so). Its body repeats
  both today.
- **`LookupObjectById` and `LookupActiveObject`** (`WwdObjMgrInline.h`) are look-ups
  of `CDynamicMgr`. `CDynamic::ResolveCarrier` and `Archive` are exact with the
  first one, so its form is right: the result is set to NULL again after a
  failed look-up.
- **Casts that can go**: `LevelPreview.cpp:102` and `SplashState.cpp:108` cast
  `g_gameAppFrameDeltaMs`, which is unsigned now.

## The two findings of the helper pass

- **`CAni::RecordAt` (0x6b270)** is right in the engine: retail's `Advance` calls
  the copy six times through the jump, and ours calls it too. The copy has to
  come from `CGrunt::SetExit`, which calls it in retail and does not in ours.
  Nothing is left to do in the engine's files.
- **`CAniAdvanceCursor::Advance`** (96.55) does not have every inline decision
  as retail. Retail's code of the five cases that go to the next record shows
  which of their two `RecordAt` are calls: both in `WWDLOOP_AT_PARAM`, the second
  in the next four, none in `WWDLOOP_BEFORE_LAST`; ours has two calls in
  `WWDLOOP_AT_FIRST`. The budget in front of the first `AdvanceToNextRecord` has
  to be 1128 to 1227 and is 1070: 29 to 78 more cost in the function itself, or
  58 to 157 less in the helpers in front. With the relative move written out in
  place of `CSprite::MoveBy` the pattern is retail's, but not the code of the
  move.

## `SoundMgr.cpp`, when it is split

Measured with `/Ob2` and the file as it is: `CSound::LoadFromSource` is exact with
`b32 loaded = LoadFromWave(riff.m_rec);`. Its present body is that function
expanded. `AddCue` in the two loaders, as the flags lane says.

## Types and headers

- `GameLevel.h`: the three grid cell sizes (`i32[2]`) and the three region sizes
  (`LevelDims`) are `SIZE`. `CWwdSpatialMgr::Init` takes `SIZE*` now, and
  `LoadObjectRecords` and `UpdateActiveRegionSizes` of the plane then lose six and
  three copies member by member. Users: `GameLevel.cpp`, `GruntzMgr.cpp`.
- `DDrawPaletteResource.h`: a name for bit 1 of the four loaders' flag and of
  `m_flags`: take the system's twenty fixed colours
  (`PALETTE_RESOURCE_FLAG_SYSTEM_COLORS`).
- `DDrawWorker.h`: the macro `ADD_FRAME_AT` has no user left.
- `Logic.h` and `DDrawSurfaceMgr.h`: the third parameter of `SaveSnapshot`,
  `LoadSnapshot` and of the archive calls is a flag word (`u32`), bit 1 of which
  traces object names; `CDynamicMgr` has it so now, `CWap` still says
  `LogicTypeId`.
- `DDrawWorkerHost.h` and `Wap32.h`: results that `LevelPlane.cpp` defines as `b32`
  are declared `i32`.
- `struct CWwdSpatialMgr` is a class; the forward declaration in
  `DDrawWorkerHost.h` changes with it.

## Files

- Headers named for what they do not hold: `AniRecord.h` (one global) and
  `AniRecordView.h` (the class `CAniFrameRecord`) are one header;
  `WwdGameObjectFamily.h` and `WwdGameObjectFamilyInline.h` declare `CDynamic`,
  `CSprite` and the three classes beside them; `Gruntz/WwdGameObject.h` declares
  the record of a saved object and `CCallbackObject`; `WwdGridShell.h` declares
  `CObjectActivationGrid`; `DrawSubWorkerInline.h` holds one inline member of
  `CRenderSurface`.
- `GameLevelMove.cpp` and `WwdSpatialMgr.cpp` are one object, as the list says
  already: the grid of the spatial manager stands between the two.
