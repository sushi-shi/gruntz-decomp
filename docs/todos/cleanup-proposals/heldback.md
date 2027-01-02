# Proposals: what earlier lanes held back to keep a score (heldback)

Read in full: the 95 files of `docs/todos/cleanup-proposals/`, the rename rows and the `keep` verdicts
of `names.tsv` and `globals.tsv` that name a score, `state-drops.tsv`, `syntactic-recovery.tsv`,
`rule-exceptions.tsv`, and the comments of `src/` and `include/`. Each candidate has one row. "Count"
means that the code is retail's again with another number of names in front.

## Applied now

| note | what was held back, and why then | what is in now | score effect |
| :-- | :-- | :-- | :-- |
| `match-c`, `steps-b`, `inline-recovery` | `ScreenTile(grunt)` as a member; four functions lost their 100 | `CGrunt::GetScreenTile()` at 80 sites; `GetCurLocation()` in seven functions whose calls ask for it | `FindClosestGrunt` 100 to 97.72 by count; `SetFinalDestination` 99.96 to 0.00, which reads so on main too; `UpdateToolThief` 100 to 98.45, below |
| `names.tsv`, `inline-recovery` | `IsGruntAtSavedScreenPos` as `CGrunt::IsAtSavedScreenPos` | the member everywhere but one site, below | none |
| `names.tsv` (three macros) | `GRUNT_..._AT_SAVED_SCREEN_POS`: "the test of the member, written out" | the member in `CCompConAI::Update` and the struck grunt; macros gone | none |
| `names.tsv`, `steps-a` | `SELECT_RANDOM_EXTENT_POINT` as `RandomExtentPoint` | a member of the grunt; macro and header gone | reset of `UpdateBrickz` 99.98 and `UpdateShovelz` 99.98, count |
| comment in `GruntCoordRecycleMacros.h` | `DELETE_GRUNT_PATH_LIST`: "preserves nested call boundaries in Update" | `unit->DeletePathList()`, also without the test around it | none, `CCompConAI::Update` stays 100 |
| `names.tsv`, `ddraw-core`, `cleanup-ddraw` | `GetCapsChecked` | protected `HRESULT UpdateCaps()` behind two public inlines, `GetTotalVideoMemory` and `GetFreeVideoMemory` (names ours) | none |
| `names.tsv`, `ddraw-core`, `image-font` | `CDDrawShadeBlit::Teardown` is the destructor | `~CDDrawShadeBlit()`, and `delete` in `CImage::Term` | none |
| `globals.tsv`, `globals.md` | `g_battlezWandUseChanceDenominator`, `g_areaPitDeath` | `g_nWandUseChance`, `g_nTileDeath`; both fit the order of their object | none |
| `match-d2` | `m_hasPalette` in four loaders of `FileImage.cpp`, "left alone because they are exact at a count with the text they have" | `HasPalette()` | none |
| `namesrev-enums` | warpstone "fragment" | "piece", the word of the game's texts, in all names | none |
| `namesrev-enums` | `m_pyramidLatchTrigger` | `m_redPyramidTrigger` | none |
| `cleanup-menus` | `IMAGE_SET_FRAME_AT_UNCHECKED` (16 sites) | `CImageSet::GetFirstFrame()` and `GetLastFrame()` | none |
| `cleanup-statusbar-items` | `SetImageShadeMode`, `SetImageShadeTable` | members of `CImage` | none |
| `cleanup-fortress` | `FrameSize(image)` | `CImage::GetSize()`; the form with a named local, since `return CPoint(m_width, m_height)` loses seven constructors | none |
| `booty-state` | the cheat shift 61 written twice | `CHEAT_CODE_SHIFT` in `CheatMgr.h` for both | none |
| `shell`, `image-font` | a second `ActiveWait`, a second `RECT` typedef | gone | none |
| `names.tsv` (todo rows) | `SpellId` for three members of the grunt, `PickupType` for `m_requiredPickupType`, `b32` in the declaration of `IsPuddleAt` | typed | none |
| `units-gruntzmgr` | 0x30000 in `GruntzMgr.cpp` | the two `RENDER_BUFFER_...` flags | none |
| `namesrev-libs`, `image-font`, `names.tsv` | 18 headers that declare nothing; "changes what stands in front" | deleted: `ActName`, `BankMgr`, `DrawDebugStats`, `GruntVoiceActReg`, `HaznColl`, `MapStringToOb`, `ObList`, `PortalPath`, `String`, `View`, `WwdGameReg`, `GameRegistry`, `SbiConfig`, `SfManager`, `BitStreamBlowfish`, `AniAdvance`, `MakeRect`, `Wap32/Object` | only unedited functions moved |
| `shell` | the string table's ids in seven enums, one number bare; held over some 250 names in front | `StringId.h`; 0x81ab is `IDS_TRAINING_WORLD_NAME` | `CGruntzMgr::Init` 100 to 99.75, its told number is out of date |
| `menus-options` | `PlayerSlot.cpp` includes 90 headers and needs about ten; "not done: it changes what stands in front" | 12 includes; `GruntDirStatics.h` stays, since retail has the unit's copy of the nine directions | none, 17 of 17 exact |
| `namesrev-libs`, `image-font` | the six ztools headers as one `ztools.h`; the bit set's `m_inline` | one header; `_body` holds the bits of a small set, as in the surviving source | `zBitSet::realloc` 100 to 90.80, count, 105 to 120 more; `GruntzStatusBar::Draw` 100 to 99.79, count, 8 to 16 more |
| `units-rest`, `names.tsv` | the constructor tag `ENoSeed` of `CWapObj`, "exists to steer inlining" | one constructor, in the class; `WapObjInline.h` gone | none; every caller has retail's calls |
| `netmgr-split` | `HRESULT` for DirectPlay's results in `Multi.cpp`; `IsKeyDown` and `WisKeyDown` of the surviving `NetStart.cpp` | both | none, 111 of 111 |
| `devices` | the instances of a sample as a list class | `SoundInstanceList`; the five calls pass the buffer | none |
| `devices` | the types of the sound library's debug build: unsigned times, `void*` for the wave, `DSCAPS m_dscaps` | typed; three casts and `RiffWave.h` gone | none |
| `engine` | `struct CWwdSpatialMgr` is a class | a class | none |
| `image-font` | `i32 mode` of the five scaling and turning blits | `b32 useColorKey` | none |
| `names.tsv` (todo rows) | `Bytef` typed by hand, the unused union `DinJoystickEnumFn`, `EngObj` and `MovieId` declared and unused in `GruntzMgr.h`, `BattlezIntervalMs.h` with one number | gone | none |
| `names.tsv` | the macros `SET_IMAGE_FRAME_BY_NAME` and `ADD_OBJECT_FLAGS`, which only pass on | the members they expanded to | none |

## Retail says otherwise at a site: the old form stays there

| note | candidate | site | evidence |
| :-- | :-- | :-- | :-- |
| `match-c` | `GetScreenTile()` | two sites of `PursueNearbyEnemy` 0x031610, which keep `ScreenTile(CDynamic*)` | 95.99 with the member, calls out of order |
| `inline-recovery` | `IsAtSavedScreenPos()` | `CGrunt::Move` 0x05f310, written out | 98.27 with the member, five calls out of order |
| `play-state`, `booty-state` | the music tick as one inline member | the three sites of `CPlay::OnUpdate` and the one of `CMulti::UpdateGameFrame`; all text left | `UpdateGameFrame` 97.54, two calls out of order; `OnUpdate` exact with one site, 99.43 with two, 96.43 with three |
| `match-a` | the voice 0x3f2 of `StepOnTile` as `PlayVoiceInView` | that site | retail tests the manager's `m_viewBounds`, the helper the plane's view: another referent |
| `GruntCoordRecycleMacros.h` | `RECYCLE_HEAD_COORD` as an inline function | `RepathAroundBlockedTiles`, `RouteUnitTo`, `ResolveArrival` | 84.86 with four calls out of order, 94.55 with one, 96.62 with one |
| `level-map`, `helpers` ("not measured") | `RecycleCoordArray(CPtrArray&)` | all six sites | eight functions between 80.48 and 99.15: retail reads the members and not through a reference |
| `names.tsv` | `PLAY_WARLORD_VOICE` in `CWarlord::SetDeath` ("scores 98.16") | that site | retail reads the voice behind the coordinates, the macro in front; without its local `SetIdle` is 83.20 and `SetBattleCry` 95.49; as a member `SetDeath` is 90.06 |
| `rule-exceptions` 0x030f20 | `GetAttackWaypoint` in `GetRandomWaypoint` | that function | four instructions apart: retail keeps the address of the array |

`GetCurLocation()` in place of the flat `GetScreenTile()` leaves `GetPos` called in 16 functions where
retail expands it, so those call the flat form.

## Held once, already on main

`~CWorldMgr` and `GetType` inline, and `WorldMgr.h` in the prelude (`units-rest`, `units-b`);
`CWapX::Archive` in the prelude (`units-rest`); `EInlineBase` of `CUserLogic` and the tag of `CMotionMgr`
(`objects-b`, `units-rest`); `MoveToTile`, `IsArrivalRerollPending`, `TryAttackRememberedTarget` and
`BroadPhase` in `b32` (`names.tsv`); the combat test of `StepDefenderUnit` (`rule-exceptions` 0x033520: the function asks
`IsGruntIdle` now and has no raw read left, so that row is out of date);
`TileIdAt` in `CRollingBall::Idle` (0x0b0140); `SETDIR` with a `CPoint` (`gruntbehavior`); the region sizes as
`SIZE` (`level-map`, `engine`); the command ids (`shell`); `GetCompletionTimeArea`
and `STATS` (`forced-names`, `commands-sound`); `g_rcGMove` (`gruntz-mgr`, `bss-order-names`); `GetPlayer`
with its test (`gruntz-mgr`); `AddFrameAt`, `SetOrigin` and the setters of `flags`; the joined units
of `cleanup-dialogs` and `units-b`; the merged headers of `decls` and `globals`; `IsLost` and `Restore`
(`ddraw-surfaces`, `image-font`); the `CState` methods of `cleanup-states`. The names that `constants.md`
held over a score are in since the lane constants2.

## Refused rightly: the form does not give retail's code

Each was measured by the lane that wrote the note, and the note says which calls or values change.

- `a3`: the `NULL` test in `CWap::GetDynamicMgr`; `return -1` in place of `goto fail` in `AddGrunt`.
- `cpoint`: `SetClipRect(CRect*)`. `ddraw-surfaces`, `inlines`: `CVirtPage::Copy` inline.
- `cleanup-grunt-steps-b`: `GetScreenPos` inline in `UpdateBrickzGrunt`. `cleanup-menus`, `menus-options`: the title
  load of `CMenuState` as one inline.
- `inlines`: `PostCommand` as a member (five sites push in another order), and its list of raw members.
- `helpers`: `HideSprite` as a function outside `ClearWingz`; `IsAnimationAct` written out. `names.tsv`:
  `BACK_OFF_FROM_ARRIVAL_CELL` and `SELECTION_GROUP_KEY` as functions.
- `a4`, `steps-a`: the wander and the combat block as one inline each. `commands-sound`: `SetReplayDelay`,
  `UseCustomLevel`, `ToggleLinked`.
- `ddraw-core`: the row skip and the channel shift as inlines; `g_modeArray` as a static.
- `objects-b`: the player's shade table helper at `SetColor`. `play-state`: the tests of `m_mainPlane` as an inline.
- `e3`: the named result of `GotWarpLetter`. `engine`: `WorldToViewport` at the two pairs of `OnKeyDown` and
  `OnRButtonDown`. `rule-exceptions`: the accessor rows that add calls, and the raw `rand()` sites.
- `flags`: `AddSound`. `gruntbehavior`: `FindAnimation` inline.

## Weak evidence: left

`names5`: `AutoAttack`, `ShutDown`, `InitArmy`, `CFreeList::Free`, `RemoveCompCon`, `InChatBox`, `JoinSessionFromDlg`,
`SetDrawMode`. `menus-options`: `DeactivateCompCon`, `UpdateMenu`. `forced-names`: its "not adopted" list.
`jump-table-names-round2`, `-round3`, `link-residue`, `bss-order-names`: the leads with one clue (`g_pMulti`,
`g_pDibMgr` for the preview). `leftovers`, `cleanup-states`: `BltToSurface` as a member of `CPage`. `engine`:
`GetDurationScale`. `cleanup-hazards`: `IsObjectAt` as a member. `status-bar`: one palette helper.
`objects-b`: dropping `DispatchRegisteredAct`. `ddraw-core`: the spelling of `BLEND555_RED_INDEX`. `units-rest`: `EngStr.h`
and `Fonts.h` into `Tools.h`. `namesrev-libs`: the file names that the link order refutes without giving
another. `a4`: `GetPlayerColor` at every slot: the note calls a wider use "possible and not shown", and
`TryResurrectGruntAt` and `Archive` lose with it.

## Settled as they are by a later verdict, not for a score

`IDC_NETCHAT_SEND`; `CenterOnGruntz`; `DrawWall`, `ProjectWallQuad` and `RotateBlit`; `SaveFrontBufferShotImpl`;
`m_backPage` and `m_overlayPage`; `CNetWireMsg`; the members of `MsgParam`; `BlitDirtyRect`; `LookupActiveObject`;
`m_focusX` and `m_focusY`; `PidWriteHeader`; `TINT_NONE`.

## For other lanes

- `b4`: the points of `FindPathWithEndpointOverrides` by value: lane f1.
- `constants`: its "Left for others": lanes constants2 and constants3.
- The told numbers of `CGruntzMgr::Init`, `zBitSet::realloc`, `CGruntzStatusBar::Draw`, `UpdateBrickz` and `UpdateShovelz` have to
  be searched again; `names-in-front` was not refreshed here.
- **`UpdateToolThief`** is exact with `ScreenTile(unit->GetSpriteObject())` at the second of its two tiles,
  the form of the two sites in `PursueNearbyEnemy`; with the member there cl expands `PtInRect`, which retail calls.
- **`FindClosestGrunt`** (97.72 here) is exact with 1, 3, 5, 7 or 9 names more and not with 2. `walls keys`
  of this branch tries even numbers only and finds none; main's tries odd ones too.
- **`CGruntzMgr::Init`** (99.75 here) is exact in a trial that tells it 72354:72354. Its row in
  `names-in-front.tsv` says the same, and the tree still reads 99.75. Not explained.
- **`ztools.h`** follows the declarations that `namesrev-libs.md` and `image-font.md` quote from the surviving file
  (blob 8f548108). The two files were not compared, and the order of its parts is ours.
- After the rebase on main `SetFinalDestination`, `CGruntzMgr::Init` and `CGruntzStatusBar::Draw` keep their best scores.
