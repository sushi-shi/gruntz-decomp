# Proposals: the libraries, second pass (lane match-d2)

"Count" is the number of names in front of a unit (`gruntz names-in-front`).

## Rules that closed functions

- **VC5 keeps a pair of parentheses in a float expression as a node.** It fixes
  which operand of a commutative operation is loaded first, and it stops the
  compiler from turning `a + b * C` into `a - b * (-C)`. So redundant
  parentheses of a macro or of a sum of products are source facts: a retail pool
  without the negated constant, or one `fxch` more or less, shows them. This
  alone closed `ColorRampTable`, `FlashTable` and `RotateRasterize` and half of
  `ProjectWallQuad` and `ImageRotateBlit`. In integer expressions parentheses
  changed nothing.
- **A value the compiler shares or moves out of a loop by itself lies in memory
  (`fstp [t]; fld [t]`, or an integer copy of a float); a named local stays on the
  FP stack.** `ProjectWallQuad` and `ImageRotateBlit` are exact with every distance,
  corner, sine and cosine written at its use, the two angles inside the loop.
- **Keys decide the operand order of `a->x & b->y`.** The symbol declared first is
  loaded first; a call result that is passed on without a local has another key
  than a local. A function that does not move with the count may lack such a local
  and become "a count" function with it (`CollideBroadcast`, `DecodeBmp`).
- **An inline wrapper is an inline budget of its own.** A call inside a wrapper sees
  the caller's budget divided by the sites that remain. Where retail expands the
  first of two equal calls and refuses the second, or refuses a body that costs less
  than the budget, look for a wrapper of a line or two (`CPlane::WorldToViewport(RECT*)`,
  `CWorldMgr::WorldToViewport`).

## The count

Exact at these counts with the source as it stands.

| unit | function | counts |
| :-- | :-- | :-- |
| `dynamicmgr` | `CollideBroadcast` | 7, 8, 15, 16, 39, 40, 47, 48 (source changed here) |
| `fileimage` | `DecodeBmp` | 10 to 48 (source changed here) |
| `shadetablecache` | `BlendTable` | 384, 448 |

