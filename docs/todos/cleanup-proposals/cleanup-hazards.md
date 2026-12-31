# Cross-file proposals: the hazard, static hazard, toob spike and effect logics

Changes that these files call for in files outside them. Each bullet says what
to change, where, and on what evidence. Addresses are retail RVAs.

## `CUserLogic::GetScreenPos` returns a `Coord` by value

- **Change.** In `include/Gruntz/UserLogic.h` replace
  `void GetScreenPos(Coord* out);` by an inline member that returns the value:

  ```cpp
  Coord GetScreenPos() const {
      Coord pos;
      pos.Set(m_object->m_screenX, m_object->m_screenY);
      return pos;
  }
  ```

  Use it where a logic's constructor reads its own position:
  `m_object->m_screenX = (GetScreenPos().m_x & ~TILE_MASK_PX) + TILE_HALF_PX;`
  and the same for Y, in the `SNAP_OBJECT_TO_TILE_CENTER*` macros of
  `TileSnapMacros.h`, in `DECLARE_SNAPPED_SCREEN_PIXEL_PAIR`, and in the
  direct reads named below. `CGrunt::StartDeath` also uses
  `SNAP_OBJECT_TO_TILE_CENTER` and reads the fields directly in retail, so the
  macro needs a second form for it. The callers that pass `&pt` become
  `pt = x->GetScreenPos();`. They were not converted or measured.
- **Evidence.** The retained body at 0x29a50 (`BattlezMapConfig.cpp`) loads
  the out pointer into EAX and returns it with `ret 4`: that is a function
  returning a two-word structure, not `void`. Its body is expanded in the
  constructors: there retail keeps the position in EAX and the object in ECX
  at 21 read-modify-write sites of twelve constructors, and at none outside a
  constructor. Our direct reads give the two registers the other way round;
  the 40 counts of names in front tried on `CToobSpikez` change nothing.
- **Measured** in scratch copies, scores by `gruntz match`, with a free inline
  of the same body; the member form gives the same listings:

  | constructor | now | with it |
  | :-- | --: | --: |
  | `CGruntPuddle` | 56.17 | 100 |
  | `CTeleporter` | 96.39 | 100 |
  | `CSecretLevelTrigger` | 97.78 | 100 |
  | `CSecretTeleporterTrigger` | 97.88 | 100 |
  | `CVoiceTrigger` (the four `m_area` edges too) | 92.51 | 100 |
  | `CToobSpikez` (`m_speedX = GetScreenPos().m_x >> TILE_SHIFT_PX`) | 96.50 | 100 |
  | `CSpotLight` | 98.27 | 99.89 |
  | `CRollingBall` | 92.90 | 99.06 |
  | `CPathHazard` (waypoint 0 too) | 99.92 | 99.96 |
  | `CInGameIcon` (all reads in the constructor) | 98.68 | 99.47 |
  | `CWarlord` | 93.32 | 94.11 |
  | `CTileTrigger`, `CBrickz` (their `tileX`, `tileY`) | 92.90 | 93.73 |

  In `CVoiceTrigger` the right and bottom edges are written
  `(extent.right << TILE_SHIFT_PX) + GetScreenPos().m_x + 7`.
- **Not everywhere.** Applied to every read, `CExitTrigger` falls from 97.76 to
  92.43, `CDroppedObject` from 94.72 to 91.88, `CStaticHazard` from 95.25 to
  92.97 and `CUFO` from 100 to 99.89: the extra calls use up the inline budget
  or the read was direct. Convert the snap first, then each other read by
  itself.
- **A second pair.** `CKitchenSlime` turns its SpeedX and SpeedY fields from
  tiles to pixels with the same register pattern. A by-value reader of that
  pair leaves one register in that constructor (99.70 now). One site only, so
  the owner of the helper is open.

## Owners

- **`g_typeCounter` (0x21aea8) belongs to `LogicEventDispatch.cpp`.** Define it
  there, behind `g_typeColl`, and drop it from `HazardLogic.cpp`. Retail has it
  between `g_out_of_memory` (0x21adf4, unit `zdvecrealloc`, link order 215) and
  Blowfish's `s_bf_P` (0x21aeb0, link order 231). `LogicEventDispatch.cpp` is
  unit `buteglobals`, link order 228, and defines `g_typeColl`, the table the
  counter indexes. The hazard unit has no other initialised datum.
- **`CKitchenSlime::RegisterType` is `RegisterActs`.** Rename it in
  `KitchenSlime.h`, `HazardLogic.cpp` and its call in
  `GameObjectLogicTypes.cpp`. `CProjectile::RegisterType` and
  `CProjActObj::RegisterType` do the same work.
- **Free act registrars are class members.** `RegisterSpotLightActions`,
  `RegisterPathHazardActions` and `RegisterExplosionActions` register the acts
  of one class each, as the static `RegisterActs` of the other logics do.
  `ObjTypeRegistrars.h` declares them and `GameObjectLogicTypes.cpp` calls
  them. The bytes cannot tell the two forms apart.
- **`HaznColl.h` holds one include.** `StaticHazard.h` and `StaticHazard.cpp`
  no longer use it. `ActionArea.h`, `ActionArea.cpp`, `Projectile.h` and
  `Projectile.cpp` can include `ActReg.h` and the file can go.

## Names

- **Two flags of a map cell.** Add to `MapCellFlags.h`:
  `CELL_FLAG_ROLLING_BALL = 0x10000000`, set by `CRollingBall::Update` on the
  tile the ball rolls to and cleared on arrival and explosion, and
  `CELL_FLAG_STATIC_HAZARD = 0x08000000`, set by `CStaticHazard` while its
  animation hurts. Both are inside the `0x1bf40000` that
  `BrickzCell::SetTileAttributes` keeps. Three sites in `HazardLogic.cpp` and
  four in `StaticHazard.cpp` still write the numbers.
- **`SORTKEY_ROLLING_BALL_BASE`** is the base of every sort key ordered by
  screen Y: the static hazard, the checkpoint and `ConvertGrunt` use 100000
  the same way. `SORTKEY_BY_SCREEN_Y` fits all of them.
- **`EXPLOSION_HITS_AREA`** (`Explosion.h`) is the 1 that
  `CTriggerMgr::SpawnExplosion` stores in the Score field.
- **`IsObjectAt(object, position)`**, a free inline in `HazardLogic.cpp`,
  could be a member of `CGameObject`. Two logics of the file call it. In the ball the
  helper with the target by reference raised the score from 96.97 to 98.25
  over the direct comparison.
- **The nine direction statics end in compass letters.** All 106 units that
  hold them place them in the order E, N, S, W, NE, NW, SE, centre, SW. The name hash
  adds the last character, and four times the one before it, so any common
  prefix with the suffixes `E N S W NE NW SE SW` gives that order unless a
  bucket wraps. Our `s_gruntDirNorth` and the others do not fit. The prefix is
  not found, nor is the name of the per-class act table that stands among
  them (`CActRegPool<T>::s_table`, `ActReg.h`): with that name four of the
  eight tables of this lane are out of place.

## Shared inline

- **`SET_DRAW_FILL_FRACTION`** could be a `CRenderState` member beside
  `SetDrawFill`. The two `CUFO` sites only match when the object is read once,
  which a member call does; the macro needs a local for it.
