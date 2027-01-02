# Cleanup proposals: the booty states

"Fits" is the test of `gruntz verify thunk-order`; the percentage is the chance
that an unrelated name fits the slot. "Compiled" means tried in
`BootyStateActivate.cpp` against retail and taken out again.

## The file and what its object holds

- `BootyStateActivate.cpp` is `BootyState.cpp`, with `BootyStateActivate.h`
  merged into `BootyState.h`. Retail's object (0x18720 to 0x1f98c) holds the
  constructors of the unit's statics, all of `CBootyState`, all of
  `CMultiBootyState` and three inline members of other classes, each written
  where the compiler writes an inline function it had to keep. Nothing in it is
  a foreign member defined here. All seven Gruntz builds have the three bodies
  unchanged.
- `CGruntzMgr::GetRandomNumber(int, int)` (0x19f50) is inline in
  `GruntzMgr.h`. It stands directly behind `GetRandomStartPoint` (0x19cd0), its
  only caller, which retail both expands and calls.
- `CPlayerSlot::GetName` (0x1f450) is inline in `GruntzPlayer.h`, as the source
  has it: it stands behind `DrawBattleStats`, the first of ten functions in four
  objects that call it. Nothing to do.
- `CSound::Play` (0x1f940) is inline in `Sound.h`. It stands behind everything
  else, and 19 functions of 13 objects call it. This object is only the first on
  the link line that needs it.

## For the lane that takes the random numbers

- Both members are inline in `CGruntzMgr`, the static is in the first, and the
  free functions of `GameRand.h` are copies. Compiled, with this text:

  ```cpp
  i32 GetRandomNumber() {
      static long s_holdrand = timeGetTime();
      return (((s_holdrand = s_holdrand * 214013L + 2531011L) >> 16) & 0x7fff);
  }
  i32 GetRandomNumber(i32 lo, i32 hi) {
      if (hi - lo + 1 == 0) {
          if (GetRandomNumber() & 1) {
              return lo;
          }
          return hi;
      }
      return lo + GetRandomNumber() % (hi - lo + 1);
  }
  ```

  `CBootyState::GetRandomStartPoint` is then exact with a plain
  `g_pGruntzMgr->GetRandomNumber(0, limit)` at every site. Its `% (SCREEN_W_PX + 1)`
  forms and the local `flip` are expansions of it: the first sites are expanded
  with `GetRandomNumber()` called inside, the last five are calls (two share
  one) because the inline budget is spent. The copy the object keeps is 99.44, all of it the name
  of the static, and it lands in retail's place.
- The forms that fail: a wrapper around the free function (48), `else` around
  `return hi` (94), a test `hi - lo == -1` or `lo > hi` (the kept copy differs).
- The same change makes `(GetRandomNumber() % 2 != 0) ? 1 : 4` in
  `CMultiBootyState::Init` into `GetRandomNumber(0, 1) ? 1 : 4`; left as it is,
  that function falls from 99 to 97. In `UpdateWarp` the free
  `GetRandomNumber(0, 16)` becomes the member's.

## For the lane that takes the sound cues

- `CSound::Play` is the inline member and the free `PlaySoundCueIfElapsed` its
  expansion. Compiled with the body of the free function in the member, and
  `GetSound()->AcquireAndPlay(...)`, not `m_sound->`: the accessor makes the
  member dear enough that VC5 stops expanding it where retail calls it
  (`UpdateWarp` is 96 without it and keeps its score with it).
- `CSoundMgr::PlayCue(key)` and `PlayRegistryCueIfElapsed` are then one function.
  Six of the seven cues of this file compile to retail's code with `PlayCue`
  alone. The seventh, the first `GAME_EXPLOSION1` in `UpdateScores`, is expanded
  by ours and called by retail (97.65): the nested budget there is 116, and our
  `Play` still costs less.
- `PlayCueAtVolume` (`BootyStateActivate.h`) is a second `PlayCue` that takes the
  volume: `OnEnter` of both states and `UpdatePerfect` pass
  `g_pGruntzMgr->GetSoundVolume()`. All three are exact with it. It belongs in
  `CSoundMgr`.
- **`Gruntz/Sound.h` belongs in the precompiled header** (`Gruntz/StdAfx.h`).
  With `Play` inline and the header read as text, our object writes it behind
  `UpdateWarp`; retail has it behind the last function of the unit, which VC5
  does for classes of the precompiled header.
- `CSoundMgr::StopAllStreams()`, already proposed: with it as an inline function
  `CBootyState::Term` goes from 98.44 to 100. The source has a local
  `registry` instead, at three sites, which gives the same code.

## Setters of the screen position

- **`CRenderState` has inline `SetScreenX(i32)` and `SetScreenY(i32)`** (and
  getters); the macro `SET_SCREEN_POS` is two calls of them. Each store through
  the macro makes VC5 take its scratch registers in another order. In this unit
  the setters made `InitRunningGruntz` (98.40) and `InitWarp` (99.77) exact and
  moved `UpdateScores`, `UpdateWarp` and `CMultiBootyState::Init` up, none down.
  They are free functions in `BootyStateActivate.h` until the class has them.
- Compiled tree-wide, as members of `CRenderState` that the macro calls:
  `CGruntzStatusBar::SetSpritePos` 96.69 to 100 and
  `CAniAdvanceCursor::Advance` 94.29 to 94.36, `CGrunt::Teleport` 93.89 to
  91.10. The two new names in front of every unit move 25 other functions
  through compiler state, 10 up and 15 down, the exact count unchanged: `CSBI_Image::Draw` and
  `CSBI_MenuItem::Draw` 74.07 to 100, `CSBI_ImageSet::Draw` 88.16 to 100,
  `CAniPlayer::RenderCel` 99.64 to 77.15, `CSaveMgr::Decode` 100 to 83.76.

## Other helpers and types

- `CStatsMgr` gets four members beside `GetMostCollectedTool`: the number of
  tools, toys, timed powerups and curses a player picked up. `SumCounts` with the
  lengths 22, 10, 7 and 4 stands for them in `DrawBattleStats`. Compiled: the
  function stays exact. `GetToolPickupCounts` and its three siblings then have
  no user.
- `CheatMgr.cpp` adds 0x3d to each letter of a typed code. The constant is
  `CHEAT_CODE_SHIFT` now, in `BootyStateActivate.h`; its place is `CheatMgr.h`.
- `DrawTextToOverlaySurface` and its two siblings: `fontSelection` is a
  `FontSel`, `drawShadow` and `centerText` are `b32`.
- `BuildPickupIconKey` takes a `PickupType` now, as `CStatsMgr` returns it.
- `SetDrawFillReversed` (`ResolveNodeInline.h`) has one user less:
  `CMultiBootyState::Init` is the better for `SetDrawFill`.
- `docs/vc5/patterns/`: a loop whose body is skipped by `if (i < first)
  continue;` weighs the constants of its body differently from
  `if (i >= first && ...)` around it (`UpdateScores`, 97.76 to 99.99).

## Names

- `CBootyState::GetRandomStartPoint`, in the source now, is inferred. The lead of
  `jump-table-names-round2.md` was written `QAEXHPAH1@Z`, which the compiler
  never writes for `(int, int*, int*)`; the right `QAEXHPAH0@Z` is out of place,
  and the private `AAEXHPAH0@Z` fits (0.87%). Correct the row.
- `ShowSecretz` (0.37%) and `GetWarlord` (0.79%) are inferred in the same way.
- Still refuted and without a better candidate: `HandleContinueInput` of both
  states (one name on two slots; 18,900 tries gave none), `FormatStatValue`,
  `BuildPickupIconKey`, `GetWinningPlayerIndex`, `DrawBattleStats`.
- Remove `UpdateRunningGruntz` from `jump-table-names-round2.md`: it returns
  `int` as retail's name says. The body leaves 1 in `eax` on both paths.
- `cleanup-objects.md` lists this file's `- (-225.0f)` and attribute default, and
  `cleanup-grunt-behavior.md` its two voice numbers: done. `BzState.h`
  (`cleanup-battlez.md`) is gone.

## Left open

- `s_warpStonePos` has sixteen entries and only four readers' worth of use. VC5
  drops a `const` table nobody reads, so the twelve behind them belong to the
  same object.
- `CBootyState::UpdateWarp` (99.42): in the skip loop retail keeps 0 in `ebx`,
  ours -1. The same loop in `HandleContinueInput` is exact with -1.
- `CMultiBootyState::Init` (99.10): the order of two reloads at the end of the
  player loop, and the zeros of `spread`, which retail shares with the test in
  front of them.
