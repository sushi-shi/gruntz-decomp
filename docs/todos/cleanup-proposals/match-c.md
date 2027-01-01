# Proposals: match-c, second part

## The count

Measured with `gruntz names-in-front` on main's `31f2e4ebf` with this lane on top,
sources unchanged, at 29 counts: 0 to 15, 32, 64, 96, 128, 192, 256, 304, 320, 384,
448, 480, 496, 504. The counts move with every header edit in front of a unit:
the landing of the link lane moved all of them. Measure again before a row is
written.

- Exact with a count; the source stays as it is:

  | function | exact at | at 0 |
  | --- | --- | --- |
  | `CGruntzMgr::ScanObjectsInRect` | 256 to 496, the seven tried | 91.95 |
  | `CCompConAI::PursueNearbyEnemy` | 5 to 12, 504 | 99.99 |
  | `CPlay::RandomizePlayerAssignments` | the odd ones of 0 to 15 | 99.85 |
  | `CLevelTimer::AddTime` | 15 | 99.82 |

- Changes, exact at none of the 29, so something else may differ as well:

  | function | best | at | at 0 |
  | --- | --- | --- | --- |
  | `CCompConAI::StepDefenderUnit` | 99.99 | 304, 320 | 98.79 |
  | `CGruntzMgr::OnCommand` | 99.96 | 192 | 99.91 |
  | `CGruntzMgr::Setup` | 99.41 | 12, 13 | 99.17 |
  | `CChatMgr::DrawCenteredString` | 97.82 | 192 to 384 | 96.59 |
  | `CPlay::AddObjects` | 96.53 | 256, 304, 320, 448 | 96.19 |
  | `CMultiMgr::CalcSyncCRC` | 96.43 | 32, 192, 320 | 96.40 |
  | `CPlay::OnLButtonDown` | 95.29 | 256 to 496 | 94.36 |
  | `CCompConAI::UpdateSpyzGrunt` | 95.00 | 1, 3, 4, 5, 7, 9, 11, 12, 13, 15, 304 to 504 | 92.53 |
  | `CCompConAI::FindNearestEnemyInBox` | 83.36 | 8 to 32, 96, 480 | 83.35 |

- A count costs two exact functions their score, so a row has to avoid these:
  `CChatMgr::DrawCursor` (96.15 at 11 to 256) and `CPlay::DrawCursor` (99.98 from
  64 on). In `play` no count tried keeps `DrawCursor` exact and gives
  `OnLButtonDown` its best.
- Did not change at 0 to 15, 32, 64, 96, 128, 192, 256 and 384, measured before
  the link lane landed: the open functions of `multi`, `multiplayer`,
  `multistartdlg`, `bootystate`, `creditsstate`, `battlezgoostep` and
  `battlezswitchstep`. That is 23 counts of 512. `AddTime` is exact at single
  counts only, so the set can miss such a function.

## What still differs

- `CPlay::ProcessGruntzCommand` (88.38): the calls agree but for one `MoveUnitTo`
  that retail shares between two cases. Its two output locals take the slots of
  other parameters there, and the constant 1 stands in a register from the start.
- `CPlay::OnKeyDown` (98.38): all calls agree. Retail has the zero in a register
  only behind the five opening tests.
- `CPlay::StartLevelPlay` (98.77): retail's `CLevelTimer::Start` sets the running
  flag last, reads the remaining time again behind the stamp and keeps the
  stamp in both branches. Twelve forms compiled; with the flag last VC5 pulls
  the stamp out in front of the test.
- `CCompConAI::GiveRandomResource` (98.51): retail sets wings and the black brick
  last, as the `else` of their chains, not as an initial value. Written so, `this`
  loses its register through the whole function (53).
- `HandleUnitContact` (99.33): retail holds the goal in two numbers and reads y
  first; the function has 51 too little for that in front of the first `Clip`.
- `RouteToNearbyEnemy` (83.05): 850 units too many in front of the last two `Clip`.
  `PlayVoiceInView`, `CTimer::Expired` and `Start` in the block of the blocked voice
  are too many (76.44).
- `SendTeammateToSwitch` (93.82): `GetScreenPos` is a call for the candidate, which
  needs about 1000 units less in front of it.
- `OnCommand` (99.91, 99.96 at count 192): all calls and branches agree, and the
  instruction count. Left are registers, most of them in the expansions of
  `CGruntMgr::SoleSelectedGrunt`, and the order of one `xor` and `and`.
- `CMultiMgr::CalcSyncCRC` (96.40): retail adds the members in the order of our
  source, ours sorts them. Nine arrangements compiled.
- `CMultiPlayer::ProcessMsg` (88.08): retail steps a second pointer on from the
  packet and takes each field off the size as it reads it. Five forms, none
  better.

## Measured and refuted

- The music tick as one inline member (`play-state.md`): on `CSoundMgr`
  `CMulti::OnUpdate` is 97.26 and `CBootyState::OnUpdate` 99.06 (100), on
  `SoundStream` `CMulti::UpdateGameFrame` is 97.54 (100).
- `CGrunt::GetScreenTile()` in place of the free `ScreenTile(unit)`:
  `TrackAssignedEnemy`, `RouteUnitToGoal` and `IsCoordOccupied` lose their 100.
- `SlotCheatsUsed` (88.89): ten forms more, among them a full-width accessor
  under `LOBYTE` and the mask inside the accessor.

## For other files

- `<new>` is still included by 29 files. It declares `operator delete` as
  throwing nothing, which takes away a store of the exception state; without it
  `PlayMovie` is exact. Five files of this lane are done. `ScanObjectsInRect` and
  `OnLButtonDown` rose with the same commit, but both also change with the count
  alone, and the link lane's headers have moved them back: that rise was most
  likely the names of `<new>` and not its `operator delete`.
- `CPlay::GetStatusBar()` exists now: forty places in `GruntzMgr.cpp`,
  `GruntMgr.cpp`, `Grunt.cpp` and `GruntBehavior.cpp` read `m_statusBar` from
  outside. In `OnCommand` it changes nothing (99.85 for 99.86).
