# Proposals: the grunt's matching lane

## Ledgers

- `docs/todos/rule-exceptions.tsv`: both rows of `0x052fb0` `Teleport` describe
  code that is gone; `SetSmarts` is called and the function is exact. One new
  row: `0x052fb0`, plain member access, `m_object->m_screenX` and `m_screenY`
  are assigned directly; `SetScreenX` and `SetScreenY` are two inline sites more
  and then one `operator[]` is called that retail expands.

## `GameSerializationCallback` is exact with two changes that go in together

Measured as headers on `serialobjectfactory` (99.99 to 100.00, every other row of
the unit held, on main at `f2708088e` plus this lane):

- **Four points of `CGrunt` have no constructor**: `m_reserved1dc`,
  `m_arrivalTargetPx`, `m_toolTargetTile` and `m_pendingTriggerPx` are `POINT`.
  They are the only four that no function copies or assigns as a whole. Each
  point member with a constructor costs 11 in `CGrunt()`; 44 less puts
  `CCoveredPowerup` (79 of 79) and `CGruntToyTimeSprite` (78 of 79) right.
  `ToolTargetTile()` then returns `Coord(m_toolTargetTile.x, m_toolTargetTile.y)`.
- **`CPathHazard` has three `DoubleVector2`**: position, unit and round bias, as
  `CBoomerang` and `CSpotLight` have. Without them the 44 reach the end of the
  function, `CVoiceTrigger()` (59 of 79) expands and its kept copy 0x13470 is lost.
  At least 25 and at most 103 are wanted behind the sprites. Two pairs of
  `CKitchenSlime` were only tried together with others.
- Not `CProjectile`: with its three pairs as vectors its kept constructor 0x126e0
  falls from 100 to 21.70.

Users to change: `GruntBehavior.cpp`, `Grunt.cpp`, `GruntMgr.cpp` (two writes of
`m_pendingTriggerPx`), and the path hazard's own functions. Not applied here,
because the last two are other lanes' bodies.

`CGrunt(CDynamic*)` and `CMovingLogic(CDynamic*)` decide nothing about such members:
`SetMaxStep` (53) stays a call while the grunt's constructor has 39 sites or more,
and it has 51.

## After the position is returned by value

Lane C has `Coord GetScreenPos()` and `GetScreenTile()` in work. Measured with that
form here: `UpdateGooberz` 95.66 to 96.81, `UpdateTimeBombz` stays at 93.17. A tile
costs 52 then and 58 now; the bomb step wants 46, so that the first `CRect` inside
the first `Clip` gets its 60.
