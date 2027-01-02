# Lane `hard`: the three functions furthest from exact

No function is exact and no source changed. What this lane leaves is the reading of
each function's retail code, the compiler rules behind it, and two instruments. Scores
are as before: `ShadeBlt` 86.34 (98.67 at its told count), `CBoomerang::Init` 90.28,
`ResolveArrival` 97.36.

## The instruments

Both are hooks in a copy of the repository's back-end shim
(`scripts/gruntz/walls/c2shim/c2trace.c`): breakpoints at fixed addresses of `c2.exe`,
each logging from the registers and resuming. They lived in the lane's scratch; the
addresses and what each reads are all that is needed to make them again.

**The x87 register allocator** (`FUN_0045f4b7`; `walls register-trace` does not show it:
doubles are not in the groups it prints).

| address | what is there | what to log |
| :-- | :-- | :-- |
| `0x45f4fb` | behind the first weighing, `ebx` the function | every block (`[fn+8]` → first; `+0` next), every tuple (`block+0x1c` first, `+0x20` end, `+0` next; bit 0 of `+9` marks an instruction): `+4` the operation, `+0xa` the type, `+0x12` the depth of the expression stack, `+0x1c` the destinations, `+0x18` the sources. An operand of kind 1 (`+8`) with `+0x18` pointing at a record of kind 2 is a group: `+0x1c` its number, `+0xc` its priority, `+0x40` the tie |
| `0x45f5a5`, `0x45f5aa` | around `FUN_004609b4`, `ebp` the group, then `eax` | each try and whether it got a register |
| `0x45f55d` | `edx` the set that is split | the groups that go to memory |
| `0x45f51c` | the end | the block once more |

Operations: `0x56` integer to double, `0x60` load of a variable, `0x63` store (into a
variable or into memory; with the stack register as destination it is the pop of a
variable), `0x46 0x48 0x4a 0x4b` `* - / +`, `0x138` a value carried over a statement,
`0x5f` `fxch`, `0x139`/`0x13a` entry into and exit from a split range.

**The numbers of shared expressions** (for the order of operands): `0x40ad6a` is the
making of one (`edx` the operation, the operands at `0x48fae0`), `0x40ae15` has its
record in `eax` (`+0x1c` the number); `0x402650` the same for a temporary; `0x40c75a`
draws a block of 32 numbers, and the return address says for what (`0x401d10`
temporaries, `0x401de4` shared expressions); `0x403930` gives temporaries back.

## `CBoomerang::Init` 0x0e0690 (90.28)

### What retail evaluates

    tpt   = double(m_timePerTile)                  a variable on the x87 stack to the end
    rate  = 3.1415927 / (tpt * (1/32) * m_flightDist)   one copy on the stack, stored last
    cY    = (double(m_targetPxY) + double(screenY)) * 0.5   -> fstp T  (the only stack slot)
    cX    = (double(m_targetPxX) + double(screenX)) * 0.5   -> m_orbitCenter.m_x
    rY    = T - double(m_launchY)                  T read from memory
    m_orbitCenter.m_y = T                          T read from memory again (fld, fstp)
    rX    = m_orbitCenter.m_x - double(m_launchX)  the member read back
    m_orbitRadius.m_x = rX;  m_orbitRadius.m_y = rY
    m_orbitAngle = 0;  m_speed = rate

The loads say the order of the source: `m_targetPxY` first (y of the centre in front of
x), `m_launchX` in front of `m_launchY` (x of the radius in front of y). No instruction
between two `fxch` is missing, so `rate` has no store and load in the middle.

### The rules that decide it (read in `c2.exe`, measured with the first instrument)

- The block is scheduled first (the tuples already stand interleaved, with their `fxch`);
  the allocator only decides which variables live on the stack.
- **A group** is a `double` local, a parameter of an expanded body that was not
  substituted, or a shared expression. Its priority is 3 for the assignment and 1 for each
  use. They are tried by priority, of equal ones the one stored earlier first.
- **A group fails** (`FUN_00460d6b`) when, walking back from its last reference for as
  long as the expression stack is not empty, a store into *another* group stands. It goes
  to memory. Store and load side by side then give `fst` and the value used again (the
  dead stores of `DoubleVector2::Init`'s second parameter in the tree today); store, use,
  load give `fstp`, an operand from memory and `fld`: retail's `T`.
- **The pop of a group that got a register** (`FUN_00460e06`) goes in front of the next
  store into a group behind its last use, else to the first place with an empty expression
  stack. Load and pop side by side leave no code. Apart they give `fld st(i)` at the load
  and `fstp st(0)` later: a copy.
- **A local with one use becomes a plain value on the stack** (no group) unless a call of
  an inline member stands between its definition and its use.
- **`m_cy = v; ... m_cy`** is read as `v` when no store through a pointer stands between
  (that is how `T` gets its second use); the x is read back from the member because the
  store of y stands between.
- A store through `DoubleVector2::Init` goes through a pointer variable and keeps loads
  from being moved over it; `SetX`/direct assignments do not.

### Where the trials stand

| form | `T` | `rate` | the zero of the angle | apart |
| :-- | :-- | :-- | :-- | --: |
| tree: `m_orbitCenter.Init(x, y)`, `m_orbitRadius.Init(..)` | `fst`, one use | register | retail's place | 17 |
| `double y` local, x direct, radius through `Init` | register | `fst` | retail's place | 11 |
| the same, radius through `SetX`/`SetY` | **retail's** | copied (`fld st(3)`, `fstp st(0)`) | behind the store of `m_speed` | 16 |
| centre through a `CBoomerang` inline `(x, y)`, radius direct | register | a plain value, as retail shows it | moved up into the sums | 16 |

- The third row has retail's memory slot: `y` fails because the store of `angularRate`
  stands in front of its last use. Then the load of `angularRate` has been moved up behind
  its store, its pop goes to the end, the two are apart and the copy is stored early.
- The fourth has `rate` as retail shows it and `y` on the stack: no other group is stored,
  so nothing makes `y` fail.
- **Only the two rows with `DoubleVector2::Init` for the radius have the zero of the angle
  where retail has it**, behind the two stores of the radius and in front of the store of
  `m_speed`. A store through a pointer variable keeps the integer stores behind it; the
  setters and the direct assignments are stores through `this` and do not. The head of the
  second row (every load and every `fxch` up to the store of `T`) is retail's but for the
  order of `m_launchX` and `m_launchY`.

### What is left, exactly

Retail has all of these at once, and no trial has:

1. the radius stored through one pointer variable (the angle stays behind it), **x
   evaluated in front of y**, and no second parameter that is stored to the stack. `Init(a,
   b)` evaluates y first and stores `b`; two setters and two assignments go through `this`;
2. the centre's y in memory with two uses, which needs a store into another group in front
   of its last use. The x of the centre cannot be that group: with one use it is
   substituted. `angularRate` can, when an inline member call stands between its
   definition and `m_speed`;
3. `rate` without a copy: its load beside its pop. In every trial with `angularRate` as a
   group stored early, the scheduler moved the load up behind the store. Its rules were not
   read (the pass that orders the tuples is not the one at `0x46333c`, which only places
   the `fxch`).

So the next form to write is a radius set by one inline of `DoubleVector2` that takes what
it subtracts in a way that is substituted (not two `double` by value), and the trace then
says where the store and the load of `angularRate` fall.

Not a source: a block boundary (five values are on the stack there), a call in the range.

## `CDirectDrawSurface::ShadeBlt` 0x13f020 (86.34; 98.67 told)

### What differs

At its told count three orders of the 555 loop differ, together, and the 565 loop is
retail's:

| | retail | ours |
| :-- | :-- | :-- |
| red index `(src >> 10) + ((dst >> 5) & ~31)` | the source part first | the destination part |
| green index | the destination part first | the source part |
| `red \| green \| blue` | blue, red, green | blue, green, red |

`walls keys` turns one order at a time, so it reports that none helps; the three turn
together.

### What the numbers are

The operands are ordered by a hash of the numbers of the values in them. Those numbers
are not of temporaries but of **shared expressions**: the back end numbers every distinct
expression in the order in which it first meets it, in blocks of 32 that begin behind
the last block of temporaries, names and constants (`0x401c98`, kind 15).

- The source pixel (`t580`) gets its number in the first walk, as the 69th expression.
- The destination pixel and its shifted copy (`t793`, `t808`; `t910`, `t925` in the 565
  loop) get theirs later: each rewriting of a loop (strength reduction of `scratch[x]`)
  numbers the whole chain of the body again, 54 numbers a time, twice for each loop.
- So the order in a loop hangs on two things: where the numbering begins (512 here: 16
  blocks are drawn before it), and how many expressions are numbered between the source
  pixel and the second rewriting of that loop.

Measured: four dead statements in the last `else` make no expression but 13 temporaries,
which opens one block more; everything moves by 32 (`t612`), the code stays, and the
score falls to 93.88. So the start alone is not it. With `d4.md`'s ranges, retail has
either 39 to 55 or 67 to 87 expressions more between the source pixel and the destination
pixel of the 555 loop (and the same step again in front of the 565 loop, which keeps that
loop right), or one block more in front and 8 to 23 more. **One more rewriting of each
loop is 54**, which is inside the first range and keeps the two loops in step; nothing
else that was looked at gives a number of that size without code.

Forcing the numbers in the back end is not possible: the records are found by their
number, and a skipped or renumbered record ends in an internal compiler error.

### The trial of this lane

The blend as an inline function (`u16 Blend555(u16 src, u16 dst, u16* red, u16* green,
u16* blue)`, and one for 565, in front of `ShadeBlt`) gives the same 319 instructions and is
**refuted**: over all counts of names and of made names it reaches 88.02 at most, against
98.67 of the macros. Not applied.

The same search says something about the neighbour. `ShadeRect` is exact only in a window
of 16 counts of its own names out of 128: it left the window when the two helpers moved it
by 19, and came back 372 further on. The best of `ShadeBlt` is a window of 16 too (61 to
76 more than the tree has). So both hang on the low bits of the keys of the three table
locals. Names in front of `ShadeBlt` or inside it move `ShadeRect` as well, so if the
tree's count is right for `ShadeRect`, the told number stands for 52 to 67 names more
between the tables of the one and the tables of the other (or 61 to 76 fewer, and ours has
about 35 there). It may as well be chance: one count in eight fits `ShadeRect`, and
`Blit1624` of the same unit is exact 91 further on, not at the tree's count.
Swapping the three table locals into `ShadeRect`'s order (blue, green, red) leaves the
score at the tree's count as it is (86.34); its window was not searched.

### What is left

The statement that makes the optimizer rewrite the inner loop once more (a second value
derived from `x`), or 40 to 55 expressions in the first walk behind the 555 loop. The
neighbour `ShadeRect` is exact with the macros and the shared `red, green, blue`, so the
form of the blend itself is probably right, and what is missing is in what `ShadeBlt` has
more than `ShadeRect`: the second pointer and the second rectangle.

## `CCompConAI::ResolveArrival` 0x02c690 (97.36)

Read, not worked on beyond what `c4.md` to `c6.md` hold. What the retail code says in
one place, for the next reader:

- In retail the mask lives in `ecx` only from its reload behind `QueueForTool` (0x780) to
  its last use in front of the bomb block (0x78e); the block itself overwrites `ecx`
  (0x7a6), and all three exits of the block jump to a reload of the mask (0x8c9). In ours
  the mask has `edx` through the whole block and the exits skip the reload. So retail's
  piece of the mask ends in front of the block and ours runs through it: the cut is the
  difference, and the registers behind it follow.
- `walls priorities` reaches 20 differing rows of 194 with four choices forced (`er`
  into `esi`, two `pickup` into `ecx`, one into `eax`); `er` itself has `eax` in retail
  too, so what matters is not its register but that nothing of its range blocks `ecx`
  for the mask's short piece.
- The first differing instructions (0x1ad to 0x246, the rectangle of the scan) are the
  same statements with the scratch registers turned by one: a consequence.

## State drops

None: no source changed.
