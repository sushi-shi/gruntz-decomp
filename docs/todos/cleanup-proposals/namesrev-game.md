# namesrev-game: what the review of the game's names found, and what it leaves open

853 rows of `include/Gruntz/` and `src/Gruntz/`, without enums, enumerators and
file names. 838 are decided; the 15 left are macros that nothing uses, which the
lane `leftovers` has.

How far the reading went: the declaration of every row and the first two to five
places that use it, found by the compiler's own references. Bodies were read only
where a name looked wrong. For the 174 fields whose note says "what is assigned to
it", the assignments were read too. A note that says "sampled" means that not
every use was read.

## Proven, and from where

- **Registry values name the switches.** "Disable Audio", "Disable Sound",
  "Disable Music", "Disable Fades", "Disable Joystick", "Disable SoundFonts",
  "Disable Direct Video Access", "Enable Triple", "Enable HiColor", "Enable
  TrueColor", "Enable Emulation": the eleven `g_disable...` and `g_enable...`.
- **Keys of a printed text name the members.** `"Name=%s&Type=%i&Location=%s&Version=%lu"`
  and `"&Month=%i&Day=%i&Year=%i"`: seven members of `CUserBody` and `CUserScore`.
- **A registered logic carries its name.** `LogicAttack` (was
  `DispatchLogicAttack`), beside `LogicHit` and `LogicBump`.
- **The level editors.** A Single tile has an "Attribute", a Double an "Outside"
  and an "Inside" one: `m_attribute`, `m_outsideAttribute`, `m_insideAttribute`.

Inferred: `g_nAttractScreens` (it fits a window that 2.4% of names fit),
`operator<<` and `operator>>` of `CMotionMgr` (by their signature and by the
`zBitSet` that is streamed in the same place), `CSetInfo::m_marked` (by
`UnMarkSets`, itself inferred), and the images of `CActionOptions` and
`CLevelTimer` by the asset each holds.

## For the lane of the function names

- **`CAniPlayer` is `CSBI_FlashingImageSet`.** Its four functions fit their slots
  together as the virtuals of a status bar item: `Init` (0xe5ad0, 0.57%),
  `Update(unsigned long)` (0xe5b90, 0.62%), `Draw()` (0xe5c10, 0.05%) and
  `Archive(CArchiver*, int, unsigned int, long)` (0xe5c90, 0.69%). That is one
  name in 8 billion by chance; the search was going through some 15 million.
  `--pairs` has nothing against them. It flips between two frames on a timer. The
  executable has no RTTI of it because nothing constructs one. The unit would be
  `SBI_FlashingImageSet.cpp`, which stands right in the link order between
  `SaveMgr` and `SBI_Image`.
- **The way it was found works for other classes.** When the method names of a
  class are known from its family, search the class name against all its slots at
  once: three or four slots stand against millions of names.
- **`CGruntPaletteTable` and `CGruntPalette`.** None of the twelve functions fits,
  so the class names are wrong too, or the types in the signatures are. 4 million
  names of up to three words (palette, remap, colour, tint, shade and the like,
  with `Mgr`, `Table`, `List`) gave nothing that stands out. Both units stand
  between `Projectile` and `SaveGameDialogs` in the link order.
- **Single slots**, each from a list of at most 30 names, tried on 45 functions:
  four hits where one is expected by chance, so a second fact is needed for each.

  | function | fits | slot | tried |
  | :-- | :-- | --: | --: |
  | 0xea6c0 `CSBI_StatzTabGruntBar::UpdateIcons` | `SetImages` | 0.05% | 25 |
  | 0x038730 `CControlMgr::GetDirectionBits` | `GetPackedState` | 0.15% | 26 |
  | 0x008a40 `CUserLogic::BuildLogicTypeTable` | `AddLogics` | 0.22% | 22 |
  | 0x1181d0 `CUser::UpdateBestScore` | `AddScore` | 0.10% | 9; refused before, by the order inside the buckets |

- **Names that say something else than the body does**, where no candidate fits:
  `CCreditsState::SetupTitle` reads the text CREDITZ and works out the speed it
  scrolls at; `CCreditsState::FinishState` only says that no movie plays;
  `CUser::CopyIfLarger` takes a score when it is the better one;
  `ValidateGameTime` and `BuildGameDate` test and date a `CUserScore`;
  `SaveFrontBufferShotImpl` is the twin of `SaveBackBufferShot` and
  `SaveOverlayBufferShot`, and its wrapper has the name that it should have.

## Habits of the original a later pass could apply

- **Globals have Hungarian prefixes** where `.bss` order gives a name back:
  `g_n` (`g_nGCol`, `g_nScreenShakeXMax`), `g_s` (`g_sDebug4`), `g_ButeMgr` with a
  capital. Most of ours have none. Nothing was renamed for this alone.
- **Global pointers to a game class** are `g_p` and the class without its `C` in
  Monolith's surviving game code of 1997 and 1998 (the coordinator's finding;
  `g_gameReg` goes to the lane `globals` as `g_pGruntzMgr`). `g_pApp`, `g_pDibMgr`
  and `g_pInitLevel` have the form already. The others, none of them renamed here:

  | ours | class | the habit gives | `.bss` order |
  | :-- | :-- | :-- | :-- |
  | `g_inputMgr` | `CDirectInputMgr` | `g_pDirectInputMgr` | initialised: tests no name |
  | `g_joystickDevices` | `CInputDeviceGroup` | `g_pInputDeviceGroup` | initialised: tests no name |
  | `g_gameplayInput` | `CControlMgr` | `g_pControlMgr` | initialised: tests no name |
  | `g_netMgr` | `CNetMgr` | `g_pNetMgr` | initialised: tests no name |
  | `g_connectMulti` | `CMulti` | `g_pMulti`, if no other unit has it | initialised: tests no name |
  | `g_multi` (MultiStartDlg) | `CMulti` | `g_pMulti`, if no other unit has it | fits, as does `g_multi`; 29% of names do |
  | `g_currentMulti` (MultiDialogs) | `CMulti` | not `g_pMulti` | refuses `g_pMulti` and `g_pCurMulti`; `g_currentMulti` fits, as 59% of names do |
  | `g_saveDlgSaveGame`, `s_loadDlgSaveGame` | `CSaveMgr` | `g_pSaveMgr` in one of the two files | initialised: tests no name |
  | `g_previewImage` | `CDib` | `g_pDib` | initialised: tests no name |
  | `g_customWorldGameWorld` | `CWap` | `g_pWap` | initialised: tests no name |
  | `g_backView` | `CPlane` | `g_pPlane`, or by its plane "BACK" | initialised: tests no name |
  | `g_directDrawMgr` | `CDirectDrawMgr` | `g_pDirectDrawMgr` | alone in its unit: tests no name |
  | `g_activeGameWnd` | `CGameWnd` | `g_pGameWnd` | alone in its unit: tests no name |
- **Managers and their members.** A member that points to a manager is named for
  the class (`m_smackMgr`, `m_world` for a `CWap`), which is our own rule.
- **No member name of a game class is proven with a prefix.** The proven ones are
  the words of the editors and of printed texts; `m_stateMap` is the one that the
  `.bss` order gives.

## Larger renames, not made

- **`CUniformTileImageSet`, `CRectTileImageSet`, `CPixelTileImageSet`** are the
  editor's Single, Double and Mask, as the enumerators `TILE_IMAGESET_SINGLE` and
  so on have them: `CSingleTileImageSet`, `CDoubleTileImageSet`,
  `CMaskTileImageSet`. Each has a file and a unit of its name, so it is a change of
  three files and of `config/units.toml`.
- **File names behind their class**: `SpriteRefTable.{h,cpp}` and `SpriteRef.cpp`
  hold the grunt palettes, `Brickz.h` holds `MapCell` and the inline members of
  `CMapMgr`, `BrickzNeighborMacros.h` the neighbours of a cell, `GameRegMfcPtr.h`
  the declaration of `g_gameReg`, `GruntCoordRecycleMacros.h` the path list.

## Leftovers seen on the way

Declared and never defined or used:

- `CUserLogic::LoadGruntTuningConstants` (`UserLogic.h`)
- `g_msgCaption` (`GameText.h`)
- `GruntScratchTeardown` (`GruntEntranceArrival.h`, `GruntEntranceMove.h`; the two
  headers hold nothing else)
- the typedef `CoordPoolNode` (`CoordPool.h`)
- the inline `CountdownRemaining` (`FrameCountdown.h`)

Macros that nothing uses (rows left pending): `APPLY_NAME_INLINE`,
`HIDE_OBJECT_INLINE`, `SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM`,
`COMPLETE_ACTIVE_PICKUP`, `SETTLE_ACTIVE_TUBE_MOVE`, `TERMINATE_ACTIVE_BOMB_RUN`,
`GRUNT_OBJECT_NOT_AT_SELF_SAVED_SCREEN_POS`, `GRUNT_SCREEN_X_NOT_AT_SAVED_POS`,
`GRUNT_SCREEN_Y_NOT_AT_SAVED_POS`, `PIXEL_PAIR_NOT_AT_POSITION`,
`RECYCLE_GRUNT_COORDS_VIA_NEXTDATA`, `GS_IDXREF`, `GS_NAMEREF`,
`MAP_CELL_FLAGS_AT_UNCHECKED`, `SET_SORT_KEY_IF_CHANGED`.

## A mistake of the original game

- `CCompConAI::Init` (0x25020) sets `m_idleWanderRangeY` from `GetWidth() / 3`, as
  it does `m_idleWanderRangeX`, where the height is meant. Retail does it: both
  divisions, at 0x25474 and 0x25487, read the member at 0xc. The line wants a
  `Retail bug:` comment; the body is another lane's, so none was added.
