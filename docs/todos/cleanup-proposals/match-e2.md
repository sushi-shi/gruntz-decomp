# Proposals: the logics and the status bar, second pass (match-e2)

These replace the table "What still differs, by function" and the section "The
count of names in front" of `docs/todos/cleanup-proposals/match-e.md`, and its
paragraph on `CGruntCreationPoint` and `CSingleFrameMessage`. Scores were
measured in a trial and reverted unless a line says otherwise. "Count" is the
number of names in front of a unit (`gruntz names-in-front`).

## Counts above 511 matter

- **The key of a name crosses a multiple of 65,536, and code changes there.**
  The units of the game have about 60,000 names in front of them, so some
  6,000 more bring a function across. Two values of equal rank then change
  their order, and stay so for 65,536 counts. No scan of 0 to 511 reaches it.
- `CSpotLight::Idle` and `Stop` prove it. One text gives, each at its own count,
  retail's two functions and the versions of the demo of December 1998, of the
  demo of January 1999 and of 1.01.
- On the tree of this lane, with the counts 6144 to 6160, 8192 to 8207 and 8228 to
  8256 tried: `hazardlogic` has 39 of its 40 functions exact with 6159, 8207, 8231
  and 8233 (36 with none), `minimap` 22 of 24 with 6149 (13 with none). Only
  `CRollingBall::Idle` and two palettes are left there.
- **Every open unit was tried with eight counts** (6145, 6146, 6149, 6150, 6153, 6154,
  6159, 6160), 76 units. They have 1,940 exact functions with no count and 1,980
  with the best of the eight for each unit; 1,955 if all were told 6159. So the
  original's headers may simply have had about 6,150 names more than ours. New
  against what the files of the other lanes say: `CDynamicMgr::CollideBroadcast` is exact with
  6150 ("neither the order nor the count changes it", `match-d.md`), and
  `CCompConAI::PursueNearbyEnemy` with 6150 (99.99 with none).
- **The table cannot hold them.** `gruntz.names_in_front.table` takes 1 to 511
  (`PERIOD`), and the search tries no more. A second search of 5,600 to 8,300
  would do; not done here, since it changes the tool and its table's contract.
- A function that changes with the count and was "exact at none of 512" deserves
  that search before its source is suspected. The files of the other lanes name
  many.
- The other builds show it first: where `gruntz sibling diff` gives a second
  version of an unchanged function, one source has to reach both by the count.

## What made functions exact

| function | was | what it took |
| :-- | --: | :-- |
| `CWarlord::SetBattleCry` | 99.90 | `ActFindId` keeps its result in a local. The header lost it in `0335a5365` together with the union it stood in. `CGrunt::SetFreeze` (99.91) is exact through it as well |
| `CInGameIcon::CInGameIcon` | 99.99 | the cell of the last call read with `GetScreenX()` and `GetScreenY()` of the sprite |
| `CSingleFrameMessage` | 96.36 | y in a local, then the two stores through `GetOwnObject()` |
| `CActionOptions::Draw` | 94.48 | the back page fetched through a local of the game manager |
| `CSpotLight::Idle`, `Stop` | 98.75, 91.84 | the products in parentheses, one text for both; exact with a count |
| `CMiniMap::DrawBorderRaw` | 98.45 | the loop of `DrawBorder`. 1.01 has it unreduced, which shows the two offsets; exact with a count |
| `CProjectile::Move` | 99.99 (best 100) | `World()` returns its pointer by value |

- **A getter that returns `T* const&` is a question.** `World()` and
  `GetLogicRecord()` return by value now: no function lost by it, and
  `CGruntzMgr::Setup` went from 99.17 to 99.75. `GetSpriteObject`, `GetMainPlane`,
  `GetSound`, `UserLogic`, `GetGameWindow` and `GetSurface` are right as
  references, exact functions fall without it. `GetPageMgr` gives the same bytes
  either way.

## What still differs

- **`CProjectile::Init`** (99.98): one pair, `sar eax` and `sar edx` in the wings
  case. Ours is what Europe, Poland and the demo of February 1999 have, so the
  source is right and a count decides. 0 to 64 and 66 counts up to 66,000 do not
  have it. It was 99.94; the three registers of the shadow are right since
  `GetLogicRecord()` returns by value.
- **`CGruntCreationPoint`** (94.10): a test of the *player's number* that changes
  nothing, in front of the active test or of the colour, makes it exact.
  `GetPlayer` is not its place: with a range check in it that leaves no code the
  constructor is exact, and `CCompConAI::AddGruntz`, `TryResurrectGruntAt` and this
  class's own `Archive` fall. Not applied, nothing says what the test was. A
  getter of the number for this class alone, checked in a debug build, would do.
- **`CBoomerang::Init`** (90.28): the same bytes in all six other builds, so no
  count is involved. Read from retail: the centre's y is worked out first and lies
  in memory, used twice from there, so it is a value the compiler shares and no
  local; the centre's x is stored and read back; the radius works x out in front
  of y, has no by-value parameters (ours stores two that nobody reads), and the
  zero of the angle stays behind it, which a store through a pointer explains.
  Some 75 forms were read against this. Nearest are a local for the centre's y
  (91.76, 11 rows) and locals for both with the radius from them (92.81).
- **`CRollingBall::Idle`** (99.37): as before. The cell's flag cleared through a
  helper, or the tile built as a point, compiles the same or worse.
- **`CGruntzStatusBar::Init`** (99.13): the allocator gives the width 48 (one block,
  6 times 8) and the constant 0 only 40 (6 times 2 and 7 times 4); retail has them
  the other way round. Two uses more of the zero behind `Reset()` would do it, or
  one in each half. 10 forms of the size, 12 of the zeroes and 5 probes that end a
  block change nothing.
- **`OnLButtonDown`** (99.71): the constant 1 of the destruct arm gets `ebx` with a
  weight of 2. Retail gives it none, so its range has two references less or two
  blocks more. 15 forms and 7 probes change nothing; the arm as one or two inline
  functions loses (94.18 to 99.45).
- **`AddSelectedTabItems`** (98.08): two objects with an empty constructor (`CRect`,
  `CPoint`, `CSize`) in front of the first belt give all 163 calls (98.76). Retail
  then has one shared failure exit for the four backgrounds and the first belt and
  another for what follows, ours has one for all: something ends there, right
  behind the first belt. Three slots of the chip loop differ as well.
- **`CSBI_WarlordHead::Draw`** and **`SetTileSet5Colors`**: a count, as `match-e.md` says.

## Ledgers

- `docs/todos/state-drops.tsv`: the two rows of this lane go when the table of
  counts takes larger numbers.
- `src/Gruntz/GruntBehavior.cpp`: `CGrunt::SetFreeze` is exact and still carries
  `@early-stop` and a note on two registers; it belongs to the grunt lane.
- `docs/vc5/names-in-front.md` says "512 is not a law" and lists four functions that
  change with larger counts. The crossing of 65,536 is the reason to add there.
