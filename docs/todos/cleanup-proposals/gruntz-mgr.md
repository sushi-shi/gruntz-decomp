# Proposals: gruntz-mgr

Changes this lane found but could not make, because they reach files of other
lanes or move their functions. "Fits" means retail's jump table (`gruntz verify
thunk-order`). Remove an item when it is done.

## One `RECT` for the debug dialog: needs `config/retail/data.tsv`

- **`g_debugGruntMoveLeft`, `...Top`, `...Right`, `...Bottom` are
  `RECT g_rcGMove` (0x245558).** Proof: the four bytes at 0x245554, between
  `g_cfgWord` and the left edge, are empty. VC5 aligns an aggregate of eight
  bytes or more to eight and an `int` to four, so four integers would start at
  0x245554. The edges stand in the order of a `RECT`, the dialog calls them
  `Move Rect`, and the name fits the `.bss` order (993 in 977 to 996).
- The rows `0x24555c`, `0x245560` and `0x245564` of `config/retail/data.tsv`
  must go in the same commit: with them the model reports a claim that crosses
  the next row, and the dialog procedure scores 99.84 on its referents. The
  lane `cleanup-grunt` holds that file, so the source is unchanged here.
  Compiled both ways: without the rows `Debug_GruntTypeDlg` is 100, `Setup`
  keeps 99.17 and the model has no violation.
- In `GruntzMgr.cpp`: one definition `DATA(0x00245558) RECT g_rcGMove;`, and
  `.left`, `.right`, `.top`, `.bottom` in `Setup` and `Debug_GruntTypeDlg`.

## `GruntzMgr.h`, when no lane edits the units that include it

- **Names a reader of the header expects.** Retail keeps two accessors,
  `GetMapMgr()` and `GetCheatMgr()`, and both fit, so the others are
  `GetGruntMgr`, `GetVoiceMgr`, `GetChatMgr`, `GetLightMgr`, `GetStatsMgr`,
  `GetSaveMgr`, `GetMidiMgr` and `GetRezMgr`; the members follow
  (`m_gruntMgr` for `m_triggerMgr`, `m_mapMgr` for `m_tileGrid`). One verdict
  for each.
- **Ten methods with callers outside** have a name that fits: `Pause` for
  `FinishLevel`, `Exit` for `DelayedQuit`, `DefVideoResolution` for
  `EnsureStandardVideoMode`, `AddChatText`, `ResetGameTime`, `IsLobbyLaunch`,
  `GetExternalWorld`, `ChangeTile`; `StartLevel` and `GetCdRomDriveLetter` are
  leads.
- **`RECT GetViewRect()` returns by value**: that signature fits (0.47%), the
  one with the pointer does not. Callers: `Play.cpp` (3208) and
  `VisualAndMarkerLogic.cpp` (171).
- **Leftovers to remove**: `struct EngObj` and the forward `MovieId` (unused),
  `ResetPlayerColorAvailability` (`Play.h` declares it),
  `g_monolithOverlayVisible`, `g_msgScratch` and `g_resolutionChanged` (only
  `GruntzMgr.cpp` uses them, behind their definitions). Four dialog procedures
  go to `GruntzDebugDialog.h`. `g_roundStartTimeMs` belongs to `Multi.h`,
  `RunCustomWorldDialog` to `CustomWorldDialog.h`, the free
  `GetGruntzDriveLetter` to `WinAPICdRom.h`. Compiled with the renames of eight
  members: 25 unedited functions of other units move through compiler state,
  twelve up, among them `CCheckpointTrigger::Unset` 98.36 to 100,
  `CSBI_MenuItem::Draw` 74.04 to 100 and `CMiniMap::DrawBorder` 88.10 to 100,
  and thirteen down, the most `CAniPlayer::RenderCel` 99.64 to 77.52. Do it
  together with `IsValid`, which waits for the same reason.
- **`CPlayerSlot m_players[4]`** is `PLAYER_SLOT_COUNT`; that puts
  `PlayerSlot.h` in front of `GruntzMgr.h`.

## The random number: what the restructuring has to respect here

- Both members are declared in the middle of the class, public, between
  `DoSetSkillDialog` and `GetMidiManager`, and both fit as they are
  (`QAEHXZ` 1.26%, `QAEHHH@Z` 0.25%): keep name, types and access.
- `GruntzMgr.h` does not include `GameRand.h`. A body in the class needs
  `timeGetTime`, which the preludes declare by hand; every unit that includes
  `GruntzMgr.h` has a prelude in front, `RandomRange.h` includes `GruntzMgr.h`.
- The static moves into the member, so its decorated name changes: the row
  0x2c1288 of `config/retail/data_compgen.tsv` is the free function's.
- Inside the class the member hides the free function: the two bodies say
  `::GetRandomNumber()` today, in `AmbientSoundMgr.cpp` (0xcd00, with an unused
  local `seed`) and `BootyStateActivate.cpp` (0x19f50).
- `GruntzMgr.cpp` uses neither: its one random number is `GetRandom(255)`, the
  `rand()` form, in `DoShadowGruntz`. It must stay that one.
- Inline bodies there cost inline budget in every caller and move other units,
  as `IsValid` does: one step for all of them.

## Constants

- `GruntzCommandMacros.h` names five ids that `GruntzCommandId.h` lacks:
  `CMD_PLAY_RACING`, `CMD_GOTO_POSITION`, `CMD_ADD_PLAYER`, `CMD_MENU_PLAYER`,
  `CMD_WARP_POSITION`. They belong there.
- `IDS_CHEATED_CANNOT_SAVE` (0x81aa) belongs beside its neighbours in
  `PlayStringId.h`. `GruntzMgr.cpp` does not include that header, so
  `SetupBattlez` still has 0x81ab for `IDS_TRAINING_WORLD_NAME`; in the same
  way `CreateOverlay` has 0x30000, whose flags are in `DDrawSurfacePair.h`.
- `TINT_NONE = 17` in `ColorTint.h`: `CChatMgr::AddMessage` gets it for lines
  without a color, three times here and twice in `Multi.cpp`.
- `b32` for `startPrimary` (`CSoundMgr::ConfigurePrimaryFromCue`), `resumeAll`
  (`CMidiMgr::ResumeCurrent`) and `raw`
  (`CImageSetRegistry::GetMemoryUsageByPrefix`).

## Names and leads

- `g_gameReg` is the `CGruntzMgr`: `g_gruntzMgr`. 1431 uses.
- `g_szMsg` for `g_msgScratch` is refuted: `NetMgr.h` declares an external one
  and this unit includes it. `g_fp` for `g_logFile` fits the narrow window
  (800 in 787 to 840), lead.
- Leads that fit one slot, not applied: `ShowToggleState`, `DoMonolithMode`,
  `GetResFile`, `OnVictory`, `SetDepth`, `UpdateActiveSize`. `MessageBox` and
  `ShowMessage` both fit `ShowMessageBox`.
- 0x2455b8, between `g_disableAudio` and `g_disableSound`, is an initialised
  flag nothing reads: retail has one definition there that we lack.
- Retail's menus explain the order of the functions: `BrowseWeb` (0x8038),
  `ToggleUploading` (0x8039), an empty function, `DoExternalLevel` (0x8042).
  The empty one may be the input dialog of 0x8041 (Keyboard..., Joysticks...).

## Still below 100

- `Setup` (99.17, once 100): retail keeps 0x1e0 in a register, we keep 0x280,
  with the registers behind it. Compiler state.
- `DelayedQuit` (94.67): the same instructions with `ebx` and `edi` exchanged.
  Ten forms compiled.
- `GetLevelCRC` (97.86): retail keeps the unwind state 1 in `bl`. Four forms.
- `PlayMovie` (98.21): the inlined destructor of the play list, whose class is
  in `SmackMgr.h`.
- `DoSpookyGruntz` (99.25): retail has `cmp eax, 2`, a `switch` gives
  `sub eax, 2`, and the three `if` forms give 97 to 98.
- `OnCommand` (99.80, its best): three stack words of expanded `FindCue` calls
  and the registers behind them.

## Done here, to take out of the older files

- `units-gruntzmgr.md` and `cleanup-multi.md`: the small virtuals of `CMulti`
  are inline in `Multi.h`, and `LoadAndSynchronizeLevel` is `RestartLevel`.
- `cleanup-shell.md`: the rows of its `CGruntzMgr` table whose methods only
  this unit uses, and the two player commands.
