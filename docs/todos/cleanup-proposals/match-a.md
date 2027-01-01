# Proposals: lane match-a, second part

These replace the entries of the same functions in
`docs/todos/cleanup-proposals/match-a.md`.

- `GruntUsingItem` 0x075e90 (86.63): the inline budget is settled. The share is
  48 at `GetValue` inside `LookupTile`, 50 at the shovel, where `SetValue` is
  called, and 51 from the Gauntletz rocks on; all 89 calls and 179 relocations
  agree, and `play.obj` keeps `CPlane::GetValue`. It took tile centres written
  out instead of 26 calls of `TileCenterPixel`, the accessors of the brick arm
  and the puddle, `GetScreenPos` in the splash and five constructed points, two
  of them for `m_pendingTriggerPx`: with its members stored one by one the
  shovel expands `SetValue` again. `CGruntPuddle::GetGaugePoints` is inferred
  from the one site the budget still missed; the field was the only one of the
  puddle read from outside without a getter.
  What is left is registers: 1246 of 1361 instructions align and 960 are the
  same. In the spy arm retail eliminates the counter of the rings and rebuilds
  it from the right column for the exit test. With `left` and `firstRow` named
  once in each ring and the span taken from the ring ours does too. The form
  before it, `x = tileX - ring - 1 + col` in the loop, reads 88.51 with 988
  instructions aligned.
- `OnAction` 0x079520 (99.85 and 90.75): not an inline decision on the edge.
  Every traced call agrees, and the solver says that no budget edit reaches the
  one `CLightFx::Init`: it is the tail of a call that the compiler merges or
  repeats. Compiler state.
- `GetClosestEnemyGrunt` 0x077df0 (93.30): one block is left, the box of
  `AttackTileNeighborhood`. Retail takes left and top from the loaded values and
  right and bottom from copies. Twelve orders of the edges, and the box through
  `GetTileX` and `GetTileY` (58.70, the budget runs out) or `GetScreenTile`
  (87.41), were tried.
- `WireTileSwitchLogic` 0x06c130: the two voices 0x3f2 and 0x335 are
  `CGrunt::PlayVoiceInView` written out. With the calls the function compiles at
  91.70 where it stands at 91.68, but its best of 93.71 belongs to the old
  source. Not applied.

`CGrunt::GetScreenTileX` and `GetScreenTileY` of `GruntMovementInline.h` are
`CUserLogic::GetTileX` and `GetTileY`: in `GetClosestFriendlyGrunt` they compile
the same. Five other files still call the old pair.
