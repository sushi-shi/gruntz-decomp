# Proposals: match-c, second part

## The count

Measured with `gruntz names-in-front`; the sources stay as they are. Quick set:
0 to 15, 32, 64, 96, 128, 192, 256, 384.

- Exact with a count, the cause stands in front:
  `CLevelTimer::AddTime` (4, 12, 28, 44, 60, 68, 76, 92, 108, 124 of 0 to 127,
  every count tried), `CCompConAI::PursueNearbyEnemy` (2 to 9),
  `CPlay::RandomizePlayerAssignments` (1, 3, 5, ... 15). The counts belong to the
  headers of that day: two rebases earlier `AddTime` had others.
- Changes, exact at none, so something else is wrong as well:
  `StepDefenderUnit` 99.99 at 288 to 298 and 300 to 355, every count tried;
  quick set only: `CGruntzMgr::Setup` 99.41 at 9 and 10,
  `CPlay::AddObjects` 96.53 at 256 and 384,
  `CChatMgr::DrawCenteredString` 97.82 at 192, 256 and 384,
  `CMultiMgr::CalcSyncCRC` 96.43 at 64, `FindNearestEnemyInBox` 83.36 at 32.
- Does not change with any count of the quick set: every open function of
  `multi`, `multiplayer`, `multistartdlg`, `bootystate`, `creditsstate`,
  `battlezgoostep` and `battlezswitchstep`, and the others of `compconai`,
  `play` and `gruntzmgr`. What differs there is a register or an order, and its
  cause is in the function. `CControlMgr::Update` was one: two locals where the
  original reads the members.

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
- `OnCommand` (99.93): all calls and branches agree, and the instruction count.
  Left are the registers of four expansions of `CGruntMgr::SoleSelectedGrunt` and
  the order of one `xor` and `and`.
- `CMultiMgr::CalcSyncCRC` (96.41): retail adds the members in the order of our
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

- `<new>` is still included by 29 files. Without it `PlayMovie` became exact and
  `ScanObjectsInRect` and `OnLButtonDown` recovered here; five files of this lane
  are done.
- `CPlay::GetStatusBar()` exists now: forty places in `GruntzMgr.cpp`,
  `GruntMgr.cpp`, `Grunt.cpp` and `GruntBehavior.cpp` read `m_statusBar` from
  outside. In `OnCommand` it changes nothing (99.85 for 99.86).
