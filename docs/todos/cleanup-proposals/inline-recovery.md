# Proposals: inline recovery

"Budget" is the inline budget of cl 5.0 as `gruntz walls inline-trace` prints
it, "fits" the test of `gruntz verify thunk-order`.

## The formatter is not neutral

- `.clang-format` sets `InsertBraces`, and its first lines,
  `.githooks/pre-commit` and `docs/tooling/build-system.md` (twice) call the
  format matching-neutral. It is not for an inline body: a pair of braces around
  one statement adds 2 to the cost that cl 5.0 charges. `CSound::Play`,
  `CSoundMgr::PlaySound` and `PtInRect` are right without them only, and now
  stand between `// clang-format off` and `// clang-format on`. Turn
  `InsertBraces` off for `include/`, or say so in those four places.
- Other costs measured: `x == false` is 2 more than `!x`, `(a & b) != 0` is 2 more
  than `(a & b)`, a local that is assigned 5 to 6, an accessor in place of a member 2
  to 3 and one call site, a member with an empty constructor 11.
- A hand-inverted loop (`if (n) do { } while (n)`) costs more than the plain loop
  with the same bytes: 12 in `CGrunt::RecycleCoords`. None is left in a header;
  six functions have one (`Direction.cpp` two, `MapMgr.cpp`, `SoundFont.cpp`,
  `rezfile.cpp`, `deferr.cpp`), the last two perhaps as Monolith wrote them.

## `Coord` is MFC's `CPoint`

Branch **`lane/inline-recovery-cpoint`** (local, one commit, on the tree before
the files were renamed) holds the whole replacement. It compiles, and is not
ready to land: 4,133 exact there against 4,140 without it.

- The kept function 0x75a10 is a constructor: it returns `this`, and
  `FindDetourStep` calls it 75 times with a stack slot for each call.
  `??0CPoint@@QAE@HH@Z` fits its slot (0.57%); `Coord::Coord`, `Coord::Set`,
  `CCoord`, `GruntCoord` and `CGruntCoord` do not. 0x29ac0 beside it is
  likewise `CRect::CRect` of MFC.
- **Points are returned by value.** `CUserLogic::GetScreenPos` (0x29a50),
  `CLevelPlane::SnapToTileCenter` (0x311e0) and `CGrunt::EntranceTileOffset`
  (0x56f80) leave the hidden pointer in `eax`; the first two are `void f(Coord*)`
  today. The name list has the same from the other side: `struct tagPOINT
  CPlane::Align(int, int)` fits 0x311e0.
- **`GetScreenPos` is an inline member**, `return CPoint(m_object->GetScreenX(),
  m_object->GetScreenY())`, cost 58. With it `RerouteSwitchSeeker` goes from 51.82
  to 99.90 and `ValidateUnitPath` has all its seven calls.
- **`GetScreenTile()` is one inline member**: `ScanCell`, `GetTilePos` and the
  `ScreenTile` overloads for objects are the same body, and 0x31c70 is its kept copy,
  exact with `GetScreenPos` expanded in it.
- **`IsAtSavedScreenPos` (0x29a80) and `CanIssueAiOrders` (0x34460) are inline
  members**: kept right behind their first users. Two of the tests in
  `UpdateAllGruntz` and one in `StepDefenderUnit` are `CanIssueAiOrders`, and only
  then `IsAtSavedScreenPos` is called where retail calls it.
- What is missing: at which places the position is read directly. `ScanRegion`,
  `UpdateDefender`, `RouteUnitToGoal` and `PursueNearbyEnemy` lose calls or gain
  them until that is settled. `git range-diff` is of no use across the renames:
  start from the commit's diff and the list above.
- Do not convert `x.Set(a, b)` blindly: `m_attackTargetPx` in `BeginAttack` and
  `AttackGrunt` is assigned a temporary, `m_defenderPx` in `SetGruntActionTarget`
  by its two members.

## Functions whose budget is known

- `GameSerializationCallback` (99.99): every call agrees but for the two base
  constructors inside `CCoveredPowerup` and `CGiantRock`, which are the wrong way
  round. It needs 24 to 48 less in the constructors in front of
  `CTileSecretTrigger` and about as much more behind `CGiantRock`, that is three
  or four members with a constructor in other classes. Found here:
  `CPathHazard::m_target` is a point. `CGrunt::m_reserved3dc` is taken as two
  numbers: nothing sets it as a pair, and one member less is wanted there.
- `ApplyCombatHitEffects`: 25 call sites more behind GAME_CONVERSIONHIT; there are
  37 lines that look a sound up behind it, so one more accessor in each would do.
  `ProcessGruntzCommand` (28 behind GAME_BADSELECT) and `OnKeyDown` (16 behind the
  last sound) have the same shape. Nothing says which accessor. The kept copy of
  `GetSound` (0x5b7e0) goes to `GruntCombat.cpp` with the first.
- `GruntUsingItem`: 77 to 95 less in the function, or about six sites more, in front
  of the Gauntletz rocks. `CLevelPlane::GetTileHandle` and `SetCell` are
  right as they are: without their local this function gains 3.5 and `Toggle` and
  `AddObjects` lose their calls. The kept copy of 0xd53a0 goes to `Play.cpp`
  with it.
- `OnCommand`: four of the 74 `GetSound` are expanded.

## Corrections to `helpers.md`

- "`CSprite::SetAni` is no inline": it is, kept at 0x58b60 behind the last
  function of `Grunt.cpp`, and `CWapX::SetAni` (0x6b2e0) calls it.
- "`PtInRect`, one expression, as in the NOLF header": the header has two
  returns, and its cost of 66 is what the callers need. The same for the row
  `nolf-global-point-in-rect` of `config/lithtech_lineage.tsv`.
- `IsInView` does not exist: `PlayVoiceInView` and `PlayGruntVoiceInView` call
  `PtInRect` themselves.
- Settled: `CRandomAmbientSound::Update`, `SetExit`, `SetWingz`, `UpdateWarp`, and
  the kept copies of 0xcd00, 0x6b270, 0x6b2a0 and 0x6b330.

## Names

- `CAniMgr::FindAnimation` is an inline member in the header now; `engine.md` has
  its proven name, `GetAni`.
- `ScanGridMacros.h` holds one inline function, `WeaponPriority`.

## Compiler state, looked at once

`CSBI_MenuItem::Draw`, `CSBI_Image::Draw`, `ToggleToolTargeting`, `ApplySwitch`,
`CheckActionOptions`, `GetMemoryUsage` and the `SetTileSet*Colors` of the
minimap go up and down when a header in front of them changes, between the same
few values and with retail's calls each time. `HandleTargetSelection` does too
(90.75 and 99.85), and there one call of `CLightFx::Init` moves with it, so its
inline decision stands on the edge: one look at its budget may settle it.
