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

## `GameSerializationCallback`: lane B's change, measured again here

Lane B applies it; nothing of it is in this lane. As headers on
`serialobjectfactory`, on top of this lane's `CUserLogic`:

- four points of `CGrunt` as `POINT` and the three pairs of `CPathHazard` as
  `DoubleVector2` give 100.00;
- three points, without `m_pendingTriggerPx`, stay at 99.99: the two writes in
  `GruntMgr.cpp` are needed;
- the vectors alone change no call; the points alone lose the kept
  `CVoiceTrigger()`.
- With the vectors in `HazardLogic.cpp` (46 uses) the functions of `CPathHazard`,
  `CRainCloud` and `CUFO` keep their bytes, but `CPathHazard::Moving` is then an
  edited function that compiler state moves between 100 and 99.99.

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
- Positions and tiles, measured with the settled accessors of `CUserLogic`. In use:
  `CInGameIcon` (constructor, `Idle`, the last store of `WaitingToRespawn`),
  `CToyPeek::Idle`, the wingz case of `CProjectile::Init`, `CRollingBall::Idle`.
  Retail reads the object itself in `CGruntPuddle::Init` (79.26 with
  `GetTileX`/`GetTileY`), `CTimeBomb::Idle` (91.17), `GiveToGrunt` (81.85) and the
  first tile of `WaitingToRespawn` (86.24). The constructors of `CStaticHazard`
  (90.32), `CToobSpikez` (96.50) and `CTimeBomb` (97.59 with `GetScreenTile`) want
  the position returned by value or built by its constructor, not the pointer form.
- `CWarlord` numbers the warlords from 1 in its constructor: `owner + 1` is kept
  from in front of the colour look-up to the switch. `WarlordOwner` may have
  started at 1.

## What still differs, by function

| function | score | what differs |
| :-- | --: | :-- |
| `CGruntCreationPoint` | 94.10 | retail works the player's index out twice, for the active test and for the colour. Any removed test between the two gives that (96.87); eax and ecx are then swapped between the game manager and the index. A helper that returns the colour through a pointer changes nothing |
| `CSingleFrameMessage` | 96.36 | retail loads the object between the two halves of the centre, y done and x not; about 70 forms load it in front of both or behind both |
| `CBoomerang::Init` | 90.28 | order of x87 instructions: retail loads the launch point before it stores the centre; 13 forms |
| `CSpotLight::Idle`, `Stop` | 98.75, 91.84 | order of the four products of the rotation. `Stop` keeps the cosine and the second offset in slots of their own (frame 0x20, ours 0x18). Six ways to write the rotation as a helper or without locals lower both |
| `CRollingBall::Idle` | 99.37 | tile y stands in edx from its first use to `LookupTile`, ours copies it; the old direction is kept on the stack as well |
| `CGruntzStatusBar::Init` | 99.13 | edi and ebx swapped: in retail the zero comes before the screen width in the allocator's queue. Setters for the dock, the collapsed sprite, the redraw count and the overlay flags change nothing; the two sizes as expressions give 95.63 or less |
| `CGruntzStatusBar::OnLButtonDown` | 99.71 | as `status-bar.md` says. Setters for the warning state and the button frame, apart or as one, change nothing or lose (97.18) |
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
