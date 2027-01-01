# Cleanup proposals: status bar

## Sound cues

- `HiCueFind`, `HiCueLookup` and `HiCueTimed` are one call. Written as
  `g_gameReg->World()->SoundRegistry()->PlaySound("GAME_TABHIGHLIGHT1")` at all
  23 sites, `CGruntzStatusBar::OnLButtonDown` keeps its 99.71: the compiler's
  inline budget alone makes the first 8 sites call `GetSound` and `Play`, the
  next 11 expand `GetSound` and call `Play`, and the last 4 expand everything,
  as retail does. The model that gives this:
  - inline in their class headers: `CSound::Play`, `CSoundMgr::GetSound`
    (front-end cost 46) and `CSoundMgr::PlaySound` (76);
  - `Play`: two early `return 0`, then `m_sound->AcquireAndPlay(...)`; the time
    test subtracts `m_lastPlayTimeMs` without a cast. With the cast it costs 95
    and one site too many stays a call (97.10);
  - `GetSound`: `void* value = NULL; m_cues.Lookup(key, value);
    CSound* sound = static_cast<CSound*>(value); return sound;`. The
    same without the second local costs 41 and is expanded at the first sites; a
    form with `if (Lookup)` costs 51 and was lower in all 12 combinations tried;
  - `PlaySound`: `if (!m_silentMode) { CSound* cue = GetSound(key);
    if (cue != NULL) { return cue->Play(g_soundVolumePercent, 0, 0, false); } }
    return 0;`;
  - in the function itself the accessors `GetTriggerMgr()->
    IsPlayerControlEnabled()`, `GetTriggerMgr()->GetFinishState()`,
    `GetGameMode()` and `GetGameWindow()->GetHwnd()` at every site, and
    `PostMessageA` written out. `m_curState` stays direct with this, or the
    reverse: `GetCurrentState()` with `GetTriggerMgr()->m_finishState`.
  The bodies at 0x1f940, 0x5b7e0 and 0x114120 are then the kept copies of header
  inlines. `PlayCue`, `FindCue`, `PlaySoundCueIfElapsed` and
  `PlayRegistryCueIfElapsed` go. With it the three exceptions for
  0x0fe910 in `docs/todos/rule-exceptions.tsv` (direct `m_finishState`) go too.
- What is left of `OnLButtonDown` (0.29): the constant 1 stays in `ebx` in the
  destruct arm. Twenty arrangements of that arm, with the present helpers and
  with the model above, do not change it.

## Random numbers

- `WapRand(n)` is `RandRange(1, n)`: with that `SetNextItem` is exact (99.38
  before; the branch for a range of 0 shifts unsigned). `HazardLogic.cpp` has
  the last `WapRand`; not measured. Then delete it from `GameRand.h`.

## Sprites

- `CDynamic` (or `CSprite`) has two inline setters, one for `m_screenX` and one
  for `m_screenY`: `SetSpritePos` is exact with two calls and 96.69 with
  `SET_SCREEN_POS`. The lane had to write them as `SetSpriteScreenX` and
  `SetSpriteScreenY` in `GruntzStatusBarInline.h`. Move them into the class and
  try them at the 58 uses of `SET_SCREEN_POS`.

## Units

- `DestructButton.cpp` belongs to `GruntzStatusBar.cpp`. Its one function stands
  at 0x10bc30, after the last function of `CGruntzStatusBar` at 0x10bbe0 and
  before the nine start-up initializers at 0x10bcd0 to 0x10bf9f, whose
  `.CRT$XCU` entries (0x209514 on) are those of the object that
  `link_order.tsv` gives to `gruntzstatusbar`. An object's initializers stand
  behind its functions, so the function is inside it.

## Names from the jump table that reach other files

| ours | retail | chance | support |
| :-- | :-- | --: | :-- |
| `SelectToolResource(ResourceSlotRow)` | `int GrabToolChip(int)` | 0.35% | the same pattern fits all three slots; the only sensible one among 22 million pairs of words |
| `SelectToyResource(ResourceSlotRow)` | `int GrabToyChip(int)` | 0.25% | with it |
| `SelectBrickResource(ResourceSlotRow)` | `int GrabBrickChip(int)` | 0.74% | with it |
| `SelectGruntOvenForPlacement(int)` | `int GrabGrunt(int)` | 0.77% | the same verb, 19 tries |
| `ConsumeReadyGrunt()` | `int TakeGrunt()` | 1.02% | an earlier lead, now beside `GrabGrunt` |
| `BuildGameTabResumeButton(int)` | `void Pause(int)` | 0.12% | a pair, 11 tries each |
| `BuildGameTabPauseButton()` | `void UnPause()` | 0.25% | with it |
| `BuildActiveTabContent()` | `int AddSelectedTabItems()` | 0.47% | a pair, and `AddAllItems`, `AddGameTabItems` |
| `ClearActiveTabContent()` | `void RemoveSelectedTabItems()` | 1.09% | with it |
| `CloseLevelOverlay()` | `void RemoveDialog()` | 0.20% | `AddDialogItems` fits the builder (applied) |
| `TryActivate()` | `int RestoreAllItems()` | 0.30% | inferred: `AddAllItems`, `RemoveAllItems` |
| `TryDiscardSelectedResourceAt(int, int, int)` | `int ShredChip(int, int, int)` | 0.94% | inferred: `ShredItem`, `Grab...Chip` |

- The constructor of `StatusBarResourceSlot` (0xc86d0, buckets 3197 to 3205) is
  out of place under that name; some 500,000 names built from the words of this class
  gave nothing.
- `GetDockState()` reads `m_position`, and `SetPos` is proven: `GetPos()`.

## Items

- The constructor of `CStatusBarItem` costs the compiler's front end 62. The
  calls retail keeps in `BuildActiveTabContent` (98.08) need 66 to 69 and in
  `AddGameTabItems` (96.31) a function 46 dearer than ours or a cheaper
  `CSBI_RectOnly` or `CSBI_Image` constructor. No single change of the four
  constructors explains all four builders; `m_enabled = false` in place of
  `SetEnabled(false)` (55) makes the two others exact, as the present
  `== false` in `NEW_STATUS_BAR_ITEM` does, and costs `BuildActiveTabContent` 1.6.
- `CSBI_WellGoo` can have `void SetLevel(i32)` that stores `m_fillPercent` and
  calls `RequestRedraw()`: `UpdateWell` is exact with it, as it is with the two
  statements on a local pointer that stand there now.
- `if (item && item->Archive(...) == false)` in one condition made
  `CGruntzStatusBar::Archive` exact (90.43 to 92.16 with plain loops, then 100);
  two nested `if` do not. The save functions that still nest them are worth a try.

## Constants and files

- `IDS_ADD_STATUS_BAR_ITEMS` (32996 in `Gruntz.rc`) belongs in
  `ErrorStringId.h`; it is in `GruntzStatusBar.h` for now.
- The headers keep their old names although the enums in them have new ones:
  `SbiHlRowState.h` is `ConveyorBeltState.h`, `SbiBeltPhase.h`
  `NextItemState.h`, `SbiFallingItemState.h` `FallingItemState.h`,
  `SbiMachineState.h` `GruntMachineState.h`, `StatusBarHighlightRow.h`
  `ResourceSlotRow.h`. Only `GruntzStatusBar.h` and its `.cpp` include them.
- `Play.cpp` passes 0 and 1 to the `b32` parameters of
  `SelectUnitAndCenterCamera`, `FinishResourcePlacement` and
  `LockDestructButton`. `PlayDefeatCountdown.h` has 0xbb7 for 2999 ms.
