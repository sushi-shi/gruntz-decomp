# units-rest: proposals

What this lane found and did not do, and why.

## Functions and globals still in another object than retail's

- `CMulti::~CMulti` (`0x08d270`, with its two exception parts) and
  `CPlay::OnSharedAssetDirectoriesResolved` (`0x0d0030`): files of other lanes.
- `CWapX::Archive` (`0x008c00`): retail keeps the copy of `actionarea`, ours is
  the one of `ingameicon`, because `ActionArea.cpp` does not include
  `WapSerializationInline.h`. In the precompiled header it would close the
  object the way retail has it, behind `~CWapX`. Not tried: it moves the
  compiler state of every game unit.
- cl's vector constructor iterator (`0x007c20`): retail's copy is
  `actionarea`'s, ours `battlezmapconfig`'s. Something in `actionarea` builds
  an array of objects and ours does not.
- `g_colorNames` and `g_difficultyNames` (`0x212f78`, `0x212fc0`): only
  `GruntzPlayer.cpp` reads them, and they stand in front of their strings where
  `gruntzplayer` is. Move them from `Play.cpp`. Not done: `Play.cpp` is
  another lane's, and the brief allowed only the moves it names.

## Files

- `GruntPuddle.cpp` is left as its own unit: nothing in the image joins it to
  `GruntMgr.cpp` or parts it from it; the alphabetical order allows both.
- `NameRecord.cpp` and `GameInfoString.cpp` are probably one file.
- `FileStream.cpp` holds the tail of `Multi.cpp` (see `cleanup-dialogs.md`).
- `DDrawSurfaceMgr.cpp` and `DDrawSubMgrPages.cpp` hold the classes `CWap` and
  `CDisplayBuffers` and are named for neither.
- `GlyphStringDraw.h`, `Fonts.h` and `EngStr.h` declare members of `Tools.cpp`
  and could join `Tools.h`; `SoundFontPath.h` could join `SoundFont.h`, which
  `GruntzMgr.cpp` includes.
- The sixteen AI step files are named for the subject of the function they
  hold (`GruntBombzStep.cpp`, `GruntScrollzStep.cpp`, `GruntShovelzStep.cpp`,
  `GruntWandzStep.cpp`), not for the AI type as the older review rows say
  (`Bomber`, `Scroll`, `Digger`, `Wand`): the jump table has proven the
  functions' names since, and with them Shovelz and Wandz fall in link order,
  which Digger and Magic Wand do not. `GruntHitAndRunnerStep.cpp` is the one
  out of order: its function's name is not proven and starts with something
  from Brickz to Defender.

## Source

- `CGameLevel::AxisProbe`, the resolvers and `PROBE_TILE` are probably nested
  inline members, and `~CGameLevel` and `GetType` inline too: two functions of
  `gamelevel` are still out of place. Made inline as they are, nine functions
  fell, so it was taken back.
- `CPlay::SerializeHeader` and `CPreviewState::LoadPreviewImage` are `CState`
  methods: they stand inside the object of `State.cpp`.
- `CWapObj::ENoSeed`, `CUserLogic::EInlineBase` and the tag of `CMotionMgr` are
  the constructor tags left.
- `= 0` on `g_deactivateProfileMs` and `g_flipProfileMs` (`Play.cpp`).
- `g_versionRect` and `g_menuTextRect` are two copies of one header static (see
  `cleanup-menus.md`); each is in the right unit now.

## Names

- `g_curPlayer` is out of place in the `.bss` of `gruntmgr`: the original name
  falls in buckets 87..385. `g_playerColorAvailable`, `g_versionRect`, the three
  fonts and nine of the SoundFont statics are out of place by name as well;
  their rows stay `pending`.

## For the landing

- Unit names changed. `docs/todos/state-drops.tsv`,
  `docs/todos/syntactic-recovery.tsv` and `config/codex_wall_reviews.tsv` still
  name the old ones (`gruntstatestep`, `gruntdefensestep`, `gruntdefenselean`,
  `gruntscantarget` and others); the lane may not edit the first two.
- `config/exact/link-marks.tsv` was not touched and has to be generated again.
