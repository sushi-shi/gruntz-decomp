# units-b: proposals

What this lane found and did not do, and why.

## Objects

- **The four functions still kept from another object** (`gruntz exact marks
  --source`) wait for an inline decision, not for a unit: `GetRandomNumber()`
  (0xcd00), `CSoundMgr::GetSound` (0x5b7e0), `CAni::RecordAt` (0x6b270),
  `CLevelPlane::GetTileHandle` (0xd53a0). The budgets are in `helpers.md`.
- **`DDSurfaceKinds.cpp` may be four files**, one for each surface class. Cut by
  class the replay keeps retail's order, but nothing in Claw or Get Medieval
  parts them, so it was left.
- **Inferred, not proven: the end of `GruntzStatusBar.cpp`.** The proof in
  `status-bar.md` is wrong: the nine initializers at 0x10bcd0 to 0x10bf9f store the
  direction statics of `statusbaritem` (0x24e5c0 on), not of the status bar,
  whose own stand at 0xfd930. What is left is that `StartDestructWarning` follows
  its class's other methods and no initializer stands in front of it.
- **`GameLevelMove.cpp` and `WwdSpatialMgr.cpp` are two objects**;
  `engine.md` and the two `todo` rows of the names list say one.
  `WwdSpatialMgr.cpp` begins with `CObjectActivationGrid::OnFound` (0x168060).
  `OnFound`, `Init`, the grid's destructors and `FreeGrids` stand together in
  Claw as in retail; in front of them is the palette registry in the Claw of
  1997-07-13 (it ends at 0xd486b, `OnFound` is at 0xd4870) and a function of
  the page in the one of 1998-01-06. Retail's padding tells nothing: library
  objects get none.

## The precompiled header of the game

- **`GameLevel.h` may be in it.** Retail has `CGameLevel::LookupTile` (0x82600)
  behind the last function of `GruntzMapMgr.cpp`, and only the first one needs it;
  ours writes it behind the first. Compiled with `GameLevel.h` in
  `Gruntz/StdAfx.h` it is in place. `CLevelPlane::SetCell` (0x77dc0), which comes
  with it, then leaves its place in `gruntmgr`. A precompiled body stands where
  its offset in the header's stream falls among the unit's own, so both can be
  right with more in the header. Not applied: 82 functions below their best
  instead of 77, and one row of the exact link for another.

## Names

- **`GruntzStatusBar.cpp` does not fit its place** between `StatsMgr.cpp` and
  `StatusBarItem.cpp`; `StatusBar.cpp` does.
- **Headers that keep an old name or folder.** `BattlezMapConfig.h` holds
  `CCompConAI` (`CompConAI.h`; 123 files include it, among them those of the
  inline-recovery lane), `Dialogs.h` the three `CBattlezDlg` classes. The
  framework's headers with a right name still stand in `include/DDrawMgr`,
  `include/Gruntz` and `include/Image`: `DynamicMgr.h`, `Logic.h`, `LogicMgr.h`,
  `DDrawPaletteRegistry.h`, `DDrawPaletteResource.h` and their inline headers,
  `GameLevel.h`, `ImageSets.h`, `TileImageSet.h`, `AniMgr.h`, `SoundMgr.h`,
  `Sound.h`, `AniAdvanceCursor.h`, `WwdGrid.h`, `CImage.h`.
- `CVirtPage::BlitDirtyRect` (0x164650), defined in `DDrawFrontSurface.cpp`, stands
  between two functions of `CDDrawFrontSurface` and is probably its member;
  the first argument of the two `BltDirtyRegions` changes with it.
- Files whose names do not fit the alphabetical link order, and for which no
  name was found: `GameObjectLogicTypes`, `SerialObjectFactory`, `StartUpPrompt`,
  `WinAPICdRom`, the seven `Battlez...Step` files and `BattlezReservePlace`,
  `InputDeviceConfig`, `EffectLogic`, `GruntBehavior`, `GruntIndicatorLogic`,
  `MainMenuBuilder`, `VisualAndMarkerLogic`, `HazardLogic`, `SpriteRefTable`,
  `SpriteRef`, `AniPlayer`, `SBI_WellGoo`, `SBI_GruntMachine`, `CmdScrollApply`,
  `MapLogic`, the sixteen grunt steps, `GameInfo`, `GruntVoice`. The names must lie
  between those of their neighbours.

## `ConfigurePrimaryFromFirstCue` (0x1584a0)

- Exact under `/Ob1`, 0.00 under `/Ob2`, its best score held. Retail calls
  `ConfigurePrimaryFromCue`, which costs 144 as the engine lane left it and has to
  cost 175. `GetSoundStream()` at each site and tests against `false` give 156,
  the three results in one local 159. Both keep the callee exact.

## For the landing

- `config/exact/link-marks.tsv` is keyed by unit and names the old ones: `gruntz
  exact marks --write`.
- `docs/todos/state-drops.tsv`, `docs/todos/syntactic-recovery.tsv` and the older
  proposals name units and files by their old names.
- The names list asks which of two rows `ConfigAudioDlgId@VideoConfig.cpp` became:
  the enum and the typedef keep their kind.
