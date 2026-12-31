# Cross-file proposals: Wwd and Wap32

Changes that the files `src/Wwd/*.cpp`, `src/Wap32/*.cpp`, `include/Wwd/*.h`
and `include/Wap32/*.h` call for in files outside them. Each bullet says what
to change, where, and on what evidence. Addresses are retail RVAs.

## Ownership and structure

- **`WapCompress` is zlib 1.0.4 `compress()`.** Compile
  `vendor/zlib-1.0.4/compress.c` as unit `compress`, add
  `0x1853b0 _compress compress 0xa6` to `config/retail/functions_zlib.tsv`,
  delete `src/Wap32/WapCompress.cpp` and `include/Wap32/WapCompress.h`, and
  call `compress` through `<zlib.h>` in `WwdFile_CompressMainBlock`
  (`src/Gruntz/GameLevel.cpp`). Evidence: the body is the vendored function
  statement for statement (the 16-bit length checks fold away); it pushes the
  `"1.0.4"` version string for `deflateInit_`; it sits directly after
  `_uncompress` (0x185320); Get Medieval holds the same bytes.
- **`include/Wwd/WwdFile.h` hand-rolls zlib declarations.** Replace the
  typedefs `Bytef`, `uLong`, `uLongf` and the `extern "C" uncompress`
  declaration with `<zlib.h>`. zlib's `uLong` is `unsigned long`, ours is
  `u32`: `CGameLevel::InflateMainBlock` (`include/Gruntz/GameLevel.h`) uses
  `Bytef` in its signature, so check its mangled name when switching.
- **`gamelevelmove` and `wwdspatialmgr` are one translation unit.** Merge
  `src/Wwd/WwdSpatialMgr.cpp` into `src/Wwd/GameLevelMove.cpp` and the two
  units in `config/units.toml`. Evidence: retail lays out
  `CGameLevel::ApplyMove`..`BroadPhase`, `CObjectActivationGrid::OnFound`,
  `CWwdSpatialMgr::Init`, `??_GCObjectActivationGrid`,
  `??1CObjectActivationGrid`, then every other `CWwdSpatialMgr` function
  (0x1682f0..0x168be5), then `??_GCWwdGrid` and `??1CWwdGrid` (0x168bf0,
  0x168c10), which `GameLevelMove.cpp` pins: one object's functions followed
  by its inline-destructor copies.
- **`wwdobjmgr` and `wwdfactoryobject` are probably one translation unit.**
  0x1591e0..0x15ccc8 is contiguous. 0x15b340..0x15c27d of
  `src/Wwd/WwdFactoryObject.cpp` holds only in-class inline code:
  constructors, destructors and inline virtuals of `CGameObject`,
  `CWwdSpriteObject`, `CWwdDeferredObject`, `CWwdGameObject`,
  `CWwdDotObject`, `CAniAdvanceCursor`, plus `CLogicRecord::Consume`,
  `CGameObject::Notify` and `CDDrawChildGroup::RectsOverlap`, all of which
  `WwdObjMgr.cpp` instantiates or calls. Move those bodies into the class
  headers and let `WwdObjMgr.cpp` emit them; keep
  `CAniAdvanceCursor::BindSprite`..`CWwdSpriteObject::ClampToLastFrame`
  (0x15c290 onward) as the animation cursor's own file.
- **Constructor tag enums go with that merge.** `CWapObj::ENoSeed`,
  `CGameObject::EInlineBase`, `CGameObject::EInlineBaseAndRegion`,
  `CRenderState::EInlineSeed`, `WwdRegion::EInlineSeed`/`EBaseCall`,
  `WwdGridNode::ENoSeed`, `WwdDirtyRect::INLINE_SEED` and the helpers
  `CGameObject::AttachToOwner`, `CWwdSpriteObject::ResetSpriteFields`,
  `include/Wwd/WwdFactoryObject.h` select an inlining variant of one
  constructor per class. Each class has one constructor; the variants exist
  because the split units need different expansions.
- **`CGameMgr::IsActive` and `CGameMgr::HandleCommand` belong in
  `include/Wap32/Wap32.h`.** They are defined in `src/Gruntz/GruntzMgr.cpp`
  at 0x85560 and 0x85580, between `??1CGameMgr` and `??_GCGameMgr`: the
  position of a class's header-inline virtuals in the object that uses it.
  Define them in the class with their `RVA`, as `CGameApp::HandleCommand` is.
- **`CWwdSpriteObject::SetAnimation` belongs in the class.** It is defined in
  `src/Gruntz/Grunt.cpp` (0x58b60), and the macro
  `SET_ANIMATION_AND_MAYBE_ADVANCE` (`include/Wwd/WwdSpriteAnimationInline.h`)
  repeats its body inside `CWwdSpriteObject::SetAnimationByName`. Define it
  inline in `include/Wwd/WwdGameObjectFamily.h`, call it from
  `SetAnimationByName`, delete the macro header. Check each `SetAnimation`
  call in `Grunt.cpp` afterwards: some may be calls in retail.
- **`g_logicTypesRegistered` belongs to `CUserLogic`.** It is defined in
  `src/Wwd/WwdGameObject.cpp`, which never uses it. All 116 references are
  `CUserLogic::RegisterLogicTypesOnce` (inlined into every logic constructor)
  and the `CUserLogic` save and load code, which streams it with the members.
  Its address 0x2bf674 lies between ButeMgr's `g_typeColl` and
  `CButeMgr::ScanTok()::Pos`, outside the Wwd range. Define it with
  `CUserLogic`, probably as a class static.
- **`g_soundEnabled` and `g_soundVolumePercent` need an owner.** They are
  defined in `src/Wwd/WwdObjMgr.cpp`, which neither reads nor writes them.
  Writers: `CGruntzMgr`, `DDrawSubMgr.cpp`. Readers: the sound-cue code in
  `DDrawSubMgr.cpp`, `include/Gruntz/SoundCueInline.h`,
  `CAniAdvanceCursor::Advance`. A string used by the animation registry lies
  between `g_wwdObjIdCounter` (0x21ab14) and them (0x21ab20), so the address
  does not prove this unit. The initial value 100 is `VOLUME_PCT_MAX`.
- **One tile probe and one set of resolvers in `CGameLevel`.** `PROBE_TILE`
  (`include/Gruntz/GameLevel.h`), `CGameLevel::AxisProbe` (`GameLevel.cpp`)
  and the inline `BacktrackRightX`/`LeftX`/`BottomY`/`TopY`
  (`GameLevelMove.cpp`) restate `ResolveRightX`/`LeftX`/`BottomY`/`TopY`
  (0x167a20..0x167d80, no caller). One model gives both sets of bytes: the
  resolvers are inline and call an inline probe; expanded inside `MoveStep*`
  the probe sits at inline depth 2 and stays a call to `AxisProbe`, while the
  retained resolver copies expand it. Make `AxisProbe` the inline that
  `PROBE_TILE` stands for, call the `Resolve*` functions from `MoveStep*`,
  delete the `Backtrack*` copies.
- **`CDDrawChildGroup::RectsOverlap` is its own inline.** The free function
  `CDDrawRectsOverlap` (`include/Wwd/WwdRectOverlapInline.h`) is the body of
  `RectsOverlap` (0x15bfb0; Claw and Get Medieval hold the same bytes) as
  expanded in `BoxesOverlap`. Define `RectsOverlap` inline in
  `include/DDrawMgr/DDrawChildGroup.h` and delete the free function.
- **`CWwdGameObject::Clear` is its own inline.** The macro
  `CLEAR_WWD_GAME_OBJECT_CHILDREN` is the body of `Clear` (0x166810) as
  expanded in `Setup` and `Unload`.
- **`include/Wap32/Object.h` is empty.** Delete it and its includes (about
  180 files).

## Renames

- **`CGameMgr::m_frameGate` is the pause flag.** Rename to `m_paused`,
  `GetFrameGate` to `IsPaused`, `ToggleFrameGate` to `TogglePause`
  (`include/Wap32/Wap32.h`; users in `src/Gruntz/GruntzMgr.cpp`,
  `GruntzMgrCmd.cpp`, `Play.cpp`, `StatusBarMgr.cpp`, `Multi.cpp`).
  Evidence: `CGruntzMgr::FinishLevel(b32 pauseGame, b32 pauseMusic)` receives
  `ToggleFrameGate()` as `pauseGame`; `CGruntzMgr` sets the member around
  `RequestMultiplayerPause`; the tick returns early while it is set.
- **`CGameObject` rectangles follow the editor labels.** `m_extent` to
  `m_moveRect`, `m_area` to `m_hitRect`, `m_switchRect` to `m_attackRect`,
  `m_strideX`/`m_strideY` to `m_moveResX`/`m_moveResY`; with them
  `HasMovementBounds`/`HasHitBounds`/`HasAttackBounds` to
  `HasMoveRect`/`HasHitRect`/`HasAttackRect` and `ExtentAt`/`ExtentsOverlapAt`
  to `MoveRectAt`/`MoveRectsOverlapAt`. Evidence: the editors label the
  object-record fields Move Rect, Hit Rect, Attack Rect, xMoveRes, yMoveRes
  (`docs/oracles/level-editor-labels.md`), `PlaneObjectRecord` already uses
  those words, and `CLevelPlane::ReadObjectRecord` copies one into the other.
- **`WwdHeader` and `WwdPlaneHeader` fields follow the editor labels.**
  `m_levelName` to `m_name` (Name), `m_created` to `m_birth` (Birth),
  `m_tileDirectory` to `m_imageDir` (Image Dir), `m_palette` to `m_palRez`
  (Pal Rez), `m_imageDirectory` to `m_imageSet` (Image Set 1 to 4),
  `m_imagePrefix` to `m_prefix` (Prefix 1 to 4);
  `WwdPlaneHeader::m_movementXPercent`/`m_movementYPercent` to
  `m_xPercent`/`m_yPercent` (X Percent, Y Percent). Users are in
  `src/Gruntz/GameLevel.cpp` and the level-plane code.
- **The bump family has one word.** `CGameObject::m_collisionLogic` to
  `m_bumpLogic`, `m_hitOther` to `m_bumpSource`, `m_collMask` to
  `m_bumpTypeMask`, `NotifyCollision` to `NotifyBump`, `CollisionBits` to
  `BumpBits`. Evidence: the record is created by `EnsureBumpLogic` and
  `AddLogicBump`, and "LogicBump" is the name the game registers.
- **`CGameObject::Notify` is the hit notification.** Rename to `NotifyHit`:
  it applies hit damage or dispatches `m_hitLogic` with `m_hitSource` set,
  beside `NotifyCollision` for bumps. Its one caller is
  `CDDrawChildGroup::CollideBroadcast`.
- **`CGameObject::m_shadow` is the previous dirty rectangle.** Rename to
  `m_lastDirty`: `BltDirty` copies `m_dirty` into it, the `BltDirtyEx`
  functions restore the union of both, `InvalidateChildShadows` clears it.
  `m_posCache` to `m_listPos`: the object's `POSITION` in its owner's list.
- **`CWwdSpatialMgr::PruneCount` clears.** Rename to `Clear`: it empties the
  three grids, prunes the active group's orphans and returns how many regions
  it removed (callers in `src/DDrawMgr/LevelPlane.cpp`,
  `DDrawWorkerHost.cpp`).
- **`CWwdGameObject` is the container object.** Its class id is
  `CLASSID_WWD_CONTAINER_OBJECT`, `CDDrawChildGroup::CreateContainerObject`
  makes it, and it owns the child list; yet most uses cast list children to
  it as the common object type. Type those sites `CGameObject*` (or
  `CWwdSpriteObject*` where they use sprite members) and name the class for
  what it is.
- **`UNINIT_FILL` belongs to the menu code.** `0xeeeeeeee` as "unset" is used
  only by `CMenuItem` (`m_hitLeft`, `m_fixedCenter`); move it from
  `include/Wap32/CoordUnset.h` to the menu header under a name that says so.
- **Header file names.** `include/Wwd/WwdGridShell.h` declares only
  `CObjectActivationGrid`; `include/Wwd/WwdAniDrawValue.h` declares only
  `AnimationEventCode`. Name each for what it declares.

## Retypes

- **Tick globals are unsigned.** `g_gameAppNowMs`, `g_gameAppFrameDeltaMs`,
  `g_framePacingEpochMs`, `g_gameAppTimerRemainingMs`
  (`include/Wap32/GameApp.h`) hold `timeGetTime()` values or differences and
  every reader casts to `u32` (`GameApp.cpp`, `LevelPreview.cpp`,
  `SplashState.cpp`): declare them `u32` and drop the casts. The data symbols'
  mangled names change.
- **`HandleCommand` takes an `int` id in the engine classes.**
  `CGameApp::HandleCommand` and `CGameMgr::HandleCommand` take
  `GruntzCommandId`, a Gruntz enum, in classes Claw and Get Medieval share
  (`CGameWnd::OnCommand` holds the same bytes in all three games). Retype the
  parameter in the bases and in the `CGruntzApp` and `CGruntzMgr` overrides
  together; `Wap32.h` then no longer includes `Gruntz/GruntzCommandId.h`.
- **`CGameApp::Init(windowClassFlags)` is `GameWindowFlags`.** It fills
  `GameInfo::m_windowClassFlags`. `CGruntzApp::Init` overrides it, so both
  change together.
- **Booleans declared `i32` in other headers become `b32` with
  `true`/`false`.**
  - `include/DDrawMgr/DDrawChildGroup.h`: results of `AddObject`,
    `AttachSprite`, `BoxesOverlap`, `RectsOverlap`, `CheckSortOrder`,
    `IsKindUnique`, `LoadObjects`, `SerializeObjects`, `DeserializeObjects`,
    `DispatchSerializationToObjects`, `WriteObjectSnapshots`; parameters
    `InsertSorted(addToMaps)` and `UpdateObjects(advanceClock)`.
  - `include/Gruntz/WwdGrid.h`, `WwdGridIter.h`: results of `Setup` and
    `Add`; parameters `Query(doRemove)`, `CWwdGridIter::Start`/`Init(remove)`.
  - `include/Gruntz/AniAdvanceCursor.h`: results of `Serialize`,
    `Deserialize`, `SerializeDispatch`; parameter
    `RestartAnimation(resetElapsedTime)`.
  - `include/DDrawMgr/LogicRecord.h`: results of `Init` and `Consume`.
  - `include/Image/ImageSet.h`: results of `FindFrame` and `ReloadFrame`.
  - `include/Gruntz/GameLevel.h`: result of `BroadPhase`.
  - Overrides of `CWapObj::IsLoaded`/`IsReady`, `CGameObject::Setup`/
    `SerializeDispatch`, the `CGameWnd` handlers, `CGameMgr::Run`/
    `PerFrameTick`/`IsActive`/`HandleCommand` and `CGameApp::Init`/
    `InitInstance`/`HandleCommand` in other files still spell `i32`; the
    bases are `b32`.
- **Animation event codes are `AnimationEventCode`.**
  `CAniAdvanceCursor::m_currentEventCode`, `m_pendingEventCode` and the
  result of `Advance` hold only that enum (0 is `ANIM_EVENT_NONE`, -1 is
  `ANIM_EVENT_NO_ANIMATION`); they are `i32` in
  `include/Gruntz/AniAdvanceCursor.h`.
- **`CLogicRecord::Init(flags)` is `LogicRecordFlags`.** The object code
  passes template flags or 0 and reads them back as `LogicRecordFlags`.
- **The third parameter of `CDDrawChildGroup::DeserializeObjects` is a flags
  word.** It is declared `LogicTypeId`, but the body tests bit 0 to trace
  object names.
- **`CWwdGrid::Setup` copies a `RECT` into a `WwdRect` with `memcpy`.** One of
  the two types is wrong: either the parameter is a `WwdRect` or `m_bounds`
  is a `RECT`; retail copies the 16 bytes as one object.
- **`CWwdSpatialMgr::Init` takes six `i32*` pairs.** Each is read as `[0]`
  and `[1]` of a width and height: `SIZE*` (or `CSize*`) in
  `include/Wwd/WwdSpatialMgr.h` and at the caller in `CGameLevel`.
