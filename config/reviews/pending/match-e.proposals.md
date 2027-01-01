# Proposals: the logics, the status bar items and the object factory (match-e)

Scores were measured in a trial and then reverted unless a line says otherwise.
"Cost" and "budget" are those of `gruntz walls inline-trace`.

## Reading the register trace

- cl 5.0 gives scratch registers in turn, eax, ecx, edx, and `gruntz walls
  register-trace` lists each request. Where a function differs from retail only
  by a rotation that starts at one instruction, retail has one request more or
  less in front of it. A value is such a request when it is used where it is
  written. It is a named value, and leaves the rotation, when it passes through
  an inline's `this` or parameter and something separates it from its use: a
  store in between, or the end of a basic block.
- A test the compiler removes still ends the block. `if (p == NULL) { return
  NULL; } return p;` in an inline leaves no instruction and moves every register
  behind it. Most constructors of this lane were closed by reading this way.
- This belongs on a page of `docs/vc5/patterns/`.

## `CGrunt` constructs 24 to 48 too much (lane of `Grunt.h`)

`GameSerializationCallback` (0x00d2a0, 99.99) is right but for the base
constructors inside `CCoveredPowerup` and `CGiantRock`, which are the wrong way
round. Replayed with today's trace:

- At `CCoveredPowerup` 3,136 is left for 40 calls, 78 each, and `CTileTrigger()`
  costs 79. It expands with 24 to 48 less spent in front, and `CGiantRock`'s is
  then refused without any other change.
- In front stand `CGrunt` (539), `CRollingBall` (101, one `Coord`, one `CTimer`),
  `CTeleporter` (90, one `CTimer`) and classes without members of their own. A
  member with a trivial constructor costs its class 11, so three or four members
  of `CGrunt` that have one now (`Coord`, `CTimer`, a vector) had none.
  `CGrunt(CDynamic*)` is exact either way: such a member leaves no code.
- Behind `CGiantRock` and in front of `CVoiceTrigger` the classes then need 16 to
  94 more (front 24), 25 to 103 (front 33) or 36 to 114 (front 44). Up to 66 more
  can stand there today without changing a call.

### The back half: vectors that are two numbers

`CSpotLight` has three `DoubleVector2`. The same pairs are loose in its
neighbours, and each as a vector adds 11:

| class | pairs | cost |
| :-- | :-- | --: |
| `CPathHazard` | `m_posX/Y`, `m_unitX/Y`, `m_roundBiasX/Y` | 33 |
| `CKitchenSlime` | `m_posX/Y`, `m_dirX/Y` | 22 |
| `CObjectDropper` | `m_posX/Y` | 11 |
| `CProjectile` | `m_posX/Y`, `m_dirX/Y`, `m_roundX/Y` | 33 |

The `Coord` candidates are `CStaticHazard::m_tileCol/Row`,
`CBoomerang::m_launchX/Y` and `CProjectile::m_targetPxX/Y`, `m_curX/Y`,
`m_sourcePxX/Y`. All of them together pass the limit, so not every pair is one.
The sum is evidence that some are, not which. This is a change of fields, for the
rename pass, after `CGrunt`'s half.

## `AddSelectedTabItems` lacks two inline calls in one place

The constructors of the status bar items are right: `AddAllItems`,
`AddDialogItems` and now `AddGameTabItems` have retail's calls with them.
`AddSelectedTabItems` (0x102250, 98.08) expands three calls of `CStatusBarItem()`
that retail keeps. The replay agrees with retail when two to four more free
inline calls (cost up to 40) stand between the fourth background of the resource
tab and `AddTabItem` of the first belt. One is too few, and none may stand behind
that `AddTabItem`, so it is no accessor that all three belts or the nine chips
use. Two empty calls in a probe confirmed it (98.76); what is left then is which
failure exits are shared and some stack slots. Retail shows no instruction there,
so what the two calls were is open.
This replaces the paragraph "The constructor of `CStatusBarItem` costs ..." of
`status-bar.md`.

## Helpers recovered here that reach other files

- `LookupObjectById` (landed) has the two early returns `LookupSpriteObjectById`
  has. Open-coded look-ups of the same kind are left in `LevelTimer.cpp` (two),
  `GruntBehavior.cpp` (its file-local `FindRegisteredObject`), `GruntMgr.cpp`
  and `GruntzMgr.cpp`. `CLevelTimer::Update` goes from 98.81 to 99.98 with it and
  `FinishToobMoveAnimation` from 98.22 to 100.
- `CUserLogic::GetOwnObject()`: the logic's own object, NULL when there is none.
  Eleven constructors need the block its test ends. In most of them several sites
  give the same bytes, so the place is not proven, only that there is one. It is
  not the getter of foreign gruntz: with the test, `GetSpriteObject` takes
  `CGrunt::Idle` from 100 to 92.62. Twelve bodies of `SetSortKey`, which all
  eleven call, were tried as the carrier instead and change nothing. Its name is
  ours.
- `CUserLogic::ClearCallbacks()` clears the two callbacks and the code of the
  gate. Constructor and `Archive` have the three stores in the same order, and
  the call behind `BuildLogicTypeTable` is what gives `CLightFx`, `CWayPoint`
  and `CGuardPoint` retail's inline calls at the same time.
- `CImageSetMgr::FindImageSet`: the registry's own look-up. `CWap::FindImageSet`
  calls it. Sites that write `m_world->FindImageSet` and are off by a rotation
  there may be `GetImageRegistry()->FindImageSet`.
- `CPlayerSlot::SetFocus(x, y)` and `CPlay::SetAnchor(index, x, y)`: retail loads
  y before x, as for the arguments of a call.
- `SetPlayerOf(object, player)` in `FortressLogic.cpp`: `CExitTrigger` needs a
  removed test of the new sprite between the load of the player and its store.
- `GetScreenPos()` returned by value is `ScreenPos(m_object)` in this lane's
  constructors; replace it when `CUserLogic::GetScreenPos` changes.
- `CWarlord` numbers the warlords from 1 in its constructor: `owner + 1` is kept
  from in front of the colour look-up to the switch. `WarlordOwner` may have
  started at 1.

## What still differs, by function

| function | score | what differs |
| :-- | --: | :-- |
| `CGruntCreationPoint` | 94.10 | retail works the player's index out twice, for the active test and for the colour. Any removed test between the two gives that (96.87); eax and ecx are then swapped between the game manager and the index. A helper that returns the colour through a pointer changes nothing |
| `CSingleFrameMessage` | 96.36 | retail loads the object between the two halves of the centre, y done and x not; about 60 forms load it in front of both or behind both |
| `CBoomerang::Init` | 90.28 | order of x87 instructions: retail loads the launch point before it stores the centre; 13 forms |
| `CSpotLight::Idle`, `Stop` | 98.75, 91.84 | order of the four products of the rotation. `Stop` keeps the cosine and the second offset in slots of their own (frame 0x20, ours 0x18). Six ways to write the rotation as a helper or without locals lower both |
| `CRollingBall::Idle` | 99.37 | tile y stands in edx from its first use to `LookupTile`, ours copies it; the old direction is kept on the stack as well |
| `CGruntzStatusBar::Init` | 99.13 | edi and ebx swapped: in retail the zero comes before the screen width in the allocator's queue |
| `CGruntzStatusBar::OnLButtonDown` | 99.71 | as `status-bar.md` says |
| `CActionOptions::Draw` | 94.48 | every scratch register behind `WorldToViewport` is one further: one request that leaves no trace |
| `CInGameIcon` | 99.99 | base and index of two addresses in `SetObjectIdAt` |
| `SetTileSet1Colors`, `SetTileSet3Colors` | 99.38 | operands of an `or`; no count of names tried brings them above 99.38, while their siblings reach 100 |

## Ledgers

- `docs/todos/rule-exceptions.tsv`: drop the second row of `0x0e1b90` (the two
  damage reads) and the row of `0x0fb7a0`; both constructors are exact through
  those accessors. Of the first row of `0x0e1b90` the direct
  `m_object->m_smarts = -1` stands (97.84 with `SetSmarts`).
- New rows, direct fields where an accessor exists: `0x0b23a0` and `0x095b10`
  write `m_smarts` directly in the arms that compare the image set's name (99.35
  and 98.48 with `SetSmarts`), `0x101580` reads `m_gameMode` four times (99.99
  with `GetGameMode`).
- `docs/todos/state-drops.tsv`: drop `0x09cf00`, exact now.
- `cleanup-fortress.md`, "One lookup helper, 23 places": done, see above.
