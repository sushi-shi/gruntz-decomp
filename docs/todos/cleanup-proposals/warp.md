# Lane `warp`: proposals

`CBootyState::UpdateWarp` 0x01b690 is not exact: 7 of 528 rows, as before. No source is changed.

## The repeated lines: a short helper is possible, a long one is not

| reading | result |
| :-- | :-- |
| a member without a parameter for `Show; SetScreenX; SetScreenY` of the current letter, in the two later places | the same code, at 16 counts from 0 to 1,023 |
| the same that returns whether there was a letter to start, with the test of `m_warpLetterIndex` in it | the same code, at the same 16 counts |
| one helper for all three places, the letter as its parameter | 35 rows: retail reads `m_warpLetterIndex` again for each statement |
| the same, the letter by reference | 32 rows |
| one helper for a letter of the skip loop, in both functions | 84.40, and `HandleContinueInput` falls to 58.52 |
| accessors for the two sprite arrays | 86.93 |

- So the helper can only be `StartWarpLetter()`, it ends before the two flags, and the first letter does not
  use it. Retail's bytes do not tell it from the written-out lines. I left it out: nothing but the
  repetition speaks for it.
- The flags cannot belong to it. The two places store them in a different order, and cl keeps the last store of
  each: written twice in one block, only the second pair is left, in its order.
- The skip loop is not one inline function of both. Its letter block has a `CString`. cl does not consider
  such a helper in `HandleContinueInput` at all, which then keeps a call; in `UpdateWarp` it is expanded, but
  `GetWarpLetterName` and one `Play` become calls. A macro cannot be excluded. The loops differ as
  well: only `UpdateWarp` tests each letter against the level, with an `else` arm that shows the icon.

## The other builds

`gruntz sibling` finds no second version. 1.01, Europe and Poland have `UpdateWarp`, `HandleContinueInput` and
`InitWarp` as retail. In the three demos it places no `UpdateWarp` and no `InitWarp`, and their
`HandleContinueInput` is a short one of 52 instructions. Read in the demo of 1998-12-05: only four functions that
`return true` stand between `FormatStatValue` and `OnUpdate`, and the short function has no letters. Claw and Get
Medieval lack `UpdateWarp` and `HandleContinueInput`, so I did not search the debug builds of other games for a
helper of them. Retail keeps none out of line behind `UpdateWarp`: its two jump tables and padding stand there.

## What a source has to do, measured

The 0 has -94 in round 3, the -1 of the loop has -80 in round 2. With only the priority of one of them changed, **14
is enough and 12 is not**: 0 raised by 14, or -1 lowered by 14, leaves no row. The same through the weight of a
block, one block at a time, each of the 80 with 4 values fewer to 8 more:

- 2 values more in the block of `CString letter;` (b12), or 4 more in that of `GRUNTZ_NORMALGRUNT_IDLE4` (b11),
  or 1 in b12 with 2 in b11: as o1 found;
- 4 values fewer in the block of the icon loop (b25), or at the end of the letter block (b18). Retail's code there is
  ours already, so I see no source for it;
- 7 values more in the last block that starts a letter (b73).

Through stores of one constant, told to that constant alone:

- of 0: **one** more at the end of the letter block (b18), two more in b11, b12 or b73, four more in the first block or
  in one of the two that look up the sound (b34, b38). In b10 and b72, which only pass the 0, none helps;
- of -1: one fewer in b18, but retail has that store;
- of 0xdc, the `WARPLETTER_Y` of both arms: two more in b10 or in b19.

The store in b18 and those of 0xdc are new, the tool hid them until now. No source was looked for.

How a value can be there and leave no code:

- A removed test can leave **two values** in the block in front of an `if`, where both arms use its expression. Seen
  at one place only: `if (m_letterGruntSprites[i] == NULL) TRACE(...)` in the `else` arm puts them into b10, wherever
  in the arm it stands. There they do not help, and they turn other registers (29 rows, and 17 in
  `HandleContinueInput`). By the same rule b12 would need an expression that all four cases and the code behind the
  switch share. I see only the address of `letter`. That is a reading, not a measurement.
- No value is left by: the unused `this` of a helper, copies of parameters, returned `b32` values, own returns
  in every arm, a store that is written again in the same block. All of these are gone before the registers
  are given out.

Refuted with the same code: `GetWarpLetterName` as a member of `CStatsMgr`; its index by reference or in a local; a
return of its own in all three arms; the last arm with the guard turned round; `if (!SetAnimationByName(...)) TRACE`.
Refuted with other code: a NULL test of the text in the helper 55 rows, a test of the index 13, the letter in a
`const char*` first 36.

Compiled: 10 readings and 11 probes of the mechanism.

The text of the animation as a named local, `CString animationName = "GRUNTZ_PICKUPS_" + letter;`, tried after the hint
of one more store of 0 in b18: refuted. In the skip loop alone 15 rows, with the later place too 44, and 2 in
`HandleContinueInput`. Retail reads the text from the result of `operator+`, so it is a temporary, as it is here.

## For the tools: a told reference went to all constants

`o1.md` says it first: `GRUNTZ_C2_USE`, and with it "one reference to N more" of `walls priorities`, found a value by its
operand number, and every constant has the number 0. So the number went to every constant, each in the next block
that refers to it. Mended in lane `prio`:

- a constant is found by its number, an address by the key of its name, and only in a block that refers to it;
- here "0 in b73" and "4 in b72" were one finding. The second is gone. 0 in b11, b12 and b18 and 0xdc in b10 and b19
  are new: before, the same number raised the -1 too;
- so an older "nothing" of the tool may have missed a constant as well. Hints for ordinary values are the same:
  12 of 12 in `SetCurrentDestination` 0x04c170.

`walls priorities` counts a reference as two stores. A compare or a `push` of a constant adds nothing to its weight, a
store adds the weight of the block once, and a block that it only passes takes that away.
