# Lane `hard2`: ResolveArrival, ShadeBlt, the two shaded blits

`ResolveArrival` is exact (closed by lane m2 with this lane's reading of the tool getter).
`ShadeBlt` rose from 86.34 to 98.70 at the unit's own count and is not closed. The two shaded
blits are read, not changed. No state drops: the one source change of this lane raised its
function, and every other function of `dirsurf` kept its code.

## `CCompConAI::ResolveArrival` 0x02c690 (97.36 to exact, 352eabc9a of lane m2)

What closed it, in the order it was found:

- **`CGrunt::GetEquippedToolType` returns from each arm, the active pickup first**:
  `if (m_activePickupType <= PICKUP_TOOLZ_LAST) { return m_activePickupType; } return m_savedToolType;`.
  With the saved arm first (d8928f725) the four tests that keep the pickup in `eax` get the copy in
  an arm of its own, four jumps too many; with the active arm first they are retail's
  `cmp / mov ecx,eax / jle / mov ecx,[saved]`. `DisplayDebugInfo` is exact with either order.
- **The bomb block and the hole block ask the getter at every test**, without the locals `er` and
  `er2` and without `ResolveEquippedToolType`. All the allocator readings of the earlier lanes (the
  priority of `this`, the cut of the mask, the 0x4000 test in `edx`) follow from that: the locals
  were two values too many in those blocks.
- The last slot (0x342) was the point of the distance in a statement of its own, found by m2.

Refuted on the way, each compiled once unless said:

| reading | result |
| :-- | :-- |
| the `UseTool` calls written out, no `UseToolAt` | with retail's call set the same code as the tree; alone it expands two `Push` that retail calls (56 and 63 of budget against a cost of 50) |
| `UseToolAt` with the tile by value, or with two numbers | 29 and 38 apart |
| the three shared tests (`& 0x8000`, `& 0x4000`, `& 0x20`) as named locals | same code |
| getter with a conditional expression, either order | 58 and 62 apart |
| `MoveToTile(CPoint, ...)` as a real member in place of the inline overload | same code and the same slot: this function does not decide lane f1's question |
| the point as a local `CPoint delta(...)` with `GetLocation().x`, the two-number `MoveToTile`, the y in a statement of its own | same; a call wrong; 34 apart |

Exits: the demo and retail agree exit by exit (40 exits; every `return true` is a jump to the one
`mov eax,1`, every `return false` its own `xor eax,eax`), so the exits decide no nesting here.

A diagnostic that helped and is not source: seven pairs of braces around the body of
`FreeNodePool::Push` raise its cost from 50 to 64 and give retail's call set to a trial whose own
budget is wrong, so that registers can be compared with the calls held equal.

## `CDirectDrawSurface::ShadeBlt` 0x13f020 (86.34 to 98.70, 3031c508b)

### What was changed

`CRect dr, sr;`, and `Width()`/`Height()` in the two comparisons of the sizes, in the test of the
source rectangle and for `height` and `width`. The steps of the rows stay written out. Not one
instruction changes; the numbers of the shared expressions do. One order is left: the two parts of
the red index in the 555 loop (4 rows).

**Its strength.** Six orders of operands decide the function. The tree had 2 of them right, this
spelling has 5. About one spelling in ten reaches 5 of 6 by chance, and about twenty were compiled.
It is the best natural reading, not a proven one. The coordinator has asked for no more spellings.

### The formula

`S` is the number of the source pixel (`convert(*srcPix)`), `D` that of the shifted destination
pixel of the 555 loop behind its second rewriting, `D'` the same of the 565 loop (`D + 117` in every
trial), `kR` the key of `redTable` (`kG = kR + 1`, `kB = kR + 2`), `h(k) = (k & 0xffff) ^ (k >> 16)`.
Retail's orders are:

    red index 555, source part first      (D  ^ 0x159) <  (S ^ 0x074)
    green index 555, destination first    (D  ^ 0x03a) >= (S ^ 0x122)
    red index 565, destination first      (D' ^ 0x159) >  (S ^ 0x075)
    green index 565, destination first    (D' ^ 0x03a) >= (S ^ 0x121)
    blue, red, green in each `|`          H(blue) > H(red) > H(green), with
        H(blue)  = (D - 15) ^ S ^ h(kB) ^ 0x22
        H(red)   =  D       ^ S ^ h(kR) ^ 0x6c      (0x6d in the 565 loop, with D')
        H(green) =  D       ^ S ^ h(kG) ^ 0x59      (0x5a)

It reproduces the wrong orders of every trial below. **Two windows close the function**, with
`kR` of 38740 or 38744 alike:

- `S` 576 to 583 and `D` 858 to 863: the tree's front (`S` 580) and 50 to 55 numbers more between the
  source pixel and `D`. This is lane hard's "one more rewriting".
- `S` 640 to 663 and `D` 907 to 927 (at `S` 656 to 663 only 907 to 911): the committed spelling with one
  more block of 32 temporaries in front gives 662 and 910. It is 21 temporaries short of that block.

### What each construct costs

Measured with the shim of lane hard (below). `first` is the first number of a shared expression:
512, or 544 when the temporaries in front need a seventh block (more than 511).

| spelling (sizes compared; steps; height and width) | first | S | D | max temporary | score | wrong |
| :-- | --: | --: | --: | --: | --: | :-- |
| the tree before: locals written out; written; written | 512 | 580 | 808 | 499 | 86.34 | red, green, both `\|` |
| the same with `CRect` made in any of five ways | 512 | 580 | 808 | 499 | 86.34 | the same |
| locals from `Width()`; written; written | 512 | 600 | 850 | 509 | 90.37 | green, `\|` of 565 |
| locals written out; members; members | 512 | 594 | 844 | 508 | 86.02 | both `\|` |
| locals from `Width()`; members; members | 544 | 630 | 894 | 518 | 96.09 | red, green |
| members; members; members | 544 | 630 | 888 | 527 | 96.09 | red, green |
| members; members; written | 544 | 632 | 886 | 522 | 96.09 | red, green |
| members; written; written | 544 | 632 | 876 | 518 | 96.09 | red, green |
| **members; written; members** (committed) | 544 | 630 | 878 | 523 | 98.70 | red |

- One expanded `Width()` or `Height()`: 5 to 7 numbers behind the first walk (the assignments of its
  made variables are numbered there, wherever the call stands), 0 to 5 in front (3 for each new
  `right - left` through `this`), and about 3 temporaries.
- `GetDesc().lPitch` for `m_ddsd.lPitch`: 1 temporary, no number. `u32 level`: 9 temporaries, no
  number. `u8 level`: 2. `new u16[width * sizeof(u16)]`: 3 temporaries fewer and one key more.
- One `x` and `y` for both loops: 23 numbers fewer behind. No channel locals: 26 fewer.
- `m_ddsd.dwWidth` in place of `GetWidth()`: 4 fewer behind, 94.12.

### Refuted as other code

The tables indexed in three dimensions (`g_BlendRed[level][d >> 10][s >> 10]`, also through row
pointers) and the flat index with `* 32`: 73.08 and 77.28, 113 apart. The index with `<< 5` written
from the channels (`((d >> 10) << 5) + (s >> 10)`) is the tree's code and the tree's numbers: the
front end folds it before anything is numbered, so the macros' folded form costs nothing.

### For the next reader

`ShadeRect` in Get Medieval (1998-04) is the same source with other orders (`same-mix`): red first in
its 555 loop, blue first in its 565 loop. So the orders are by hash there too and no build holds a
second `ShadeBlt`. A fact from elsewhere (the same handling of rectangles in a relative) can be held
against the formula without a compile.

## `BlitShadedForward` 0x14a200 (98.08) and `BlitShadedMirrored` 0x14b770 (95.16): read

Nothing was changed. What the two say together:

- Their orders hang on the **keys of the locals of the expanded converters** (`srcPix`, `scratch`,
  `red`, `green`, `blue` of `ConvertRow` and its three relatives) and on temporaries. Forward: 4
  orders, 3 by such a name; Mirrored: 17, 7 by a name.
- For the blue index the two parts compare as `(k(scratch) ^ 0x118)` against `(k(srcPix) ^ 0x07b)`
  with `k(scratch) = k(srcPix) + 1`, so bit 8 of the key decides. Forward wants it 0 (its key is
  41249 now, bit set), Mirrored wants it 1 (41672 now, bit clear). **Both are satisfied by the same
  shift of the made keys: 223 to 311 more, or 201 to 289 fewer** (the same residues modulo 512).
- The two told rows of the unit point the same way: `ConvertRow` wants 272 to 278 names more in
  front (or 254, 286, 304 to 310 ...), `ConvertRowDoubleMirrored` 13 to 15 or 21 to 23 modulo 32.
  The common values are 277 and 278 (then 309, 310, 405, 406, 437, 438).
- So three functions ask for about 277 names more, but **not in front of the unit**: with 277 in
  front of everything (`gruntz match ddrawshadeblit --count 277`) Forward goes to 98.63 and Mirrored
  to 96.14, `ConvertRow` to 99.04, and `EncodeRle16`, which is exact without a row, falls to 99.05.
  The names are missing behind `EncodeRle16` and in front of the blits, or only among the made
  names (what earlier functions of the unit expand). That is the place to look: inline members
  with locals or parameters that the functions between `Decompress` and the blits should expand
  and ours write out, as `ShadeBlt` wrote its sizes out.

Not run to the end: `gruntz names-in-front ddrawshadeblit` (stopped after 25 minutes without a
line of output; the two blits take most of it), so the windows of `EncodeRle16`, `BuildRle` and the
two blits at today's headers are not in these notes. Not tried: `BlitAt`'s two rectangles through
the `CRect` constructor in place of `SET_RECT_COMPONENTS` (two expansions with four parameters
each), and any other spelling of the blits.

## Instruments

- Lane hard's shim (archive `notes/hard-lab/shim/c2trace.c`, a superset of the repository's) still
  builds against today's tree: copy it to `build/scratch/shim`, point `fptrace.py` at the worktree,
  `FP_MODE=3`. `sb/vn.py` lists the shared expressions in the order they are numbered. One traced
  compile of `dirsurf` takes 10 seconds. The scripts of this lane that read `S`, `D` and the highest
  temporary out of such a trace and hold them against the formula are in the archive,
  `notes/hard2-lab/` (`sbnum.sh`, `ev.sh`, `chk2.py`; its README names the rest).
- What the numbering is made of, read in the trace of `ShadeBlt`: the first walk numbers every
  distinct expression in statement order and then every assignment; each strength reduction of a
  loop (first the multiplication of the index, then the addition of the base) numbers the whole
  chain of the body again, about 54 numbers; temporaries come in blocks of 32 in front of all of it.

## For the tools

- `gruntz match` prints 100.00 for a function with one differing stack slot and lists it under
  "below 100 now": two lanes read that as exact today. Print 99.99, or the number of differing rows.
- `gruntz walls inline-reach` takes no `--try`; forcing retail's call set on a trial needed a
  changed header.
- `walls keys` gives its windows for one number moved alone; numbers move together in source. A
  line with the conditions as inequalities (as in the formula above) would let several functions be
  solved together.
- A `walls numbers <fn>` that prints `S`-like numbers (where each shared expression of a differing
  order gets its number, and the highest temporary) would replace the shim scripts.
